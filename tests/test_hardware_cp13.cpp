#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>
using namespace cipher5200;
static Bus program(const std::vector<uint8_t>& code){
    Bus b;std::vector<uint8_t> bios(2048,0xea);bios[0x7fc]=0;bios[0x7fd]=0x80;
    b.installBios(bios);std::vector<uint8_t> rom(16384,0xea);
    for(size_t i=0;i<code.size();++i)rom[i]=code[i];b.installCartridge(rom);b.reset();return b;
}
static uint32_t run(Bus& b){const uint32_t c=b.cpu.step(b);assert(c);return c;}
int main(){
    // SLO = ASL then ORA, and the carry comes from the original MSB.
    {auto b=program({0xa9,0x01,0x07,0x10});b.write(0x10,0x81);
     run(b);assert(run(b)==5);assert(b.read(0x10)==0x02 && b.cpu.a==3 && (b.cpu.p&1));}
    // RLA = ROL then AND; carry propagation into bit zero.
    {auto b=program({0x38,0xa9,0xff,0x27,0x10});b.write(0x10,0x80);
     run(b);run(b);assert(run(b)==5);assert(b.read(0x10)==1 && b.cpu.a==1 && (b.cpu.p&1));}
    // SRE = LSR then EOR.
    {auto b=program({0xa9,0xff,0x47,0x10});b.write(0x10,3);
     run(b);assert(run(b)==5);assert(b.read(0x10)==1 && b.cpu.a==0xfe && (b.cpu.p&1));}
    // RRA = ROR then ADC, with carry from the rotate.
    {auto b=program({0x18,0xa9,0x01,0x67,0x10});b.write(0x10,1);
     run(b);run(b);assert(run(b)==5);assert(b.read(0x10)==0 && b.cpu.a==2);}
    // DCP = DEC then CMP, preserving the accumulator.
    {auto b=program({0xa9,0x10,0xc7,0x10});b.write(0x10,0x11);
     run(b);assert(run(b)==5);assert(b.read(0x10)==0x10 && b.cpu.a==0x10 && (b.cpu.p&3)==3);}
    // ISC = INC then SBC.
    {auto b=program({0x38,0xa9,0x10,0xe7,0x10});b.write(0x10,0x0e);
     run(b);run(b);assert(run(b)==5);assert(b.read(0x10)==0x0f && b.cpu.a==1);}
    // LAX/SAX with zero-page and indexed forms.
    {auto b=program({0xa7,0x30,0x87,0x31,0xa0,0x01,0xb7,0x32});
     b.write(0x30,0xa5);b.write(0x33,0x7e);
     assert(run(b)==3 && b.cpu.a==0xa5 && b.cpu.x==0xa5);
     assert(run(b)==3 && b.read(0x31)==0xa5);
     run(b);assert(run(b)==4 && b.cpu.a==0x7e && b.cpu.x==0x7e);}
    // Deterministic immediate families, alias SBC.
    {auto b=program({0xa9,0xf0,0x0b,0x80,0x4b,0xff,0xa2,0xff,0xcb,0x02,0x38,0xeb,0x01});
     run(b);assert(run(b)==2 && b.cpu.a==0x80 && (b.cpu.p&1));
     assert(run(b)==2 && b.cpu.a==0x40 && !(b.cpu.p&1));
     run(b);assert(run(b)==2 && b.cpu.x==0x3e);
     run(b);assert(run(b)==2 && b.cpu.a==0x3f);}
    // Full RMW opcode family/addressing coverage: each must decode and
    // return the documented 6502 wall-cycle count, not KIL or a 2-cycle NOP.
    constexpr uint8_t families[6][7]={{0x03,0x07,0x0f,0x13,0x17,0x1b,0x1f},
        {0x23,0x27,0x2f,0x33,0x37,0x3b,0x3f},{0x43,0x47,0x4f,0x53,0x57,0x5b,0x5f},
        {0x63,0x67,0x6f,0x73,0x77,0x7b,0x7f},{0xc3,0xc7,0xcf,0xd3,0xd7,0xdb,0xdf},
        {0xe3,0xe7,0xef,0xf3,0xf7,0xfb,0xff}};
    constexpr unsigned times[]={8,5,6,8,6,7,7};
    for(const auto& f:families)for(unsigned i=0;i<7;++i){
        auto b=program({f[i],0x10,0x00});
        assert(!Cpu6502C::isOfficialOpcode(f[i]));
        assert(run(b)==times[i]);
    }
    // Unstable and jam opcodes must remain rejected, not silently masked.
    {auto b=program({0x02});assert(b.cpu.step(b)==0 && b.cpu.halted);}
    // Mode 3 character descenders: 96..127 have blank top two rows;
    // at raster 8/9 the first two bytes wrap to the bottom.
    {Bus b;b.reset();b.write(0xd409,0x08);b.write(0xc016,0x0e);
     b.write(0x0200,0x60);b.write(0x0201,0x40);
     const uint16_t base=0x0800+0x60*8;
     for(int i=0;i<8;++i)b.write(static_cast<uint16_t>(base+i),0x80);
     for(unsigned line=0;line<10;++line){
         b.video.drawScanline(static_cast<uint16_t>(8+line),3,0x0200,static_cast<uint8_t>(line),b);
         bool visible=b.video.playfieldMask[0]!=0;
         assert(visible==(line>=2));
     }
     // Normal characters do not wrap their first two glyph bytes to rows 8/9.
     b.video.drawScanline(16,3,0x0201,8,b);
     assert(b.video.playfieldMask[0]==0);
    }
    // HSCROL = extra byte fetches, not merely an output pixel shift.
    {Bus b;b.reset();b.write(0xd400,0x22);b.write(0x200,0x52); // LMS, HSCROL, mode 2
     b.write(0x201,0x00);b.write(0x202,0x04);
     b.antic.listPC=0x200;b.antic.fetchDisplayList(b,1);b.antic.fetchDisplayList(b,6);b.antic.fetchDisplayList(b,7);
     assert(b.antic.activeHScroll && b.antic.lineBytes==48);
     b.write(0xd400,0x21);b.antic.listPC=0x200;b.antic.fetchDisplayList(b,1);b.antic.fetchDisplayList(b,6);b.antic.fetchDisplayList(b,7);
     assert(b.antic.lineBytes==40);
    }
    // GTIA player DMA requires an additional missile DMA bus slot even
    // when DMACTL's missile-specific bit is clear.
    {Bus b;b.reset();b.write(0xd400,0x08);b.write(0xd407,0x08);
     b.write(0xc01d,3);b.write(0xc011,0);
     b.write(0x0984,0x02);b.gtia.fetchPlayerMissile(8,b);
     assert((b.gtia.registers[0x11]&3)==2);
    }
    std::cout<<"PASS: CP13 undocumented NMOS opcode families, RMW, mode3 descenders, HSCROL DMA, forced missile DMA\n";
}
