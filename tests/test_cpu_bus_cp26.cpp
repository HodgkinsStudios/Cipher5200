#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <array>
#include <cassert>
#include <fstream>
#include <iostream>
#include <tuple>
#include <vector>
// Flat-memory fixture links the exact production CPU translation unit, not
// the Atari bus. It isolates instruction semantics and bus address ordering.
namespace {
std::array<uint8_t,65536> memory{};
using Access=std::tuple<uint16_t,uint8_t,bool>;
std::vector<Access> trace;
bool record=true;
unsigned eventAt=0;
int eventKind=0;
void inject(cipher5200::Bus& b) {
    if (!eventAt || trace.size()!=eventAt) return;
    if (eventKind==1)b.cpu.requestNmi();
    if (eventKind==2)b.cpu.setIrq(true);
    if (eventKind==3)b.cpu.setIrq(false);
    eventAt=0;
}
}
namespace cipher5200 {
uint8_t Bus::read(uint16_t a) const noexcept { if(record){trace.emplace_back(a,memory[a],false);inject(const_cast<Bus&>(*this));}return memory[a]; }
void Bus::write(uint16_t a,uint8_t v) noexcept { if(record){trace.emplace_back(a,v,true);inject(*this);}memory[a]=v; }
void Bus::clockCpuAccess(bool,uint16_t) noexcept { assert(false && "flat fixture does not enable integrated timing"); }
}
using namespace cipher5200;
static void check(Cpu6502C& c,Bus& b,std::initializer_list<Access> expected) {
    trace.clear();assert(c.step(b)==expected.size());assert(trace==std::vector<Access>(expected));
}
int main(int argc,char**argv) {
    Bus b;auto& c=b.cpu;trace.reserve(16);
    // Optional external Klaus Dormann image, user-supplied and not bundled.
    // A failure trap loops at one address; success trap is 0x3469 for the
    // standard 64K image. This runner is also useful for other flat tests.
    if(argc==2) {
        std::ifstream in(argv[1],std::ios::binary);in.read(reinterpret_cast<char*>(memory.data()),memory.size());
        if(in.gcount()!=static_cast<std::streamsize>(memory.size())||in.peek()!=EOF){std::cerr<<"Expected 65536-byte test image\n";return 2;}
        record=false;c.resetState();c.pc=0x0400;
        for(uint64_t i=0;i<100000000;++i) {
            const auto before=c.pc;if(!c.step(b)){std::cerr<<"HALT at "<<std::hex<<before<<"\n";return 1;}
            if(c.pc==before){std::cout<<"Trap $"<<std::hex<<before<<std::dec<<" after "<<i+1<<" instructions, "<<c.cycles<<" CPU cycles\n";return before==0x3469?0:1;}
        }
        std::cerr<<"Instruction limit reached\n";return 1;
    }
    // Every decoded opcode must account for every declared CPU bus cycle.
    unsigned implemented=0, official=0, combinations=0;
    for(unsigned op=0;op<256;++op) {
        bool decoded=false;
        for(unsigned cross:{0u,1u})for(unsigned status:{0x20u,0xe3u,0x2du}) {
            memory.fill(0x55);c.resetState();c.pc=0x4000;c.a=0xa5;c.x=c.y=1;c.p=status;
            memory[0x4000]=op;memory[0x4001]=cross?0xff:0x20;memory[0x4002]=0x20;
            memory[memory[0x4001]]=cross?0xff:0x20;memory[uint8_t(memory[0x4001]+1)]=0x20;
            trace.clear();const auto used=c.step(b);
            if(used) {
                decoded=true;if(trace.size()!=used){std::cerr<<"Bus count mismatch opcode $"<<std::hex<<op<<std::dec<<": "<<trace.size()<<" vs "<<used<<"\n";return 1;}
                ++combinations;
            } else assert(c.halted&&trace.size()==1);
        }
        if(decoded)++implemented;
        if(Cpu6502C::isOfficialOpcode(op)){++official;assert(decoded);}
    }
    assert(implemented==242&&official==151);
    // Independent address/value/direction sequences for key NMOS cases.
    c.resetState();c.pc=0x4000;c.x=1;memory[0x4000]=0xbd;memory[0x4001]=0xff;memory[0x4002]=0x20;memory[0x2000]=0x12;memory[0x2100]=0x34;
    check(c,b,{{0x4000,0xbd,0},{0x4001,0xff,0},{0x4002,0x20,0},{0x2000,0x12,0},{0x2100,0x34,0}});assert(c.a==0x34);
    c.pc=0x4000;c.a=0x56;memory[0x4000]=0x9d;memory[0x4001]=0x10;memory[0x2011]=0x13;
    check(c,b,{{0x4000,0x9d,0},{0x4001,0x10,0},{0x4002,0x20,0},{0x2011,0x13,0},{0x2011,0x56,1}});
    c.pc=0x4000;memory[0x4000]=0xfe;memory[0x4001]=0xff;memory[0x2100]=0x0f;
    check(c,b,{{0x4000,0xfe,0},{0x4001,0xff,0},{0x4002,0x20,0},{0x2000,0x12,0},{0x2100,0x0f,0},{0x2100,0x0f,1},{0x2100,0x10,1}});
    c.resetState();c.pc=0x4000;memory[0x4000]=0x20;memory[0x4001]=0x00;memory[0x4002]=0x60;memory[0x1fd]=0xaa;
    check(c,b,{{0x4000,0x20,0},{0x4001,0,0},{0x1fd,0xaa,0},{0x1fd,0x40,1},{0x1fc,0x02,1},{0x4002,0x60,0}});assert(c.pc==0x6000);
    c.resetState();c.pc=0x40fd;c.p=0x20;memory[0x40fd]=0xd0;memory[0x40fe]=3;memory[0x40ff]=0x55;memory[0x4002]=0x60;
    check(c,b,{{0x40fd,0xd0,0},{0x40fe,3,0},{0x40ff,0x55,0},{0x4002,0x60,0}});assert(c.pc==0x4102);
    c.resetState();c.pc=0x4000;c.p=0x20;c.setIrq(true);memory[0x4000]=0xea;memory[0xfffe]=0x34;memory[0xffff]=0x12;
    check(c,b,{{0x4000,0xea,0},{0x4000,0xea,0},{0x1fd,0x40,1},{0x1fc,0,1},{0x1fb,0x20,1},{0xfffe,0x34,0},{0xffff,0x12,0}});assert(c.pc==0x1234);
    // Inject asynchronous signals into individual production bus accesses.
    // IRQ/NMI on the last access misses the normal penultimate poll.
    for(int kind:{1,2})for(unsigned at:{1u,2u}) {
        memory.fill(0xea);memory[0xfffa]=0x00;memory[0xfffb]=0x60;memory[0xfffe]=0x00;memory[0xffff]=0x70;
        c.resetState();c.pc=0x4000;c.p=0x20;trace.clear();eventKind=kind;eventAt=at;
        assert(c.step(b)==2);trace.clear();
        if(at==2){assert(c.step(b)==2&&c.pc==0x4002);trace.clear();}
        assert(c.step(b)==7&&c.pc==(kind==1?0x6000:0x7000));
    }
    // Taken short branches sample on opcode fetch, crossing branches poll
    // later. A line change on the second access distinguishes the paths.
    for(bool cross:{false,true}) {
        c.resetState();c.pc=cross?0x40fd:0x4000;c.p=0x20;memory[c.pc]=0xd0;memory[c.pc+1]=3;
        trace.clear();eventKind=2;eventAt=2;assert(c.step(b)==(cross?4:3));trace.clear();
        if(!cross){assert(c.step(b)==2);trace.clear();}
        assert(c.step(b)==7&&c.pc==0x7000);
    }
    // An early NMI redirects either BRK or IRQ without changing the B flag.
    // A late edge is retained; the first handler instruction executes before
    // accepting it. Subcycle loss windows remain outside this approximation.
    for(bool software:{false,true})for(unsigned at=1;at<=7;++at){
        c.resetState();c.pc=0x4000;c.p=0x20;memory[0x4000]=software?0:0xea;memory[0x7000]=0xea;
        if(!software)c.setIrq(true);
        trace.clear();eventKind=1;eventAt=at;assert(c.step(b)==7);
        assert(bool(memory[0x1fb]&0x10)==software);
        assert(memory[0x1fc]==(software?2:0));
        if(at<=4)assert(c.pc==0x6000&&!c.nmiPending);
        else{assert(c.pc==0x7000&&c.nmiPending);trace.clear();assert(c.step(b)==2&&c.pc==0x7001);trace.clear();assert(c.step(b)==7&&c.pc==0x6000);}
    }
    // Exhaustive binary and NMOS decimal arithmetic (all 256 byte values,
    // including invalid BCD digits) with an independent packed-byte oracle.
    record=false;unsigned arithmetic=0;
    for(bool decimal:{false,true})for(bool subtract:{false,true})for(unsigned a=0;a<256;++a)for(unsigned v=0;v<256;++v)for(unsigned carry=0;carry<2;++carry) {
        c.resetState();c.pc=0x4000;c.a=a;c.p=0x20|carry|(decimal?8:0);memory[0x4000]=subtract?0xe9:0x69;memory[0x4001]=v;
        const int binary=subtract?int(a)-int(v)+int(carry)-1:int(a)+int(v)+int(carry);
        int result=binary, flagResult=binary;bool expectedC=subtract?binary>=0:binary>255;
        if(decimal&&!subtract) {
            unsigned low=(a&15)+(v&15)+carry;
            if(low>=10)low=((low+6)&15)+16;
            result=int(a&0xf0)+int(v&0xf0)+int(low);flagResult=result;
            if(result>=0xa0)result+=0x60;expectedC=result>255;
        }else if(decimal&&subtract) {
            int low=int(a&15)-int(v&15)+int(carry)-1;
            if(low<0)low=((low-6)&15)-16;
            result=int(a&0xf0)-int(v&0xf0)+low;if(result<0)result-=0x60;
        }
        const bool ov=subtract?bool((a^v)&(a^unsigned(flagResult))&128):bool(~(a^v)&(a^unsigned(flagResult))&128);
        const auto expected=uint8_t((expectedC?1:0)|(uint8_t(binary)==0?2:0)|(ov?64:0)|(flagResult&128));
        if(c.step(b)!=2||c.a!=uint8_t(result)||(c.p&0xc3)!=expected){std::cerr<<"Arithmetic mismatch "<<decimal<<" "<<subtract<<" "<<a<<" "<<v<<" "<<carry<<"\n";return 1;}
        ++arithmetic;
    }
    std::cout<<"PASS: "<<implemented<<" decoded encodings, "<<combinations<<" bus-count cases, six exact ordered traces, 20 interrupt injection cases, "<<arithmetic<<" binary/decimal arithmetic cases\n";
}
