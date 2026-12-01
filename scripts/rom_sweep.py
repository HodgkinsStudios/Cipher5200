#!/usr/bin/env python3
"""Execution-budget survey, not a playability test. External ROMs/BIOS required."""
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
          'cycles','unique_colors','dominant_color_fraction','frame_sha256','load_message']

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    for key in ['core','bios','rom-dir','output']:
        ap.add_argument('--'+key,type=pathlib.Path,required=True)
    ap.add_argument('--frames',type=int,default=360)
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
        ('copy_video',[c.c_void_p,c.POINTER(c.c_uint32),c.c_size_t],c.c_size_t),('peek',[c.c_void_p,c.c_uint16],c.c_uint8)]:
        f=getattr(lib,'cipher5200_'+name); f.argtypes=parameters; f.restype=result
    with tempfile.TemporaryDirectory(prefix='cipher5200-survey-') as temporary:
        data=pathlib.Path(temporary); (data/'bios').mkdir(); (data/'bios'/'atari5200.rom').write_bytes(bios)
        def run(p):
            h=lib.cipher5200_create(os.fsencode(data))
            if not h: raise RuntimeError('Failed to create emulator handle')
            status='load_rejected'; frames=0; cpu=CPU(); colors=0; dominant=0; sha=''; opcode=''
            try:
                ok=lib.cipher5200_load_rom(h,os.fsencode(p.resolve())); msg=lib.cipher5200_last_message(h).decode()
                if ok:
                    status='budget_complete'
                    for _ in range(args.frames):
                        if not lib.cipher5200_run_frame(h): status='execution_stopped'; break
                        frames+=1
                    lib.cipher5200_cpu_state(h,c.byref(cpu)); pix=(c.c_uint32*76800)()
                    lib.cipher5200_copy_video(h,pix,76800); counts=Counter(pix)
                    colors=len(counts); dominant=max(counts.values())/76800; sha=hashlib.sha256(bytes(pix)).hexdigest()
                    if cpu.halted: opcode=f'{lib.cipher5200_peek(h,(cpu.pc-1)&65535):02X}'
                return [p.parent.name,p.name,p.stat().st_size,hashlib.sha256(p.read_bytes()).hexdigest(),status,frames,
                        f'{cpu.pc:04X}',cpu.halted,opcode,cpu.cycles,colors,round(dominant,5),sha,msg]
            finally: lib.cipher5200_destroy(h)
        with args.output.open('w',newline='') as f, concurrent.futures.ThreadPoolExecutor(max_workers=args.workers) as pool:
            w=csv.writer(f); w.writerow(FIELDS); f.flush()
            for result in pool.map(run,files): w.writerow(result); f.flush()

if __name__=='__main__': main()
