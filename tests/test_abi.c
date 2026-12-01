#ifdef NDEBUG
#undef NDEBUG // Test assertions must remain active in Release builds
#endif
#define _XOPEN_SOURCE 700
#include "Cipher5200/cipher5200.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(void) {
    assert(cipher5200_abi_version()==1);
    assert(cipher5200_video_width()==320 && cipher5200_video_height()==240);
    assert(cipher5200_audio_sample_rate()==44100);
    char directory[]="/tmp/cipher5200_abi_XXXXXX";
    assert(mkdtemp(directory));
    char bios[512],rom[512];
    snprintf(bios,sizeof(bios),"%s/test_bios.bin",directory);
    snprintf(rom,sizeof(rom),"%s/test_game.a52",directory);
    Cipher5200Handle* h=cipher5200_create(directory);
    assert(h);
    assert(!cipher5200_has_bios(h));
    assert(!cipher5200_load_rom(h,"does_not_exist.bin"));
    assert(strstr(cipher5200_last_message(h),"BIOS"));
    uint8_t bytes[16384]; memset(bytes,0xea,sizeof(bytes));
    bytes[0]=0x4c;bytes[1]=0;bytes[2]=0x80; /* JMP $8000 forever */
    FILE* f=fopen(bios,"wb"); assert(f);
    uint8_t boot[2048];memset(boot,0xea,sizeof(boot));
    boot[0x7fc]=0x00;boot[0x7fd]=0x80;
    assert(fwrite(boot,1,sizeof(boot),f)==sizeof(boot));fclose(f);
    assert(cipher5200_import_bios(h,bios));
    assert(cipher5200_has_bios(h));
    f=fopen(rom,"wb");assert(f);
    assert(fwrite(bytes,1,sizeof(bytes),f)==sizeof(bytes));fclose(f);
    assert(cipher5200_load_rom(h,rom));
    assert(cipher5200_has_rom(h));
    uint32_t pixels[320*240];
    assert(cipher5200_copy_video(h,pixels,320*240)==320*240);
    assert(pixels[0]==0xff000000u);
    assert(cipher5200_copy_video(h,pixels,10)==0);
    assert(cipher5200_copy_video(NULL,pixels,320*240)==0);
    Cipher5200CPU cpu={0};
    assert(cipher5200_cpu_state(h,&cpu));
    assert(cpu.pc==0x8000);
    assert(cipher5200_step(h)==3);
    assert(cipher5200_cpu_state(h,&cpu) && cpu.pc==0x8000);
    cipher5200_set_paused(h,1);
    assert(cipher5200_is_paused(h) && cipher5200_step(h)==0 && !cipher5200_run_frame(h));
    cipher5200_set_paused(h,0);
    assert(cipher5200_run_frame(h) && cipher5200_frames(h)==1);
    int16_t audio[1024];
    assert(cipher5200_drain_audio(h,audio,1024)>0);
    assert(cipher5200_drain_audio(NULL,audio,1024)==0);
    assert(cipher5200_drain_audio(h,NULL,1024)==0);
    assert(cipher5200_reset(h) && cipher5200_frames(h)==0);
    assert(cipher5200_peek(h,0xfffc)==0);
    cipher5200_set_button(h,4,1);
    assert(cipher5200_peek(h,0xc010)==0);
    cipher5200_set_button(h,4,0);
    assert(cipher5200_peek(h,0xc010)==1);
    cipher5200_set_port_connected(h,3,1);
    cipher5200_set_port_button(h,3,4,1);
    assert(cipher5200_peek(h,0xc013)==0 && cipher5200_peek(h,0xc010)==1);
    cipher5200_set_analog(h,3,0,-32768);
    cipher5200_set_analog(h,3,1,32767);
    cipher5200_set_port_connected(h,3,0);
    assert(cipher5200_peek(h,0xc013)==1);
    cipher5200_set_port_button(h,99,99,1);
    cipher5200_set_analog(h,99,99,0);
    cipher5200_set_port_connected(NULL,1,1);
    cipher5200_destroy(h);
    unlink(rom);unlink(bios);
    puts("PASS: C ABI creation, error handling, BIOS/ROM, stepping, reset, frame budget, pause, input");
}
