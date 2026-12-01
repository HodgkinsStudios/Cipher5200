#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <iostream>
using namespace cipher5200;
int main(){
    // Suspend instruction DMA after a DLI-enabled two-scanline blank.
    // The latched instruction repeats without advancing DLIST or stealing
    // an instruction slot; its DLI still fires at the end of each repeat.
    Bus b; b.reset(); auto& a=b.antic;
    b.write(0xd402,0x00); b.write(0xd403,0x02); b.write(0x0200,0x90);
    b.write(0x0201,0x70); b.write(0xd400,0x20); b.write(0xd40e,0x80);
    a.advance(9*114,b); assert(a.listPC==0x201 && a.dlInstruction==0x90);
    b.write(0xd400,0); a.advance(8,b); assert(b.cpu.nmiPending);
    b.cpu.nmiPending=false; a.advance(2*114,b);
    assert(b.cpu.nmiPending && a.listPC==0x201 && a.dmaMask[1]!=Antic::DisplayList);
    // At the next frame the DLI bit survives vertical blank; no address fetch.
    b.cpu.nmiPending=false; a.advance((262-11+9)*114,b);
    assert(b.cpu.nmiPending && a.listPC==0x201 && a.dlInstruction==0x90);
    // Resume DMA: the next instruction is fetched from the unchanged pointer.
    b.write(0xd400,0x20); a.advance(4*114,b); assert(a.listPC!=0x201);
    // A repeated LMS is not allowed to reread the address bytes.
    Bus c; c.reset();auto& q=c.antic;
    c.write(0xd402,0);c.write(0xd403,2);c.write(0x200,0x4f);c.write(0x201,0);c.write(0x202,0x10);c.write(0xd400,0x22);
    q.advance(9*114,c);assert(q.listPC==0x203 && q.screenAddress==0x1028);
    c.write(0xd400,2);q.advance(114,c);assert(q.listPC==0x203 && q.screenAddress==0x1050);
    // NMIST exposes five fixed-high bits, including after NMIRES.
    assert(c.read(0xd40f)==0x1f);
    c.antic.nmiStatus=0x80;assert(c.read(0xd4ff)==0x9f);
    c.antic.nmiStatus=0x40;assert(c.read(0xd40f)==0x5f);
    c.write(0xd50f,0xff);assert(c.read(0xd40f)==0x5f);
    c.write(0xd4ff,0xff);assert(c.read(0xd40f)==0x1f);
    c.write(0xd400,0x22);c.write(0xd500,0);assert(c.antic.registers[0]==0x22);
    c.write(0xd4f0,0x21);assert(c.antic.registers[0]==0x21);
    assert(c.read(0xd500)==0xff);
    std::cout<<"PASS: suspended display-list DMA repeats IR, DLI, pointer and LMS semantics\n";
}
