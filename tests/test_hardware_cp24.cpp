#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <iostream>
using namespace cipher5200;
static void setup(Bus& b) {
    b.reset(); b.write(0xd400,0x22);b.write(0xd402,0);b.write(0xd403,2);
    b.write(0xc016,0x0e); b.write(0xd409,0x20);
}
int main() {
    Bus b;
    // Bitmap bytes latch once per mode line, not once per raster line.
    setup(b); b.write(0x200,0x48); b.write(0x201,0);b.write(0x202,0x10);
    b.write(0x1000,0x40);b.antic.advance(9*114,b);
    assert(b.video.playfieldMask[0]==1);b.write(0x1000,0);
    b.antic.advance(7*114,b);assert(b.video.playfieldMask[0]==1&&b.antic.screenAddress==0x100a);
    // A scroll region at 3 in mode 2 has 5 + 8 + 4 raster rows.
    setup(b);b.write(0xd405,3);b.write(0x200,0x62);b.write(0x201,0);b.write(0x202,0x10);
    b.write(0x203,0x22);b.write(0x204,0x82);b.write(0x205,0x41);b.write(0x206,0);b.write(0x207,2);
    b.write(0x2003,0x80);b.antic.nmiStatus=0x40;
    b.antic.advance(9*114,b);assert(b.antic.rowStart==3 && b.antic.lineHeight==5 && b.video.playfieldMask[0]==4);
    b.antic.advance(4*114,b);assert(b.antic.screenAddress==0x1028);
    b.antic.advance(114,b);assert(b.antic.rowStart==0&&b.antic.lineHeight==8);
    b.antic.advance(7*114,b);assert(b.antic.screenAddress==0x1050);
    b.antic.advance(114,b);assert(b.antic.rowStart==0&&b.antic.lineHeight==4);
    b.antic.advance(3*114,b);assert(b.antic.screenAddress==0x1078 && b.antic.nmiStatus==0x80);
    // Nominal NMOS high-byte-masked stores, including wrong-page writes.
    for(auto op:{0x9b,0x9c,0x9e,0x9f,0x93})for(bool crossed:{false,true}) {
        b.reset(); b.cpu.a=0xff; b.cpu.x=op==0x9c?2:0x0b; b.cpu.y=op==0x9c?0x0b:2;
        b.write(0,op);const uint8_t lo=crossed?0xfe:0x20;
        if(op==0x93){b.write(1,0x80);b.write(0x80,lo);b.write(0x81,0x12);}else{b.write(1,lo);b.write(2,0x12);}
        assert(b.cpu.step(b)==(op==0x93?6:5));
        // Mask = 0x13, source=0x0b => 0x03; crossing corrupts high byte.
        assert(b.read(crossed?0x0300:0x1222)==3);if(crossed)assert(b.read(0x1300)==0);
        if(op==0x9b)assert(b.cpu.sp==0x0b);
    }
    // IRQ polling sees pre-CLI/SEI/PLP I value, RTI restores it immediately.
    b.reset();b.write(0,0x58);b.write(1,0xea);b.cpu.p=0x24;b.cpu.setIrq(true);
    assert(b.cpu.step(b)==2 && b.cpu.pc==1);assert(b.cpu.step(b)==2 && b.cpu.pc==2);assert(b.cpu.step(b)==7);
    b.reset();b.write(0,0x78);b.cpu.p=0x20;assert(b.cpu.step(b)==2);b.cpu.setIrq(true);assert(b.cpu.step(b)==7);
    b.reset();b.write(0,0x28);b.write(1,0xea);b.cpu.p=0x24;b.cpu.sp=0xfc;b.write(0x1fd,0x20);b.cpu.setIrq(true);
    assert(b.cpu.step(b)==4);assert(b.cpu.step(b)==2);assert(b.cpu.step(b)==7);
    // Upper fire is a modifier + BREAK, not a fabricated keypad code.
    b.reset();b.write(0xe80f,2);b.write(0xe80e,0xc0);b.setButton(5,true);b.pokey.advance(64*114);
    assert(b.read(0xe809)==0xff && !(b.read(0xe80f)&8) && !(b.read(0xe80e)&0x80));
    b.setButton(10,true);b.pokey.advance(64*114);assert((b.read(0xe809)&0xde)==(0xc0|30));
    b.setButton(10,false);b.setButton(5,false);b.pokey.advance(64*114);assert((b.read(0xe80f)&8) && (b.read(0xe809)&0xde)==(0xc0|30));
    b.setButton(11,true);b.pokey.advance(64*114);assert((b.read(0xe809)&0xde)==28 && !(b.read(0xe80f)&0x40));
    b.write(0xe80a,0);assert(b.read(0xe80f)&0x40);
    // Physical color-register bit zero is absent. Mode 9 retains pixel LSB.
    b.reset();for(unsigned r=0x12;r<=0x1a;++r){b.write(0xc000+r,0x5f);assert(b.gtia.registers[r]==0x5e);}
    b.write(0xc01b,0x40);b.write(0x1000,0x23);b.video.drawScanline(8,15,0x1000,0,b);
    assert(b.video.pixels[0]!=b.video.pixels[4]);
    std::cout<<"PASS: CP24 bitmap latch, vertical scroll transitions, NMI status, masked stores, IRQ mask polling, keypad modifier/overrun, GTIA color bits\n";
}
