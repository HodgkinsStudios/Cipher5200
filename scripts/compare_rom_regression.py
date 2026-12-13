import ctypes as c, pathlib as P, hashlib, csv, os, sys, concurrent.futures
if len(sys.argv)!=6: raise SystemExit('usage: compare_rom_regression.py BASE_LIB NEW_LIB DATA_ROOT ROM_ROOT OUTPUT_CSV')
data=P.Path(sys.argv[3]); rom_root=P.Path(sys.argv[4]); output=P.Path(sys.argv[5]); libs=[c.CDLL(str(P.Path(x).resolve())) for x in sys.argv[1:3]]
for l in libs:
 for n,a,r in [('create',[c.c_char_p],c.c_void_p),('destroy',[c.c_void_p],None),('load_rom',[c.c_void_p,c.c_char_p],c.c_int),('run_frame',[c.c_void_p],c.c_int),('set_button',[c.c_void_p,c.c_uint32,c.c_int],None),('drain_audio',[c.c_void_p,c.POINTER(c.c_int16),c.c_size_t],c.c_size_t),('copy_video',[c.c_void_p,c.POINTER(c.c_uint32),c.c_size_t],c.c_size_t)]:
  f=getattr(l,'cipher5200_'+n);f.argtypes=a;f.restype=r
files=sorted(p for p in rom_root.rglob('*') if p.suffix.lower() in {'.bin','.rom','.a52','.car','.zip'})
def one(l,p):
 h=l.cipher5200_create(os.fsencode(data)); a=hashlib.sha256(); v=hashlib.sha256(); pcm=(c.c_int16*2048)(); pix=(c.c_uint32*76800)(); frames=0
 try:
  if not l.cipher5200_load_rom(h,os.fsencode(p)):return ('load_rejected',0,'','')
  for i in range(120):
   if i==60:l.cipher5200_set_button(h,6,1)
   if i==72:l.cipher5200_set_button(h,6,0)
   if not l.cipher5200_run_frame(h):break
   frames+=1
   while (n:=l.cipher5200_drain_audio(h,pcm,len(pcm))):a.update(c.string_at(pcm,n*2))
   if frames in (30,60,90,120):l.cipher5200_copy_video(h,pix,76800);v.update(bytes(pix))
  return ('complete' if frames==120 else 'stopped',frames,v.hexdigest(),a.hexdigest())
 finally:l.cipher5200_destroy(h)
def check(p):
 a,b=(one(l,p) for l in libs);return [str(p.relative_to(rom_root)),hashlib.sha256(p.read_bytes()).hexdigest(),*a,*b,'MATCH' if a==b else 'DIFF']
with output.open('w') as f,concurrent.futures.ThreadPoolExecutor(max_workers=5) as pool:
 w=csv.writer(f);w.writerow(['rom','sha256','base_status','base_frames','base_video','base_audio','new_status','new_frames','new_video','new_audio','result']);f.flush()
 for row in pool.map(check,files):w.writerow(row);f.flush()
print('ROM count',len(files))
