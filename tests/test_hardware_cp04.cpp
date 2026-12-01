#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <array>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
using namespace cipher5200;
namespace fs=std::filesystem;
static void writeBytes(const fs::path& f,const std::vector<uint8_t>& bytes) {
    std::ofstream out(f,std::ios::binary);
    assert(out.good());
    out.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
    assert(out.good());
}
static std::vector<uint8_t> car(uint32_t id,const std::vector<uint8_t>& data) {
    std::vector<uint8_t> hdr(16);
    hdr[0]='C';hdr[1]='A';hdr[2]='R';hdr[3]='T';
    hdr[4]=static_cast<uint8_t>(id>>24);hdr[5]=static_cast<uint8_t>(id>>16);
    hdr[6]=static_cast<uint8_t>(id>>8);hdr[7]=static_cast<uint8_t>(id);
    uint32_t sum=0; for (auto byte:data) sum+=byte;
    hdr[8]=sum>>24; hdr[9]=sum>>16; hdr[10]=sum>>8; hdr[11]=sum;
    hdr.insert(hdr.end(),data.begin(),data.end());return hdr;
}
int main() {
    {
        Bus b;
        std::vector<uint8_t> r(16384,0x11);
        std::fill(r.begin()+8192,r.end(),0x22);
        b.installCartridge(r,Bus::CartridgeType::TwoChip16K);
        assert(b.read(0x4000)==0x11 && b.read(0x5fff)==0x11);
        assert(b.read(0x6000)==0x11 && b.read(0x7fff)==0x11);
        assert(b.read(0x8000)==0x22 && b.read(0xa000)==0x22);
        b.installCartridge(r,Bus::CartridgeType::OneChip16K);
        assert(b.read(0x4000)==0xff && b.read(0x8000)==0x11 && b.read(0xa000)==0x22);
    }
    {
        Bus b;
        std::vector<uint8_t> r(40960);
        for (unsigned bank=0;bank<8;++bank) std::fill(r.begin()+bank*4096,r.begin()+(bank+1)*4096,static_cast<uint8_t>(0x10+bank));
        std::fill(r.begin()+32768,r.end(),0xa5);
        b.installCartridge(r);
        assert(b.cartridgeExecutable() && b.read(0x4000)==0x10 && b.read(0x5000)==0x14);
        (void)b.read(0x4ff9); assert(b.read(0x4000)==0x13);
        (void)b.read(0x5ff8); assert(b.read(0x5000)==0x16);
        assert(b.read(0x8000)==0xa5 && b.read(0xa000)==0xa5 && b.read(0xbfff)==0xa5);
        b.reset();assert(b.read(0x4000)==0x10 && b.read(0x5000)==0x14);
        b.installCartridge(std::vector<uint8_t>(65536,0x33));assert(b.cartridgeExecutable());
        b.installCartridge(std::vector<uint8_t>(12345,0x33));assert(!b.cartridgeExecutable());
    }
    {
        const fs::path tmp=fs::temp_directory_path()/"cipher5200_cp04_car_test";
        fs::remove_all(tmp); fs::create_directories(tmp);
        std::vector<uint8_t> bios(2048,0xea);bios[0x7fc]=0;bios[0x7fd]=0x80;
        writeBytes(tmp/"bios.bin",bios);
        System sys(tmp/"data");assert(sys.importBios(tmp/"bios.bin"));
        std::vector<uint8_t> r(16384,0x11);
        std::fill(r.begin()+8192,r.end(),0x22);
        writeBytes(tmp/"twochip.car",car(6,r));
        assert(sys.loadCartridge(tmp/"twochip.car"));
        assert(sys.bus().read(0x4000)==0x11 && sys.bus().read(0x8000)==0x22);
        writeBytes(tmp/"not5200.car",car(2,r));
        assert(!sys.loadCartridge(tmp/"not5200.car"));
        assert(sys.bus().read(0x4000)==0x11); // failed import leaves prior mapping intact
        writeBytes(tmp/"wronglength.car",car(4,r));
        assert(!sys.loadCartridge(tmp/"wronglength.car"));
        fs::remove_all(tmp);
    }
    {
        Pokey p;
        p.reset();p.write(0xf,3); // release POKEY oscillator initialization
        assert(p.irqStatus==0xff && !p.irqActive());
        p.write(0,0);p.write(0xe,1);p.write(9,0);
        // The 64kHz oscillator's first effective IRQ edge is 24
        // clocks after SKCTL leaves initialization, not STIMER+28.
        p.advance(23);assert(p.irqStatus==0xff && !p.irqActive());
        p.advance(1);assert((p.irqStatus&1)==0 && p.irqActive());
        p.advance(4);assert((p.irqStatus&1)==0 && p.irqActive());
        p.write(0xe,0);assert((p.irqStatus&1)==1 && !p.irqActive());
        p.write(1,0x2f);p.write(0x09,0);
        p.advance(1789773); // one CPU second, roughly one second PCM samples
        std::vector<int16_t> audio(44110,0);
        assert(p.drainAudio(audio.data(),audio.size())==8192); // bounded queue
        bool nonzero=false;for (int16_t x:audio) nonzero|=(x!=0);
        assert(nonzero);
        assert(p.drainAudio(audio.data(),audio.size())==0);
        p.reset();assert(p.timerEvents[0]==0 && p.audioQueue.empty());
    }
    {
        // Diagnostic byte layouts: each mode should fill the final pixel at x=319.
        const std::array<uint8_t,8> modes={8,9,10,11,12,13,14,15};
        for (auto mode:modes) {
            Bus b;
            b.reset();
            b.write(0xc016,0x0e);b.write(0xc017,0x42);b.write(0xc018,0x8e);
            b.write(0xc01a,0);
            b.write(0xd400,0x22);b.write(0xd402,0);b.write(0xd403,2);
            b.write(0x200,static_cast<uint8_t>(0x40|mode));b.write(0x201,0);b.write(0x202,0x10);
            const unsigned count=mode==8||mode==9?10:mode==10||mode==11||mode==12?20:40;
            b.write(static_cast<uint16_t>(0x1000+count-1),0xff);
            b.antic.advance(9*114,b);
            assert(b.video.pixels[319]!=b.video.pixels[0]);
            // ANTIC mode F uses COLPF2 for blank high-resolution pixels;
            // the other map modes use COLBK.
            if (mode!=15) assert(b.video.pixels[0]==0xff000000u);
            else assert(b.video.pixels[0]!=0xff000000u);
        }
    }
    std::cout<<"PASS: CP04 CART types, bank-switch hotspots, POKEY timer IRQ/PCM, all ANTIC bitmap widths\n";
}
