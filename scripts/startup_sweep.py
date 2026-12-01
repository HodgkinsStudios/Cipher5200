#!/usr/bin/env python3
import ctypes as c, pathlib as P, hashlib, csv, sys, concurrent.futures as cf, os
from PIL import Image
from collections import Counter
import numpy as np
class CPU(c.Structure):
    _fields_=[('pc',c.c_uint16),('a',c.c_uint8),('x',c.c_uint8),('y',c.c_uint8),('sp',c.c_uint8),('p',c.c_uint8),('halted',c.c_uint8),('cycles',c.c_uint64)]
lib=c.CDLL(sys.argv[1]); data=P.Path(sys.argv[2]); roms=P.Path(sys.argv[3]); out=P.Path(sys.argv[4]); out.mkdir(exist_ok=True); (out/'screens').mkdir(exist_ok=True)
for name,params,result in [('create',[c.c_char_p],c.c_void_p),('destroy',[c.c_void_p],None),('load_rom',[c.c_void_p,c.c_char_p],c.c_int),('last_message',[c.c_void_p],c.c_char_p),('run_frame',[c.c_void_p],c.c_int),('cpu_state',[c.c_void_p,c.POINTER(CPU)],c.c_int),('set_button',[c.c_void_p,c.c_uint32,c.c_int],None),('set_analog',[c.c_void_p,c.c_uint32,c.c_uint32,c.c_int16],None),('drain_audio',[c.c_void_p,c.POINTER(c.c_int16),c.c_size_t],c.c_size_t),('copy_video',[c.c_void_p,c.POINTER(c.c_uint32),c.c_size_t],c.c_size_t)]:
    f=getattr(lib,'cipher5200_'+name); f.argtypes=params;f.restype=result
files=sorted(p for p in roms.rglob('*') if p.is_file() and p.suffix.lower() in {'.a52','.bin','.rom','.car'})
frames_to_capture=(60,180,360,450,600)
selected=list(enumerate(files,1))
budget=600
if len(sys.argv)>5:
    ids=set(map(int,sys.argv[5].split(",")));selected=[(i,p) for i,p in selected if i in ids];budget=1800;frames_to_capture=(60,180,360,450,600,900,1200,1800)
def run(item):
    i,p=item; h=lib.cipher5200_create(os.fsencode(data)); cpu=CPU(); frames=0; status='load_rejected'; counts=[]; hashes=[]; audio=0; msg=''; pix=(c.c_uint32*76800)(); pcm=(c.c_int16*8192)()
    try:
        ok=lib.cipher5200_load_rom(h,os.fsencode(p));msg=lib.cipher5200_last_message(h).decode()
        if ok:
            status='budget_complete'
            for f in range(budget):
                if f in (360,540,900,1320):lib.cipher5200_set_button(h,6,1)
                if f in (372,552,912,1332):lib.cipher5200_set_button(h,6,0)
                if f==480:lib.cipher5200_set_button(h,4,1)
                if f==492:lib.cipher5200_set_button(h,4,0)
                if not lib.cipher5200_run_frame(h):status='execution_stopped';break
                frames+=1
                if frames%10==0:
                    n=lib.cipher5200_drain_audio(h,pcm,len(pcm)); audio+=int(np.count_nonzero(np.ctypeslib.as_array(pcm)[:n]))
                if frames in frames_to_capture:
                    lib.cipher5200_copy_video(h,pix,76800); a=np.ctypeslib.as_array(pix).reshape(240,320); counts.append(len(np.unique(a))); hashes.append(hashlib.sha256(a.tobytes()).hexdigest()); rgb=np.stack([(a>>16)&255,(a>>8)&255,a&255],axis=-1).astype(np.uint8);Image.fromarray(rgb).save(out/'screens'/f'{i:03d}_{frames:04d}.png')
            lib.cipher5200_cpu_state(h,c.byref(cpu))
        return [i,p.parent.name,p.name,p.stat().st_size,hashlib.sha256(p.read_bytes()).hexdigest(),status,frames,f'{cpu.pc:04X}',cpu.halted,audio,','.join(map(str,counts)),len(set(hashes)),msg]
    finally:lib.cipher5200_destroy(h)
with (out/'execution.csv').open('w',newline='') as f,cf.ThreadPoolExecutor(max_workers=5) as pool:
    w=csv.writer(f);w.writerow(['id','category','name','bytes','sha256','execution','frames','pc','halted','nonzero_audio_samples','sample_color_counts','distinct_frame_hashes','load_message']);f.flush()
    for r in pool.map(run,selected):w.writerow(r);f.flush();print(r[0],r[2],r[5],flush=True)
