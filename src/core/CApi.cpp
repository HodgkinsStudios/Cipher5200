#include "Cipher5200/cipher5200.h"
#include "Cipher5200/Core.hpp"
#include <new>
#include <algorithm>
#include <string>
#include <utility>

struct Cipher5200Handle {
    explicit Cipher5200Handle(const char* dir)
        : system(dir && *dir ? std::filesystem::path(dir) : cipher5200::System::defaultDataDirectory()) {}
    cipher5200::System system;
    std::string lastMessage;
};
namespace {
int capture(Cipher5200Handle* h, const cipher5200::Result& r) {
    if (!h) return 0;
    h->lastMessage = r.message;
    return r.ok ? 1 : 0;
}
}
extern "C" {
int cipher5200_abi_version(void) { return CIPHER5200_ABI_VERSION; }
Cipher5200Handle* cipher5200_create(const char* dir) {
    try { return new Cipher5200Handle(dir); } catch (...) { return nullptr; }
}
Cipher5200Handle* cipher5200_clone(const Cipher5200Handle* h) {
    try { return h ? new Cipher5200Handle(*h) : nullptr; } catch (...) { return nullptr; }
}
void cipher5200_destroy(Cipher5200Handle* h) { delete h; }
int cipher5200_import_bios(Cipher5200Handle* h, const char* path) {
    if (!h || !path || !*path) return 0;
    try { return capture(h,h->system.importBios(path)); } catch (...) { h->lastMessage="Unexpected error importing BIOS"; return 0; }
}
int cipher5200_load_installed_bios(Cipher5200Handle* h) {
    if (!h) return 0;
    try { return capture(h,h->system.loadInstalledBios()); } catch (...) { h->lastMessage="Unexpected error loading BIOS"; return 0; }
}
int cipher5200_load_rom(Cipher5200Handle* h, const char* path) {
    if (!h || !path || !*path) return 0;
    try { return capture(h,h->system.loadCartridge(path)); } catch (...) { h->lastMessage="Unexpected error loading ROM"; return 0; }
}
int cipher5200_reset(Cipher5200Handle* h) {
    if (!h) return 0;
    try { return capture(h,h->system.reset()); } catch (...) { h->lastMessage="Unexpected error resetting"; return 0; }
}
const char* cipher5200_last_message(const Cipher5200Handle* h) { return h ? h->lastMessage.c_str() : "Invalid Cipher5200 handle"; }
int cipher5200_has_bios(const Cipher5200Handle* h) { return h && h->system.hasBios(); }
int cipher5200_has_rom(const Cipher5200Handle* h) { return h && h->system.hasCartridge(); }
void cipher5200_set_paused(Cipher5200Handle* h, int paused) { if (h) h->system.pause(paused != 0); }
int cipher5200_is_paused(const Cipher5200Handle* h) { return h && h->system.paused(); }
int cipher5200_run_frame(Cipher5200Handle* h) { return h && h->system.runFrame(); }
uint32_t cipher5200_step(Cipher5200Handle* h) { return h ? h->system.stepInstruction() : 0; }
uint64_t cipher5200_frames(const Cipher5200Handle* h) { return h ? h->system.frameCount() : 0; }
uint8_t cipher5200_peek(const Cipher5200Handle* h, uint16_t a) { return h ? h->system.peek(a) : 0xff; }
int cipher5200_cpu_state(const Cipher5200Handle* h, Cipher5200CPU* out) {
    if (!h || !out) return 0;
    const auto& c=h->system.bus().cpu;
    *out={c.pc,c.a,c.x,c.y,c.sp,c.p,static_cast<uint8_t>(c.halted),c.cycles};
    return 1;
}
void cipher5200_set_button(Cipher5200Handle* h, uint32_t index, int pressed) {
    if (h) h->system.setButton(index, pressed != 0);
}
void cipher5200_set_port_connected(Cipher5200Handle* h, uint32_t port, int connected) {
    if (h) h->system.setPortConnected(port,connected!=0);
}
void cipher5200_set_port_button(Cipher5200Handle* h, uint32_t port, uint32_t index, int pressed) {
    if (h) h->system.setPortButton(port,index,pressed!=0);
}
void cipher5200_set_analog(Cipher5200Handle* h, uint32_t port, uint32_t axis, int16_t value) {
    if (h) h->system.setAnalog(port,axis,value);
}
void cipher5200_set_audio_mask(Cipher5200Handle* h,uint32_t mask) { if(h) h->system.setAudioMask(static_cast<uint8_t>(mask)); }
int cipher5200_write_ram(Cipher5200Handle* h,uint16_t address,uint8_t value) { return h && h->system.writeRam(address,value); }
uint32_t cipher5200_audio_sample_rate(void) { return cipher5200::Pokey::SampleRate; }
size_t cipher5200_drain_audio(Cipher5200Handle* h, int16_t* output, size_t capacity) {
    return (h && output) ? h->system.drainAudio(output,capacity) : 0;
}
uint32_t cipher5200_video_width(void) { return cipher5200::Video::Width; }
uint32_t cipher5200_video_height(void) { return cipher5200::Video::Height; }
size_t cipher5200_copy_video(const Cipher5200Handle* h, uint32_t* output, size_t capacity) {
    if (!h || !output || capacity < cipher5200::Video::Width * cipher5200::Video::Height) return 0;
    const auto& v = h->system.video().pixels;
    std::copy(v.begin(),v.end(),output);
    return v.size();
}
}
