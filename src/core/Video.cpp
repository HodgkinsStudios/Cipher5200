#include "Cipher5200/Core.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace cipher5200 {
namespace {
constexpr uint16_t LineClocks=114, LinesPerFrame=262;
constexpr uint16_t VisibleFirst=8, VisibleLast=247;

// Approximate NTSC hues/luminances for diagnostic video. This is NOT a
// calibrated Atari 5200 palette or artifacting model.
uint32_t argb(uint8_t atari) noexcept {
    static const std::array<uint32_t,256> lut=[] {
        std::array<uint32_t,256> out{};
        constexpr double pi=3.14159265358979323846;
        for (unsigned i=0;i<256;++i) {
            const int l=int(i&15);
            const int hue=int(i>>4);
            if (!hue) {
                const uint8_t gray=static_cast<uint8_t>(l*17);
                out[i]=0xff000000u | (uint32_t(gray)<<16)|(uint32_t(gray)<<8)|gray;
                continue;
            }
            const double angle=(hue-1)*2.0*pi/15.0;
            const double lum=0.07+0.88*l/15.0;
            auto channel=[&](double phase) {
                return static_cast<uint32_t>(std::clamp(int((lum+0.21*std::cos(angle+phase))*255.0),0,255));
            };
            out[i]=0xff000000u|(channel(0.)<<16)|(channel(-2.*pi/3.)<<8)|channel(2.*pi/3.);
        }
        return out;
    }();
    return lut[atari];
}
uint8_t modeHeight(uint8_t m) noexcept {
    constexpr uint8_t heights[]={0,0,8,10,8,16,8,16,8,4,4,2,1,2,1,1};
    return heights[m&15];
}
uint8_t bytesPerLine(uint8_t m) noexcept {
    constexpr uint8_t bytes[]={0,0,40,40,40,40,20,20,10,10,20,20,20,40,40,40};
    return bytes[m&15];
}
uint16_t advanceScreen(uint16_t addr,uint8_t count) noexcept {
    // ANTIC display memory DMA wraps within the same 4K region.
    return static_cast<uint16_t>((addr&0xf000)|((addr+count)&0x0fff));
}
}
// Horizontal sample locations are a diagnostic 320px linear representation;
// true ANTIC color-clock placement, HSCROL, DMACTL widths and artifacting
// require a later cycle-level video engine.
void Video::drawScanline(uint16_t line,uint8_t mode,uint16_t addr,uint8_t row,const Bus& bus,uint8_t dmaWidth,int horizontalScroll) noexcept {
    if (line<VisibleFirst || line>VisibleLast) return;
    const uint32_t offset=(line-VisibleFirst)*Width;
    const auto& col=bus.gtia.registers;
    const uint32_t background=argb(col[0x1a]);
    std::fill_n(pixels.data()+offset,Width,background);
    playfieldMask.fill(0);
    if (mode<2 || dmaWidth==0) return;
    // Normal=320 samples, narrow=256 (+32 border), wide=384 (-32 crop).
    // Color-clock and DMA fetch phase are still scanline-level approximations.
    const int baseShift=dmaWidth==1 ? 32 : dmaWidth==3 ? -32 : 0;
    const int offsetShift=baseShift-horizontalScroll;
    // High-resolution ANTIC 2/3/F is different from the other ANTIC modes:
    // clear pixels are COLPF2, set pixels use its hue and COLPF1 luminance.
    // COLBK is only the border, and set pixels collide as PF2.
    const uint8_t hiresBackground=col[0x18];
    const uint8_t hiresForeground=static_cast<uint8_t>((col[0x18]&0xf0u)|(col[0x17]&0x0fu));
    const auto pixel=[&](int x,int w,uint8_t color,uint8_t pf) {
        x+=offsetShift;
        if (x>=int(Width) || x+w<=0 || w<=0) return;
        for (int z=std::max(0,x);z<std::min<int>(Width,x+w);++z) {
            const auto pos=static_cast<unsigned>(z);
            pixels[offset+pos]=argb(color);
            playfieldMask[pos]=pf;
        }
    };
    if (mode>=8) {
        const bool twoBit=(mode==8 || mode==10 || mode==13 || mode==14);
        const int normalLines=bytesPerLine(mode);
        // HSCROL requires the next wider DMA fetch width; wide stays wide.
        const unsigned fetchWidth=(bus.antic.activeHScroll && dmaWidth==1)?2u:
                                  (bus.antic.activeHScroll && dmaWidth==2)?3u:dmaWidth;
        const int lines=normalLines * (fetchWidth==1 ? 4 : fetchWidth==3 ? 6 : 5)/5;
        const int pixelWidth=twoBit ? (mode==8?8:mode==10?4:2) :
                             (mode==9?4:mode==11||mode==12?2:1);
        const uint8_t colors[]={col[0x1a],col[0x16],col[0x17],col[0x18]};
        constexpr uint8_t fields[]={0,1,2,4};
        const uint8_t gtiaMode=static_cast<uint8_t>(col[0x1b]>>6);
        for (int i=0;i<lines;++i) {
            const uint8_t data=bus.read(advanceScreen(addr,static_cast<uint8_t>(i)));
            if (twoBit) {
                for (int j=0;j<4;++j) {
                    const auto index=(data>>(6-2*j))&3;
                    pixel((i*4+j)*pixelWidth,pixelWidth,colors[index],fields[index]);
                }
            } else if (mode==15 && gtiaMode) {
                // GTIA 9/10/11 are four-bit pixels in ANTIC mode F.
                // PRIOR[7:6] 01=9, 10=10, 11=11 (Altirra hardware reference).
                // A nibble spans four 320px framebuffer samples.
                for (int j=0;j<2;++j) {
                    const auto nib=static_cast<uint8_t>(j==0?data>>4:data&15);
                    uint8_t color=col[0x1a];
                    uint8_t field=0;
                    if (gtiaMode==1) { // GTIA 9: PRIOR[7:6]=01, 16 luminances, fixed hue
                        // Pixel code zero is forced to black by GTIA, not a
                        // zero-luminance version of the COLBK chroma value.
                        color=nib ? static_cast<uint8_t>((col[0x1a]&0xf0)|nib) : 0;
                    } else if (gtiaMode==3) { // GTIA 11: 16 hues, fixed luminance
                        // GTIA also forces a zero pixel code black in mode 11.
                        color=nib ? static_cast<uint8_t>((nib<<4)|(col[0x1a]&0x0f)) : 0;
                    } else { // GTIA 10: PRIOR[7:6]=10, nine colour sources
                        const uint8_t sources[]={0x12,0x13,0x14,0x15,0x16,0x17,0x18,0x19,
                                                 0x1a,0x1a,0x1a,0x1a,0x16,0x17,0x18,0x19};
                        color=col[sources[nib]];
                        if (nib>=4 && nib<=7) field=static_cast<uint8_t>(1u<<(nib-4));
                        if (nib>=12) field=static_cast<uint8_t>(1u<<(nib-12));
                    }
                    pixel(i*8+j*4,4,color,field);
                }
            } else {
                const uint8_t foreground=mode==15?hiresForeground:col[0x16];
                for (int j=0;j<8;++j) {
                    const bool set=(data&(0x80u>>j))!=0;
                    if (mode==15) pixel((i*8+j)*pixelWidth,pixelWidth,
                                        set?hiresForeground:hiresBackground,set?4:0);
                    else if (set) pixel((i*8+j)*pixelWidth,pixelWidth,foreground,1);
                }
            }
        }
        return;
    }
    const bool halfWidth=(mode==6 || mode==7);
    const int normalCharCount=halfWidth?20:40;
    const unsigned fetchWidth=(bus.antic.activeHScroll && dmaWidth==1)?2u:
                              (bus.antic.activeHScroll && dmaWidth==2)?3u:dmaWidth;
    const int charCount=normalCharCount*(fetchWidth==1 ? 4 : fetchWidth==3 ? 6 : 5)/5;
    const int pxScale=halfWidth?2:1;
    const uint8_t fontRow=static_cast<uint8_t>((mode==5||mode==7)?row/2:row);
    // Modes 2-5 select a 1 KiB / 128-character set, while modes
    // 6-7 select a 512-byte / 64-character set. The top two screen
    // code bits in 6/7 choose the playfield color, *not* the glyph.
    const uint8_t alignMask = halfWidth ? 0xfeu : 0xfcu;
    const uint16_t charBase=static_cast<uint16_t>(uint16_t(bus.antic.registers[9]&alignMask)<<8);
    for (int i=0;i<charCount;++i) {
        const uint8_t ch=(bus.antic.charCacheValid && bus.antic.activeMode==mode &&
                          bus.antic.screenAddress==addr && i<48)
                         ? bus.antic.charCache[static_cast<unsigned>(i)]
                         : bus.read(advanceScreen(addr,static_cast<uint8_t>(i)));
        const uint16_t glyphBase=static_cast<uint16_t>(charBase+(uint16_t(ch&(halfWidth?0x3fu:0x7fu))<<3));
        // ANTIC mode 3: the final 32 glyphs (screen codes 96..127)
        // have the top two scanlines blank and wrap font rows 0/1 to
        // raster rows 8/9. Other glyphs have two blank bottom rows.
        uint8_t glyphRow=fontRow;
        if (mode==3 && (ch&0x60u)==0x60u) {
            if (fontRow<2) glyphRow=0xff;
            else if (fontRow>=8) glyphRow=static_cast<uint8_t>(fontRow-8);
        }
        uint8_t bits=glyphRow<8 ? bus.read(static_cast<uint16_t>(glyphBase+glyphRow)) : 0;
        if (mode==4 || mode==5) {
            // ANTIC 4/5: four two-bit cells; set bit 7 in screen byte to
            // choose PF3 instead of PF2 for cells with value 3.
            constexpr uint8_t pf[]={0,1,2,4};
            for (int n=0;n<4;++n) {
                const auto id=static_cast<uint8_t>((bits>>(6-2*n))&3);
                if (!id) continue;
                const auto reg=static_cast<uint8_t>(id==3 && (ch&0x80)?0x19:0x15+id);
                const auto pm=static_cast<uint8_t>(id==3 && (ch&0x80)?8:pf[id]);
                pixel((i*8+n*2),2,col[reg],pm);
            }
        } else {
            // CHACTL inverse/blank affects 128-character modes only;
            // bits 6-7 of modes 6-7 are color selectors, never inverse.
            if (!halfWidth && (ch&0x80)!=0 && (bus.antic.registers[1]&2)) bits=static_cast<uint8_t>(~bits);
            if (!halfWidth && (ch&0x80)!=0 && (bus.antic.registers[1]&1)) bits=0;
            const uint8_t group=static_cast<uint8_t>(halfWidth ? ((ch>>6)&3) : 0);
            const bool hires=!halfWidth; // ANTIC 2 and 3
            const uint8_t color=hires ? hiresForeground : col[0x16+group];
            const uint8_t pf=hires ? 4 : static_cast<uint8_t>(1u<<group);
            for (int x=0;x<8;++x) {
                const bool set=(bits&(0x80u>>x))!=0;
                if (set) pixel((i*8+x)*pxScale,pxScale,color,pf);
                else if (hires) pixel((i*8+x)*pxScale,pxScale,hiresBackground,0);
            }
        }
    }
}

