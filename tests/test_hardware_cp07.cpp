#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <iostream>
using namespace cipher5200;

int main() {
    // ANTIC NMIST/NMIEN follow actual chip bit assignments: DLI=7, VBI=6.
    {
        Bus b; b.reset();
        b.write(0xd40e, 0x40); // VBI only
        b.antic.advance(248*114u+8, b);
        assert((b.antic.nmiStatus & 0xc0)==0x40);
        assert(b.cpu.nmiPending);
        b.write(0xd40f,0);
        assert((b.antic.nmiStatus & 0xc0)==0);
    }
    {
        Bus b; b.reset();
        b.write(0xd40e,0x80); // DLI only
        b.write(0xd400,0x22);
        b.write(0xd402,0); b.write(0xd403,2);
        b.write(0x200,0xcf); b.write(0x201,0); b.write(0x202,0x10);
        b.write(0x203,0x41); b.write(0x204,0); b.write(0x205,2);
        b.antic.advance(9*114u,b);
        assert((b.antic.nmiStatus&0xc0)==0x80);
        assert(b.cpu.nmiPending);
        b.cpu.nmiPending=false;
        b.write(0xd40f,0);
        b.antic.advance(239*114u+8,b);
        assert((b.antic.nmiStatus&0xc0)==0x40); // VBI still reported even when masked
        assert(!b.cpu.nmiPending); // but VBI disabled in NMIEN
    }
    // POKEY POTGO starts a scan, ALLPOT remains high until individual
    // potentiometers complete, and the remaining disconnected ports time out.
    {
        Bus b; b.reset();
        b.write(0xe80f,2);
        b.write(0xc01f,4); // 5200 CONSOL enables controller potentiometers
        b.setButton(3,true); // right = large POT0 reading
        b.setButton(0,true); // up = small POT1 reading
        b.write(0xe80b,0); // POTGO
        assert(b.read(0xe808)==0xff && b.read(0xe800)==0);
        b.pokey.advance(82u);
        assert(b.read(0xe801)==0);
        b.pokey.advance(1u);
        assert(b.read(0xe801)==1 && (b.read(0xe808)&2)==0);
        assert((b.read(0xe808)&1)!=0);
        b.pokey.advance(207*114u);
        assert(b.read(0xe800)==208 && (b.read(0xe808)&1)!=0);
        assert((b.read(0xe808)&0xfc)==0xfc);
        b.pokey.advance(20*114u);
        assert(b.read(0xe808)==0 && b.read(0xe807)==228);
        // An unpowered joystick times out instead of reporting directional movement.
        b.write(0xc01f,0);
        b.write(0xe80b,0);b.pokey.advance(228*114u);
        assert(b.read(0xe800)==228 && b.read(0xe801)==228);
        b.reset();assert(b.read(0xe808)==0xff);
    }
    std::cout<<"PASS: CP07 NMIST/NMIEN DLI=bit7 VBI=bit6; POKEY timed POTGO/ALLPOT scan\n";
}
