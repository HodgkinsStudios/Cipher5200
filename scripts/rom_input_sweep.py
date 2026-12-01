#!/usr/bin/env python3
"""Deterministic input-driven execution survey; not a playability test. External ROMs/BIOS required."""
import argparse
import concurrent.futures
import csv
import ctypes as c
import hashlib
import os
import pathlib
import tempfile
from collections import Counter

class CPU(c.Structure):
    _fields_ = [('pc',c.c_uint16),('a',c.c_uint8),('x',c.c_uint8),('y',c.c_uint8),
                ('sp',c.c_uint8),('p',c.c_uint8),('halted',c.c_uint8),('cycles',c.c_uint64)]

FIELDS = ['category','name','bytes','rom_sha256','status','frames','pc','halted','halt_opcode',
          'cycles','unique_colors','dominant_color_fraction','frame_sha256','sampled_frames','multicolor_samples','distinct_frame_hashes','audio_samples','nonzero_audio_samples','audio_peak','load_message']

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    for key in ['core','bios','rom-dir','output']:
        ap.add_argument('--'+key,type=pathlib.Path,required=True)
    ap.add_argument('--frames',type=int,default=1200)
    ap.add_argument('--workers',type=int,default=4)
    args=ap.parse_args()
    if args.frames<1 or args.workers<1: ap.error('positive frame and worker counts required')
    bios=args.bios.read_bytes()
    if len(bios)!=2048: ap.error('BIOS must be exactly 2048 bytes')
    files=sorted(p for p in args.rom_dir.rglob('*') if p.is_file() and p.suffix.lower() in {'.a52','.bin','.rom','.car'})
    if not files: ap.error('no raw cartridge images found')
    lib=c.CDLL(str(args.core.resolve()))
    for name,parameters,result in [
        ('create',[c.c_char_p],c.c_void_p),('destroy',[c.c_void_p],None),
        ('load_rom',[c.c_void_p,c.c_char_p],c.c_int),('last_message',[c.c_void_p],c.c_char_p),
        ('run_frame',[c.c_void_p],c.c_int),('cpu_state',[c.c_void_p,c.POINTER(CPU)],c.c_int),
        ('set_button',[c.c_void_p,c.c_uint32,c.c_int],None),('set_analog',[c.c_void_p,c.c_uint32,c.c_uint32,c.c_int16],None),
        ('drain_audio',[c.c_void_p,c.POINTER(c.c_int16),c.c_size_t],c.c_size_t),
        ('copy_video',[c.c_void_p,c.POINTER(c.c_uint32),c.c_size_t],c.c_size_t),('peek',[c.c_void_p,c.c_uint16],c.c_uint8)]:
        f=getattr(lib,'cipher5200_'+name); f.argtypes=parameters; f.restype=result
    with tempfile.TemporaryDirectory(prefix='cipher5200-survey-') as temporary:
        data=pathlib.Path(temporary); (data/'bios').mkdir(); (data/'bios'/'atari5200.rom').write_bytes(bios)
        def run(p):
            h=lib.cipher5200_create(os.fsencode(data))
            if not h: raise RuntimeError('Failed to create emulator handle')
            status='load_rejected'; frames=0; cpu=CPU(); colors=0; dominant=0; sha=''; opcode=''
            sample_hashes=set(); multicolor=sampled=audio_samples=nonzero=peak=0
            try:
                ok=lib.cipher5200_load_rom(h,os.fsencode(p.resolve())); msg=lib.cipher5200_last_message(h).decode()
                if ok:
                    status='budget_complete'
                    pix=(c.c_uint32*76800)(); pcm=(c.c_int16*8192)()
                    for frame in range(args.frames):
                        # 360 frames untouched, then ordinary controller input
                        # with the same deterministic schedule for every ROM.
                        if frame in (360,600,900): lib.cipher5200_set_button(h,6,1)
                        if frame in (366,606,906): lib.cipher5200_set_button(h,6,0)
                        if frame>=400 and (frame-400)%60==0:
                            phase=((frame-400)//60)%5
                            for axis,value in enumerate(((0,0),(24576,0),(0,24576),(-24576,0),(0,-24576))[phase]):
                                lib.cipher5200_set_analog(h,0,axis,value)
                            lib.cipher5200_set_button(h,4,phase%2)
                        if not lib.cipher5200_run_frame(h): status='execution_stopped'; break
                        frames+=1
                        if frames%10==0 or frames==args.frames:
                            n=lib.cipher5200_drain_audio(h,pcm,len(pcm));audio_samples+=n
                            nonzero+=sum(x!=0 for x in pcm[:n]);peak=max(peak,max((abs(x) for x in pcm[:n]),default=0))
                        if frames%60==0 or frames==args.frames:
                            lib.cipher5200_copy_video(h,pix,76800);sampled+=1
                            sample_hashes.add(hashlib.sha256(bytes(pix)).hexdigest())
                            multicolor+=any(x!=pix[0] for x in pix)
                    lib.cipher5200_cpu_state(h,c.byref(cpu)); pix=(c.c_uint32*76800)()
                    lib.cipher5200_copy_video(h,pix,76800); counts=Counter(pix)
                    colors=len(counts); dominant=max(counts.values())/76800; sha=hashlib.sha256(bytes(pix)).hexdigest()
                    if cpu.halted: opcode=f'{lib.cipher5200_peek(h,(cpu.pc-1)&65535):02X}'
                return [p.parent.name,p.name,p.stat().st_size,hashlib.sha256(p.read_bytes()).hexdigest(),status,frames,
                        f'{cpu.pc:04X}',cpu.halted,opcode,cpu.cycles,colors,round(dominant,5),sha,sampled,multicolor,len(sample_hashes),audio_samples,nonzero,peak,msg]
            finally: lib.cipher5200_destroy(h)
        with args.output.open('w',newline='') as f, concurrent.futures.ThreadPoolExecutor(max_workers=args.workers) as pool:
            w=csv.writer(f); w.writerow(FIELDS); f.flush()
            for result in pool.map(run,files): w.writerow(result); f.flush()

if __name__=='__main__': main()