void Antic::fetchDisplayList(Bus& bus) noexcept {
    if (waitingVblank) return;
    // This guard prevents malformed display-list loops from locking the frontend.
    for (unsigned limit=0;limit<16;++limit) {
        const auto fetch=[&]() -> uint8_t {
            const uint8_t value=bus.read(listPC);
            listPC=static_cast<uint16_t>((listPC&0xfc00)|((listPC+1)&0x03ff));
            return value;
        };
        const uint8_t instruction=fetch();
        dli=(instruction&0x80)!=0;
        const uint8_t mode=instruction&15;
        if (mode==0) {
            activeMode=0;
            charCacheValid=false;
            lineHeight=static_cast<uint8_t>(((instruction>>4)&7)+1);
            activeRow=0;
            lineBytes=0;
            return;
        }
        if (mode==1) {
            const uint16_t low=fetch(), high=fetch();
            listPC=static_cast<uint16_t>(low|(high<<8));
            if (instruction&0x40) {
                waitingVblank=true;
                activeMode=0;activeRow=0;lineHeight=1;lineBytes=0;charCacheValid=false;
                return;
            }
            continue; // JMP, not JVB
        }
        if (instruction&0x40) { // LMS
            const uint16_t low=fetch(),high=fetch();
            screenAddress=static_cast<uint16_t>(low|(high<<8));
        }
        activeMode=mode;
        activeHScroll=(instruction&0x10)!=0;
        activeVScroll=(instruction&0x20)!=0;
        activeRow=0;
        lineHeight=modeHeight(mode);
        // ANTIC playfield width controls the number of display bytes fetched
        // and therefore the source-address increment after a mode line.
        const uint8_t width=static_cast<uint8_t>(registers[0]&3);
        const unsigned normal=bytesPerLine(mode);
        // Fine horizontal scrolling fetches extra bytes on narrow/normal
        // lines. These bytes are consumed by ANTIC and must advance the
        // 4K-wrapping screen memory pointer even if clipped from the view.
        const uint8_t fetchWidth=static_cast<uint8_t>(activeHScroll && width==1 ? 2 :
                                     activeHScroll && width==2 ? 3 : width);
        lineBytes=static_cast<uint8_t>(normal*(fetchWidth==1?4:fetchWidth==3?6:fetchWidth==2?5:0)/5);
        charCacheValid=mode>=2 && mode<=7 && lineBytes!=0;
        if (charCacheValid) {
            // The screen codes are latched once at the beginning of a text
            // mode line, while glyph data can change between scanlines.
            for (unsigned i=0;i<lineBytes && i<charCache.size();++i)
                charCache[i]=bus.read(advanceScreen(screenAddress,static_cast<uint8_t>(i)));
        }
        return;
    }
    waitingVblank=true;
    activeMode=0;
    charCacheValid=false;
    lineHeight=1;
    activeRow=0;
}

