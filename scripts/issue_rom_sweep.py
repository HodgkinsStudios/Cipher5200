import ctypes as c, pathlib as P, sys, os, numpy as np, csv, hashlib
from PIL import Image
lib=c.CDLL(sys.argv[1]);data=P.Path(sys.argv[2]); roms=P.Path(sys.argv[3]); out=P.Path(sys.argv[4]);out.mkdir(parents=True,exist_ok=True)
budget=int(sys.argv[6]) if len(sys.argv)>6 else 1800
results=[]
for name,params,result in [('create',[c.c_char_p],c.c_void_p),('destroy',[c.c_void_p],None),('load_rom',[c.c_void_p,c.c_char_p],c.c_int),('run_frame',[c.c_void_p],c.c_int),('set_button',[c.c_void_p,c.c_uint32,c.c_int],None),('set_analog',[c.c_void_p,c.c_uint32,c.c_uint32,c.c_int16],None),('copy_video',[c.c_void_p,c.POINTER(c.c_uint32),c.c_size_t],c.c_size_t)]:
 f=getattr(lib,'cipher5200_'+name); f.argtypes=params;f.restype=result
files=sorted(p for p in roms.rglob('*') if p.is_file() and p.suffix.lower() in {'.a52','.bin','.rom','.car'})
for i in map(int,sys.argv[5].split(',')):
 h=lib.cipher5200_create(os.fsencode(data));assert lib.cipher5200_load_rom(h,os.fsencode(files[i-1]));pix=(c.c_uint32*76800)(); events={360:(6,1),372:(6,0),480:(4,1),492:(4,0)}
 if i==207: events={360:(19,1),372:(19,0),420:(6,1),432:(6,0),480:(19,1),492:(19,0),540:(6,1),552:(6,0),600:(19,1),612:(19,0),660:(6,1),672:(6,0),720:(10,1),732:(10,0),780:(4,1),792:(4,0)}
 frames=0; hashes=set()
 for f in range(budget):
  if i in (8,80,103,186,194,215):
   if f in (400,600,800,1000,1200,1400,1600): lib.cipher5200_set_analog(h,0,0,32767 if f%400==0 else -32768);lib.cipher5200_set_analog(h,0,1,-32768 if f%400==0 else 0)
   if f in (500,700,900,1100,1300,1500,1700): lib.cipher5200_set_analog(h,0,0,0);lib.cipher5200_set_analog(h,0,1,0)
   if f in (600,800,1000,1200,1400,1600): lib.cipher5200_set_button(h,4,1)
   if f in (630,830,1030,1230,1430,1630): lib.cipher5200_set_button(h,4,0)
  if f>=1800 and i!=207:
   if f%240==0:lib.cipher5200_set_analog(h,0,0,32767 if (f//240)%2 else -32768);lib.cipher5200_set_button(h,4,1);lib.cipher5200_set_button(h,5,1)
   if f%240==80:lib.cipher5200_set_analog(h,0,0,0);lib.cipher5200_set_button(h,4,0);lib.cipher5200_set_button(h,5,0)
  if f in events:lib.cipher5200_set_button(h,*events[f])
  if not lib.cipher5200_run_frame(h):print(i,'HALT',f);break
  frames=f+1
  if (f+1 in (360,390,420,450,480,510,540,570,600,630,660,690,720,780,840,900,1000,1200,1400,1600,1800) or (f>=1800 and (f+1)%300==0)):
   lib.cipher5200_copy_video(h,pix,76800);a=np.ctypeslib.as_array(pix).reshape(240,320);hashes.add(hashlib.sha256(a.tobytes()).hexdigest());rgb=np.stack([(a>>16)&255,(a>>8)&255,a&255],axis=-1).astype(np.uint8);Image.fromarray(rgb).save(out/f'{i:03d}_{f+1:04d}.png')
 lib.cipher5200_destroy(h);results.append([i,files[i-1].name,frames,len(hashes),'budget_complete' if frames==budget else 'stopped']);print(i,frames,len(hashes),flush=True)
with (out/'interactive.csv').open('w',newline='') as f:
 w=csv.writer(f);w.writerow(['id','name','frames','distinct_frame_hashes','execution']);w.writerows(results)
