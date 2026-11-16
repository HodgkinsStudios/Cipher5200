#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <iostream>
#include <vector>
using namespace cipher5200;

int main() {
    // Distinguish actual two-chip ROM layout from a one-chip unheadered ROM.
    // The same vector bytes reside at the end of either physical cartridge.
    {
        Bus b;
        std::vector<uint8_t> two(16384,0xea);
        two[8192] = 0x11; // marker in upper bank
        two[0] = 0x78;    // SEI: valid entry instruction for $6000
        two[16382]=0x00; two[16383]=0x60;
        b.installCartridge(two);
        assert(b.cartridgeType()==Bus::CartridgeType::TwoChip16K);
        assert(b.read(0x6000)==0x78 && b.read(0x8000)==0x11);
        // An explicit CART format is authoritative over the heuristic.
        b.installCartridge(two,Bus::CartridgeType::OneChip16K);
        assert(b.cartridgeType()==Bus::CartridgeType::OneChip16K);
        assert(b.read(0x6000)==0xff);
        std::vector<uint8_t> one(16384,0xea);
        one[16382]=0x00;one[16383]=0x80;
        b.installCartridge(one);
        assert(b.cartridgeType()==Bus::CartridgeType::OneChip16K);
        // Nonsense vector/invalid undocumented opcode in a synthetic image
        // must not silently switch its memory layout.
        one.assign(16384,0x5a);
        b.installCartridge(one);
        assert(b.cartridgeType()==Bus::CartridgeType::OneChip16K);
    }
    // Standard 5200 4K and 8K ROMs repeat throughout $8000-BFFF.
    {
        Bus b;
        std::vector<uint8_t> r4(4096,0xee);r4[0]=0x42;
        b.installCartridge(r4);
        assert(b.read(0x8000)==0x42 && b.read(0x9000)==0x42 &&
               b.read(0xa000)==0x42 && b.read(0xb000)==0x42);
        std::vector<uint8_t> r8(8192,0xee);r8[0]=0x12;r8[4096]=0x34;
        b.installCartridge(r8);
        assert(b.read(0x8000)==0x12 && b.read(0xa000)==0x12 &&
               b.read(0x9000)==0x34 && b.read(0xb000)==0x34);
        std::vector<uint8_t> bob(40960);
        for (unsigned i=0;i<8;++i) bob[i*4096]=static_cast<uint8_t>(0x40+i);
        b.installCartridge(bob);
        b.write(0x4ff8,0);
        b.write(0x5ff7,0);
        assert(b.read(0x4000)==0x42 && b.read(0x5000)==0x45);
    }
    // DMACTL widths change both source fetching and visible borders.
    {
        Bus b; b.reset();
        b.write(0xc01a,0);b.write(0xc017,0x0e);
        b.write(0x1000,0x80);
        b.video.drawScanline(8,15,0x1000,0,b,1);
        assert(b.video.pixels[0]==b.video.pixels[31]);
        assert(b.video.pixels[31]!=b.video.pixels[32]);
        b.video.drawScanline(9,15,0x1000,0,b,2);
        assert(b.video.pixels[Video::Width+0]!=b.video.pixels[Video::Width+1]);
        b.video.drawScanline(10,15,0x1000,0,b,3);
        // First byte is cropped from wide display; last bytes can be visible.
        assert(b.video.pixels[2*Video::Width]==b.video.pixels[2*Video::Width+1]);
        b.write(0x1004,0x80);
        b.video.drawScanline(10,15,0x1000,0,b,3);
        assert(b.video.pixels[2*Video::Width]!=b.video.pixels[2*Video::Width+1]);
    }
    // Display list playback: narrow/normal/wide byte stepping and DMA enabled.
    for (unsigned width=1;width<=3;++width) {
        Bus b; b.reset();
        b.write(0xd400,static_cast<uint8_t>(0x20|width));
        b.write(0xd402,0x00);b.write(0xd403,0x02);
        b.write(0x0200,0x4f);b.write(0x0201,0);b.write(0x0202,0x10);
        b.write(0x0203,0x41);b.write(0x0204,0);b.write(0x0205,2);
        b.antic.advance(9*114,b);
        assert(b.antic.screenAddress==0x1000+uint16_t(width==1?32:width==2?40:48));
    }
    // HSCROL shifts the pixel mapping without mutating framebuffer dimensions.
    {
        Bus b;b.reset();b.write(0xc017,0x0e);
        b.write(0x1000,0x08); // bit 4
        b.video.drawScanline(8,15,0x1000,0,b,2,0);
        const auto shifted=b.video.pixels[4];
        b.video.drawScanline(8,15,0x1000,0,b,2,8);
        assert(b.video.pixels[4]!=shifted);
    }
    // Player / missile DMA gate separately, with VDELAY holding even lines.
    {
        Bus b;b.reset();
        b.write(0xd400,0x14); // one-line, missiles only
        b.write(0xd407,0);
        b.write(0x0308,0x03); b.write(0x0309,0x02);
        b.write(0xc01d,0x01); // GRACTL missile only
        b.gtia.fetchPlayerMissile(8,b);
        assert(b.gtia.registers[0x11]==0x03);
        b.write(0xc01c,0x01); // delay missile zero on even scanlines
        b.gtia.fetchPlayerMissile(9,b); // odd: fetch
        assert((b.gtia.registers[0x11]&3)==2);
        b.write(0x030a,0x01);
        b.gtia.fetchPlayerMissile(10,b); // even: retain previous missile zero
        assert((b.gtia.registers[0x11]&3)==2);
        b.write(0xd400,0x18); // player DMA only
        b.write(0x040a,0x80);
        b.gtia.fetchPlayerMissile(10,b);
        assert((b.gtia.registers[0x11]&3)==2); // no spurious missile update
        b.write(0xc01d,0x03); // both graphics enabled
        b.gtia.fetchPlayerMissile(10,b);
        assert(b.gtia.registers[0x0d]==0x80);
    }
    std::cout<<"PASS: CP06 raw-16K vector mapper, ANTIC widths, HSCROL, and independent PM DMA/VDELAY\n";
}
