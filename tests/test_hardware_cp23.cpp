#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace cipher5200;
namespace fs=std::filesystem;
static void put(const fs::path& path,const std::vector<uint8_t>& data) {
    std::ofstream f(path,std::ios::binary); f.write(reinterpret_cast<const char*>(data.data()),data.size()); assert(f.good());
}
static std::vector<uint8_t> cart(unsigned id,const std::vector<uint8_t>& data) {
    std::vector<uint8_t> h(16); h[0]='C';h[1]='A';h[2]='R';h[3]='T';
    uint32_t sum=0;for(auto v:data)sum+=v;
    for(unsigned i=0;i<4;++i){h[4+i]=id>>(24-8*i);h[8+i]=sum>>(24-8*i);}
    h.insert(h.end(),data.begin(),data.end());return h;
}
int main(){
    // NMOS ADC flag latches sample the corrected low-digit carry, but Z is binary.
    Bus b; b.reset();
    b.write(0,0x69);b.write(1,0);b.cpu.a=0x79;b.cpu.p=0x29;
    assert(b.cpu.step(b)==2 && b.cpu.a==0x80 && (b.cpu.p&0xc3)==0xc0);
    // Exhaustive valid BCD operands, independent base-ten result/borrow oracle.
    unsigned count=0;
    auto bcd=[](unsigned n){return uint8_t((n/10)*16+n%10);};
    for(unsigned a=0;a<100;++a)for(unsigned v=0;v<100;++v)for(unsigned carry=0;carry<2;++carry){
        for(bool subtract:{false,true}) {
            b.cpu.resetState();b.cpu.a=bcd(a);b.cpu.p=0x28|carry;
            b.write(0,subtract?0xe9:0x69);b.write(1,bcd(v));
            const int decimal=subtract?int(a)-int(v)-1+int(carry):int(a)+int(v)+int(carry);
            const bool c=subtract?decimal>=0:decimal>=100;
            const int binary=subtract?int(bcd(a))-int(bcd(v))-1+int(carry):int(bcd(a))+int(bcd(v))+int(carry);
            assert(b.cpu.step(b)==2);
            assert(b.cpu.a==bcd((decimal+100)%100));assert(bool(b.cpu.p&1)==c);
            assert(bool(b.cpu.p&2)==(uint8_t(binary)==0));
            if(subtract) {
                assert(bool(b.cpu.p&0x80)==bool(binary&0x80));
                assert(bool(b.cpu.p&0x40)==bool((bcd(a)^bcd(v))&(bcd(a)^uint8_t(binary))&0x80));
            } else {
                const int upper=a/10+v/10+((a%10+v%10+carry)>=10);
                const int intermediate=upper*16;
                assert(bool(b.cpu.p&0x80)==bool(intermediate&0x80));
                assert(bool(b.cpu.p&0x40)==bool(~(bcd(a)^bcd(v))&(bcd(a)^intermediate)&0x80));
            }
            ++count;
        }
    }
    // CHACTL vertical reflection in every character mode.
    for(uint8_t mode=2;mode<=7;++mode){
        b.reset();b.write(0x1000,0);b.write(0x2000,0x80);b.write(0x2007,0);
        b.antic.registers[9]=0x20;b.gtia.registers[0x16]=0x0e;b.gtia.registers[0x17]=0x0e;b.gtia.registers[0x18]=0x0e;
        b.video.drawScanline(8,mode,0x1000,0,b);auto mask=b.video.playfieldMask[0];
        assert(mask!=0);b.antic.registers[1]=4;b.video.drawScanline(8,mode,0x1000,0,b);
        assert(b.video.playfieldMask[0]==0);
        b.video.drawScanline(8,mode,0x1000,(mode==5||mode==7)?14:7,b);assert(b.video.playfieldMask[0]==mask);
    }
    // Both manual players and missiles render without DMA acceptance.
    b.reset();b.write(0xc000,48);b.write(0xc004,52);b.write(0xc00d,0x80);b.write(0xc011,0x02);b.write(0xc012,0x4e);b.write(0xc01b,1);
    b.video.drawScanline(8,0,0,0,b);b.gtia.compositeScanline(8,b);
    assert(b.video.pixels[0]!=0xff000000u && b.video.pixels[8]!=0xff000000u);
    auto pixels=b.video.pixels;b.write(0xc01d,3);b.video.drawScanline(8,0,0,0,b);b.gtia.compositeScanline(8,b);assert(b.video.pixels==pixels);
    // Four-port multiplexer, top trigger, independent bottom latch and analog.
    b.reset();b.write(0xc01f,5);b.write(0xe80f,2);b.write(0xe80e,0xc0);b.setButton(10,true);b.setButton(5,true);b.pokey.advance(64*114);assert((b.read(0xe80e)&0xc0)==0xc0);
    b.setPortConnected(1,true);b.setPortButton(1,11,true);b.pokey.advance(64*114);assert((b.read(0xe809)&0x1e)==28 && !(b.read(0xe80e)&0x40));
    b.setPortButton(1,5,true);b.pokey.advance(64*114);assert(!(b.read(0xe80e)&0x80));
    b.write(0xc01d,4);b.setPortButton(1,4,true);b.setPortButton(1,4,false);assert(b.read(0xc011)==0&&b.read(0xc010)==1);
    b.write(0xc01d,0);assert(b.read(0xc011)==1);
    b.setAnalog(0,0,16384);b.setAnalog(1,0,-16384);b.setAnalog(1,1,32767);b.write(0xe80b,0);b.pokey.advance(228*114);
    assert(b.read(0xe800)==170 && b.read(0xe802)==57 && b.read(0xe803)==228 && b.read(0xe804)==228);
    b.setPortConnected(1,false);b.write(0xe80b,0);b.pokey.advance(228*114);assert(b.read(0xe802)==228);
    // Explicit format length safety and CART checksums.
    const auto dir=fs::temp_directory_path()/"cipher5200_cp23_test";fs::remove_all(dir);fs::create_directories(dir);
    put(dir/"bios.bin",std::vector<uint8_t>(2048,0xea));System s(dir/"data");assert(s.importBios(dir/"bios.bin"));
    auto image=cart(20,std::vector<uint8_t>(4096,0x5a));put(dir/"4k.car",image);assert(s.loadCartridge(dir/"4k.car"));
    for(unsigned address:{0x8000,0x9000,0xa000,0xb000})assert(s.peek(address)==0x5a);
    image.back()^=1;put(dir/"bad.car",image);assert(!s.loadCartridge(dir/"bad.car") && s.peek(0xb000)==0x5a);
    b.installCartridge(std::vector<uint8_t>(1),Bus::CartridgeType::Standard32K);assert(!b.cartridgeExecutable()&&b.read(0x4000)==0xff);
    for(unsigned banks:{2,4,8,16}){
        std::vector<uint8_t> rom(banks*32768);for(unsigned i=0;i<banks;++i)std::fill_n(rom.begin()+i*32768,32768,uint8_t(i));
        b.installCartridge(rom);b.reset();assert(b.read(0x4000)==banks-1);
        assert(b.peek(0xbfd0)==banks-1 && b.read(0x4000)==banks-1);
        (void)b.read(0xbfc0);(void)b.read(0xbfd0);assert(b.read(0x4000)==0);
        (void)b.read(0xbfcc);(void)b.read(0xbfd8);assert(b.read(0x4000)==(14&(banks-1)));
        (void)b.read(0xbfff);assert(b.read(0x4000)==banks-1);
    }
    // Bounty Bob bank switching on a page-cross dummy read, not debugger peek.
    std::vector<uint8_t> bob(40960);for(unsigned i=0;i<8;++i)std::fill_n(bob.begin()+i*4096,4096,uint8_t(i));
    b.installCartridge(bob);b.reset();assert(b.peek(0x4ff9)==0 && b.read(0x4000)==0);
    b.write(0,0xbd);b.write(1,0xff);b.write(2,0x4f);b.cpu.x=0xfa;
    // base $4fff + $fa -> $50f9; dummy $4ff9 switches the lower bank.
    assert(b.cpu.step(b)==5 && b.cpu.a==4 && b.read(0x4000)==3);
    // ARR (binary and decimal), LAS and page crossing.
    b.reset();b.write(0,0x6b);b.write(1,0xff);b.cpu.a=0x80;b.cpu.p=0x20;
    assert(b.cpu.step(b)==2&&b.cpu.a==0x40&&(b.cpu.p&0x41)==0x41);
    b.cpu.resetState();b.cpu.a=0x99;b.cpu.p=0x29;assert(b.cpu.step(b)==2&&b.cpu.a==0x22&&(b.cpu.p&1));
    b.reset();b.write(0,0xbb);b.write(1,0xff);b.write(2,0x02);b.write(0x0300,0xa5);b.cpu.y=1;b.cpu.sp=0xf0;
    assert(b.cpu.step(b)==5 && b.cpu.a==0xa0 && b.cpu.x==0xa0 && b.cpu.sp==0xa0);
    fs::remove_all(dir);
    std::cout<<"PASS: CP23 audit repairs, "<<count<<" valid BCD cases, six character modes, analog/4-port, CART/super mapper, CPU bus reads and ARR/LAS\n";
}