void Antic::finishScanline(Bus& bus) noexcept {
    const uint16_t drawn=scanline;
    if (drawn==VisibleFirst) {
        listStarted=true;
        listPC=static_cast<uint16_t>(registers[2]|(uint16_t(registers[3])<<8));
        waitingVblank=false;
        activeMode=0;lineHeight=0;activeRow=0;
    }
    if (drawn>=VisibleFirst && drawn<=VisibleLast) {
        bus.gtia.fetchPlayerMissile(drawn,bus);
        if ((registers[0]&0x20) && (registers[0]&3) && listStarted && !waitingVblank) {
            if (lineHeight==0) fetchDisplayList(bus);
            const int scroll=activeHScroll ? int(registers[4]&15)*2 : 0;
            const uint8_t row=activeVScroll ? static_cast<uint8_t>(activeRow+(registers[5]&15)) : activeRow;
            bus.video.drawScanline(drawn,activeMode,screenAddress,row,bus,
                                   static_cast<uint8_t>(registers[0]&3),scroll);
            if (lineHeight>0 && ++activeRow>=lineHeight) {
                if (dli) {
                    nmiStatus=static_cast<uint8_t>(nmiStatus|0x80);
                    if (registers[0x0e]&0x80) bus.cpu.requestNmi();
                }
                if (lineBytes) screenAddress=advanceScreen(screenAddress,lineBytes);
                lineHeight=0;
                activeRow=0;
            }
        } else {
            bus.video.drawScanline(drawn,0,0,0,bus);
        }
        bus.gtia.compositeScanline(drawn,bus);
    }
    scanline=static_cast<uint16_t>((scanline+1)%LinesPerFrame);
    if (scanline==248) {
        nmiStatus=static_cast<uint8_t>((nmiStatus&~0x80u)|0x40);
        if (registers[0x0e]&0x40) bus.cpu.requestNmi();
    }
    if (scanline==0) {
        listStarted=false;
        waitingVblank=false;
    }
}
uint8_t Antic::estimatedDmaSlots() const noexcept {
    // DRAM refresh takes ~9 cycles/line; P/M DMA adds up to five.
    // The glyph fetch occurs on every text scanline, screen-code DMA
    // normally only on the first scanline of the mode line. This is a
    // budget approximation -- it does not model individual DMA bus phases.
    unsigned slots=9;
    if (scanline<8 || scanline>247) return static_cast<uint8_t>(slots);
    const uint8_t ctl=registers[0];
    if (ctl&0x0c) ++slots; // Player DMA forces the missile bus cycle.
    if (ctl&8) slots+=4;
    if ((ctl&0x20) && (ctl&3) && listStarted && !waitingVblank) {
        slots+=1; // amortized display-list DMA cost
        if (activeMode>=2) {
            const unsigned normal=bytesPerLine(activeMode);
            const unsigned fetched=activeHScroll && (ctl&3)==1 ? normal :
                (activeHScroll && (ctl&3)==2 ? normal*6u/5u :
                 normal*((ctl&3)==1 ? 4u : (ctl&3)==3 ? 6u : 5u)/5u);
            slots+=fetched; // bitmap data or text glyphs
            if (activeMode<=7 && activeRow==0) slots+=fetched; // first-line character data
        }
    }
    return static_cast<uint8_t>(std::min<unsigned>(slots,104u));
}
uint32_t Antic::advanceCpu(uint32_t cpuCycles, Bus& bus) noexcept {
    // Cheap average bus-contention scheduler. It preserves wall clock
    // progression of ANTIC/POKEY and records DMA stalls in CPU cycle count,
    // but 6502 memory accesses are still instruction-atomic.
    const uint32_t stolen=estimatedDmaSlots();
    const uint32_t available=114u-stolen;
    const uint64_t scaled=uint64_t(dmaFraction)+uint64_t(cpuCycles)*stolen;
    const uint32_t extra=static_cast<uint32_t>(scaled/available);
    dmaFraction=static_cast<uint32_t>(scaled%available);
    dmaStolenTotal+=extra;
    advance(cpuCycles+extra,bus);
    return cpuCycles+extra;
}
void Antic::advance(uint32_t cpuCycles,Bus& bus) noexcept {
    const uint32_t sum=uint32_t(remainder)+cpuCycles;
    remainder=static_cast<uint16_t>(sum%LineClocks);
    for (uint32_t i=0;i<sum/LineClocks;++i) finishScanline(bus);
}
} // namespace cipher5200
