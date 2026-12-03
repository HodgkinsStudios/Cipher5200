#ifndef CIPHER5200_C_H
#define CIPHER5200_C_H
#include <stdint.h>
#include <stddef.h>
#ifdef _WIN32
#  ifdef CIPHER5200_BUILDING_CORE
#    define CIPHER5200_API __declspec(dllexport)
#  else
#    define CIPHER5200_API __declspec(dllimport)
#  endif
#else
#  define CIPHER5200_API __attribute__((visibility("default")))
#endif
#ifdef __cplusplus
extern "C" {
#endif
#define CIPHER5200_ABI_VERSION 1
#define CIPHER5200_ACTION_COUNT 21
/* ABI v1: functions do not throw across the C boundary. One instance per handle.
 * All pointers are borrowed unless a create function says otherwise.
 * Caller must serialize access to a given handle (not thread-safe).
 * Error strings remain valid until the next call on the same handle.
 */
typedef struct Cipher5200Handle Cipher5200Handle;
typedef struct Cipher5200CPU {
    uint16_t pc;
    uint8_t a, x, y, sp, p, halted;
    uint64_t cycles;
} Cipher5200CPU;
CIPHER5200_API int cipher5200_abi_version(void);
/* null data_directory uses ~/.local/share/HodgkinsStudios/Cipher5200 */
CIPHER5200_API Cipher5200Handle* cipher5200_create(const char* data_directory);
/* Independent in-process snapshot; caller owns the returned handle. */
CIPHER5200_API Cipher5200Handle* cipher5200_clone(const Cipher5200Handle* handle);
CIPHER5200_API void cipher5200_destroy(Cipher5200Handle* handle);
CIPHER5200_API int cipher5200_import_bios(Cipher5200Handle* handle, const char* path);
CIPHER5200_API int cipher5200_load_installed_bios(Cipher5200Handle* handle);
/* Accepts a raw .a52/.bin/.rom/.car file or a single-ROM ZIP (stored/Deflate). */
CIPHER5200_API int cipher5200_load_rom(Cipher5200Handle* handle, const char* path);
CIPHER5200_API int cipher5200_reset(Cipher5200Handle* handle);
CIPHER5200_API const char* cipher5200_last_message(const Cipher5200Handle* handle);
CIPHER5200_API int cipher5200_has_bios(const Cipher5200Handle* handle);
CIPHER5200_API int cipher5200_has_rom(const Cipher5200Handle* handle);
CIPHER5200_API void cipher5200_set_paused(Cipher5200Handle* handle, int paused);
CIPHER5200_API int cipher5200_is_paused(const Cipher5200Handle* handle);
/* Advances an approximate CPU frame budget, NOT a rendered or playable frame. */
CIPHER5200_API int cipher5200_run_frame(Cipher5200Handle* handle);
/* Single CPU instruction step. Returns number of cycles, or zero if blocked/halted. */
CIPHER5200_API uint32_t cipher5200_step(Cipher5200Handle* handle);
CIPHER5200_API uint64_t cipher5200_frames(const Cipher5200Handle* handle);
CIPHER5200_API uint8_t cipher5200_peek(const Cipher5200Handle* handle, uint16_t address);
CIPHER5200_API int cipher5200_cpu_state(const Cipher5200Handle* handle, Cipher5200CPU* out);
/* Input indices match documented order in docs/CORE_ABI.md. */
CIPHER5200_API void cipher5200_set_button(Cipher5200Handle* handle, uint32_t action_index, int pressed);
/* Additive ABI v1: ports 0..3, axes 0=horizontal, 1=vertical, signed full range.
 * Port 0 is connected by default; connect others explicitly. */
CIPHER5200_API void cipher5200_set_port_connected(Cipher5200Handle* handle, uint32_t port, int connected);
CIPHER5200_API void cipher5200_set_port_button(Cipher5200Handle* handle, uint32_t port, uint32_t action_index, int pressed);
CIPHER5200_API void cipher5200_set_analog(Cipher5200Handle* handle, uint32_t port, uint32_t axis, int16_t value);
/* Additive ABI v1 extension: 320x240 32-bit ARGB pixels, stride 320 pixels.
 * Returns pixels copied or 0 for invalid args / insufficient output capacity.
 * The framebuffer holds scanline-level ANTIC graphics, NOT certified video accuracy.
 */
CIPHER5200_API uint32_t cipher5200_video_width(void);
CIPHER5200_API uint32_t cipher5200_video_height(void);
/* Additive ABI v1 extension. Drains already-generated mono signed 16-bit PCM
 * at 44,100 Hz. Samples are generated as the CPU advances. Writes up to
 * capacity_samples and returns count written. Audio is diagnostic, not accurate. */
CIPHER5200_API uint32_t cipher5200_audio_sample_rate(void);
/* Host-only channel mask (bits 0-3); no hardware timing effect. */
CIPHER5200_API void cipher5200_set_audio_mask(Cipher5200Handle* handle,uint32_t mask);
/* Debugger/cheat write restricted to physical RAM $0000-$3FFF. */
CIPHER5200_API int cipher5200_write_ram(Cipher5200Handle* handle,uint16_t address,uint8_t value);
CIPHER5200_API size_t cipher5200_drain_audio(Cipher5200Handle* handle, int16_t* out, size_t capacity_samples);
CIPHER5200_API size_t cipher5200_copy_video(const Cipher5200Handle* handle, uint32_t* output, size_t capacity_pixels);
#ifdef __cplusplus
}
#endif
#endif
