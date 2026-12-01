#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <iostream>
#include <vector>
using namespace cipher5200;

static Bus configuredBus() {
    Bus b;
    std::vector<uint8_t> bios(2048,0xea);
    bios[0x7fc]=0;bios[0x7fd]=0x80;
    bios[8]=0x80; // Diagnostic 8x8 glyph bit at first position of charset character 1.
    b.installBios(bios);
    b.installCartridge(std::vector<uint8_t>(16384,0xea));
    b.reset();
    b.write(0xD400,0x22); // DMACTL: playfield normal width
    b.write(0xD402,0x00); b.write(0xD403,0x02); // DLIST $0200
    b.write(0xC017,0x0e); // diagnostic foreground
    b.write(0xC016,0x04);
    b.write(0xC01a,0x00); // black background
    return b;
}
int main() {
    {
        auto b=configuredBus();
        // First instruction DLI + LMS + mode F, followed by JVB.
        b.write(0x0200,0xcf);b.write(0x0201,0x00);b.write(0x0202,0x10);
        b.write(0x0203,0x41);b.write(0x0204,0x00);b.write(0x0205,0x02);
        b.write(0x1000,0x80); // 1 pixel on, 7 off
        b.write(0xD40e,0xc0); // NMIs enabled for DLI / VBI
        b.antic.advance(8*114,b);
        assert(b.antic.scanline==8);
        b.antic.advance(114,b); // renders first visible scanline
        assert(b.video.pixels[0]!=b.video.pixels[1]);
        assert(b.video.pixels[1]==b.video.pixels[2]);
        assert((b.read(0xd40f)&0x80)!=0);
        assert(b.cpu.nmiPending);
        b.antic.advance(114,b); // JVB: blank after mode F
        assert(b.video.pixels[320]==b.video.pixels[321]);
        b.antic.advance(114*238+8,b);
        assert((b.read(0xd40f)&0x40)!=0); // VBI NMI status
        b.write(0xd40f,0xff);
        assert(b.read(0xd40f)==0x1f);
        b.reset();
        assert(b.video.pixels[0]==0xff000000u && b.antic.scanline==0);
    }
    {
        auto b=configuredBus();
        b.write(0x0200,0x4e); // LMS mode E (160 pixels/4 colors)
        b.write(0x0201,0x00);b.write(0x0202,0x10);
        b.write(0x0203,0x41);b.write(0x0204,0);b.write(0x0205,2);
        b.write(0x1000,0x1b); // 00, 01, 10, 11
        b.write(0xC016,0x03);b.write(0xC017,0x08);b.write(0xC018,0x0f);
        b.antic.advance(9*114,b);
        const auto& p=b.video.pixels;
        assert(p[0]==p[1]);
        assert(p[0]!=p[2] && p[2]==p[3] && p[2]!=p[4] && p[4]!=p[6]);
    }
    {
        auto b=configuredBus();
        // Mode 2 character, glyph ROM at $F808, one pixel in column zero.
        b.write(0xD409,0xF8); // CHBASE
        b.write(0x0200,0x42);b.write(0x0201,0);b.write(0x0202,0x12);
        b.write(0x0203,0x41);b.write(0x0204,0);b.write(0x0205,2);
        b.write(0x1200,0x01);
        b.antic.advance(9*114,b);
        assert(b.video.pixels[0]!=b.video.pixels[1]);
    }
    {
        auto b=configuredBus();
        b.write(0xe80f,3); // release POKEY oscillator reset before testing RNG
        const uint8_t start=b.read(0xe80a);
        b.pokey.advance(251);
        assert(start!=b.read(0xe80a));
        b.reset();
        assert(start==b.read(0xe80a));
    }
    {
        auto b=configuredBus();
        b.write(0xD40a,0x01); // WSYNC request captures even if no renderer
        assert(b.antic.wsyncRequested);
        b.antic.advance(114,b);
        assert(b.antic.remainder==0);
    }
    std::cout << "PASS: ANTIC bitmap modes F/E, DLI/VBI status, JVB, basic text, frame reset, WSYNC latch\n";
}
