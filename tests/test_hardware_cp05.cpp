#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>
using namespace cipher5200;

static Bus prepared() {
    Bus b;
    b.reset();
    b.write(0xc01a,0x00); // black background
    b.write(0xc016,0x04);b.write(0xc017,0x0e);
    b.write(0xc018,0x4e);b.write(0xc019,0x8e);
    return b;
}
static void display(Bus& b,uint8_t mode,uint16_t addr=0x1000) {
    b.write(0xd400,0x22); // normal-size playfield DMA
    b.write(0xd402,0);b.write(0xd403,2);
    b.write(0x0200,static_cast<uint8_t>(0x40|mode));
    b.write(0x0201,static_cast<uint8_t>(addr));b.write(0x0202,static_cast<uint8_t>(addr>>8));
    b.write(0x0203,0x41);b.write(0x0204,0);b.write(0x0205,2);
}
int main() {
    {
        auto b=prepared();
        // Two overlapping manually-loaded players: both must render, and PnPL
        // reports persistent mutual collision independent of which renders on top.
        b.write(0xc01d,2);b.write(0xc000,48);b.write(0xc001,48);
        b.write(0xc00d,0x80);b.write(0xc00e,0x80);
        b.write(0xc012,0x0e);b.write(0xc013,0x4e);
        b.antic.advance(9*114,b);
        assert(b.video.pixels[0]!=b.video.pixels[20]);
        assert((b.read(0xc00c)&2)==2 && (b.read(0xc00d)&1)==1);
        b.write(0xc01e,0x99);
        assert(b.read(0xc00c)==0 && b.read(0xc00d)==0);
        b.antic.advance(114,b);
        assert((b.read(0xc00c)&2)==2);
    }
    {
        auto b=prepared();
        display(b,15);
        b.write(0x1000,0x80); // hires foreground: PF2 collision channel, PF1 luminance
        b.write(0xc01d,3); // both objects enabled
        b.write(0xc000,48);b.write(0xc004,48); // player 0, missile 0
        b.write(0xc00d,0x80);b.write(0xc011,0x02); // leftmost missile pixel (GRAFM MSB first)
        b.write(0xc012,0x5e);
        b.antic.advance(9*114,b);
        assert((b.read(0xc004)&4)==4); // player 0 vs PF1
        assert((b.read(0xc000)&4)==4); // missile 0 vs PF1
        assert((b.read(0xc008)&1)==1); // missile 0 vs player 0
        const uint32_t spriteColor=b.video.pixels[0];
        b.write(0xc01b,4); // provisional playfield-over-player priority
        b.antic.advance(262*114,b); // render line 8 again after frame
        assert(b.video.pixels[0]!=spriteColor);
        assert((b.read(0xc004)&4)==4); // hidden sprite still collides
    }
    {
        auto b=prepared();
        b.write(0xc01d,4); // latch triggers
        assert(b.read(0xc010)==1);
        b.setButton(4,true);assert(b.read(0xc010)==0);
        b.setButton(4,false);assert(b.read(0xc010)==0);
        b.write(0xc01d,0);assert(b.read(0xc010)==1);
        b.setButton(4,true);assert(b.read(0xc010)==0);
        b.setButton(4,false);assert(b.read(0xc010)==1);
        assert(b.read(0xc014)==0x0f); // NTSC GTIA PAL-register encoding
        assert(b.read(0xc015)==0x0f); // write-only address readback
    }
    {
        auto b=prepared();
        // One-line PM DMA uses base+$400+line and GRAF registers feed pixels.
        b.write(0xd400,0x18);b.write(0xd407,0);
        b.write(0x0408,0x80);
        b.write(0xc01d,2);b.write(0xc000,48);b.write(0xc012,0x0e);
        b.antic.advance(9*114,b);
        assert(b.gtia.registers[0x0d]==0x80);
        assert(b.video.pixels[0]!=b.video.pixels[20]);
        // Half-line resolution: line 8 maps to the +$200+4 slot.
        b.reset(); b.write(0xd400,0x08);b.write(0xd407,0);
        b.write(0x0204,0x80);
        b.write(0xc01d,2);b.write(0xc000,48);b.write(0xc012,0x0e);
        b.antic.advance(9*114,b);
        assert(b.gtia.registers[0x0d]==0x80);
        assert(b.video.pixels[0]!=b.video.pixels[20]);
    }
    {
        auto b=prepared();
        display(b,15);
        b.write(0x1000,0x1f);
        b.write(0xc01a,0x20);
        b.write(0xc01b,0x80); // GTIA 9: two nibbles luminance 1 vs 15
        b.antic.advance(9*114,b);
        assert(b.video.pixels[0]==b.video.pixels[3]);
        assert(b.video.pixels[0]!=b.video.pixels[4]);
        b.reset();display(b,15);
        b.write(0x1000,0x01);
        b.write(0xc012,0x0e);b.write(0xc013,0x4e);
        b.write(0xc01b,0x40); // GTIA 10: PM0, PM1 source slots
        b.antic.advance(9*114,b);
        assert(b.video.pixels[0]!=b.video.pixels[4]);
        b.reset();display(b,15);
        b.write(0x1000,0x1f);b.write(0xc01a,0x06);
        b.write(0xc01b,0xc0); // GTIA 11: two hues, fixed luminance
        b.antic.advance(9*114,b);
        assert(b.video.pixels[0]!=b.video.pixels[4]);
    }
    {
        auto b=prepared();
        display(b,4,0x1200);
        b.write(0xd409,0x10); // CHBASE 0x1000
        b.write(0x1200,1);b.write(0x1008,0x1b); // 00 01 10 11
        b.antic.advance(9*114,b);
        const auto& p=b.video.pixels;
        assert(p[0]==p[1] && p[0]!=p[2]);
        assert(p[2]==p[3] && p[2]!=p[4] && p[4]!=p[6]);
    }
    std::cout<<"PASS: GTIA player/missile software + DMA, collision/HITCLR, triggers, GTIA 9/10/11, ANTIC 4 text\n";
}
