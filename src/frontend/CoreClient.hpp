#pragma once
#include "Cipher5200/cipher5200.h"
#include <filesystem>
#include <string>
#include <cstdlib>
#include <array>

namespace cipher5200 {
struct ClientResult {
    bool ok=false;
    std::string message;
    explicit operator bool() const noexcept { return ok; }
};
class CoreClient {
public:
    CoreClient():handle_(cipher5200_create(nullptr)) {}
    ~CoreClient() { cipher5200_destroy(handle_); }
    CoreClient(const CoreClient&) = delete;
    CoreClient& operator=(const CoreClient&) = delete;
    static std::filesystem::path defaultDataDirectory() {
        if (const char* home=std::getenv("HOME"); home && *home)
            return std::filesystem::path(home)/".local/share/HodgkinsStudios/Cipher5200";
        return std::filesystem::current_path()/"Cipher5200_user_data";
    }
    ClientResult reset() { return {cipher5200_reset(handle_)!=0,cipher5200_last_message(handle_)}; }
    ClientResult loadCartridge(const std::string& p) { return {cipher5200_load_rom(handle_,p.c_str())!=0,cipher5200_last_message(handle_)}; }
    ClientResult importBios(const std::string& p) { return {cipher5200_import_bios(handle_,p.c_str())!=0,cipher5200_last_message(handle_)}; }
    void pause(bool p) { cipher5200_set_paused(handle_,p); }
    bool paused() const { return cipher5200_is_paused(handle_); }
    bool hasBios() const { return cipher5200_has_bios(handle_); }
    bool hasCartridge() const { return cipher5200_has_rom(handle_); }
    bool runFrame() { return cipher5200_run_frame(handle_); }
    static constexpr size_t videoWidth=320, videoHeight=240;
    bool copyVideo(std::array<uint32_t, videoWidth*videoHeight>& pixels) const {
        return cipher5200_copy_video(handle_,pixels.data(),pixels.size())==pixels.size();
    }
    size_t drainAudio(int16_t* out,size_t capacity) { return cipher5200_drain_audio(handle_,out,capacity); }
    void setAnalog(unsigned axis,int16_t value) { cipher5200_set_analog(handle_,0,axis,value); }
    void setButton(size_t action, bool pressed) { cipher5200_set_button(handle_,static_cast<uint32_t>(action),pressed); }
private:
    Cipher5200Handle* handle_{};
};
}
