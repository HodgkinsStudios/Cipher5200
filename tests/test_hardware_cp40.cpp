#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <iostream>
using namespace cipher5200;
int main() {
    Bus b; b.reset(); b.write(0xc01f,4);
    for(unsigned p=0;p<4;++p) b.setPortConnected(p,true);
    auto scan=[&](){ b.write(0xe80f,2);b.write(0xe80b,0);b.pokey.advance(228*114);assert(b.read(0xe808)==0); };
    scan(); for(unsigned i=0;i<8;++i) assert(b.read(0xe800+i)==112);
    // Check every port and axis, with a monotonic sweep of representative host values.
    for(unsigned p=0;p<4;++p)for(unsigned axis=0;axis<2;++axis){
        unsigned prev=0;
        for(int v:{-32768,-24576,-16384,-8192,0,8192,16384,24576,32767}){
            b.setAnalog(p,axis,static_cast<int16_t>(v)); scan();
            unsigned result=b.read(0xe800+p*2+axis);
            assert(result>prev);prev=result;
            if(v==-32768)assert(result==1);
            if(v==0)assert(result==112);
            if(v==32767)assert(result==228);
        }
        b.setAnalog(p,axis,0);
    }
    // Digital direction overrides analog input; opposite directions cancel the override.
    b.setAnalog(0,0,16384);b.setPortButton(0,2,true);scan();assert(b.read(0xe800)==1);
    b.setPortButton(0,3,true);scan();assert(b.read(0xe800)==170);
    b.setPortButton(0,2,false);scan();assert(b.read(0xe800)==228);
    b.setPortButton(0,3,false);scan();assert(b.read(0xe800)==170);
    b.setPortConnected(2,false);scan();assert(b.read(0xe804)==228&&b.read(0xe805)==228);
    b.write(0xc01f,0);scan();for(unsigned i=0;i<8;++i)assert(b.read(0xe800+i)==228);
    // Real CPU STA bus transactions to an unselected page must not change ANTIC.
    b.reset();b.write(0xd400,0x22);
    b.write(0x0000,0xa9);b.write(0x0001,0); // LDA #0
    b.write(0x0002,0x8d);b.write(0x0003,0);b.write(0x0004,0xd5); // STA $D500
    auto step=[&](){b.beginCpuTiming();auto n=b.cpu.step(b);return b.finishCpuTiming(n);};
    b.cpu.pc=0;step();step();
    assert(b.cpu.pc==5 && b.antic.registers[0]==0x22);
    // Real CPU reads can reach an upper-end threshold using the same generic POT path.
    b.write(0xc01f,4);b.setAnalog(0,0,32767);scan();
    b.write(5,0xad);b.write(6,0);b.write(7,0xe8); // LDA POT0
    b.write(8,0xc9);b.write(9,220); // CMP #220
    step();step();assert(b.cpu.a==228&&(b.cpu.p&1));
    std::cout<<"PASS: four-port POT endpoints, monotonicity, digital precedence, disconnect, power and CPU bus integration\n";
}
