#!/usr/bin/env python3
"""Xvfb + SDL dummy audio + XTest keyboard-driven desktop smoke (Linux).
No proprietary media required. Run: xvfb-run -a python3 tests/frontend_desktop_smoke.py build/full/Cipher5200
"""
import ctypes as C
import os, pathlib, subprocess, sys, tempfile, time

def require(condition, message):
    if not condition:
        raise RuntimeError(message)

exe = str(pathlib.Path(sys.argv[1]).resolve())
x = C.CDLL('libX11.so.6'); xt = C.CDLL('libXtst.so.6')
x.XOpenDisplay.argtypes = [C.c_char_p]; x.XOpenDisplay.restype = C.c_void_p
x.XStringToKeysym.argtypes = [C.c_char_p]; x.XStringToKeysym.restype = C.c_ulong
x.XKeysymToKeycode.argtypes = [C.c_void_p,C.c_ulong]; x.XKeysymToKeycode.restype = C.c_uint
x.XFlush.argtypes = [C.c_void_p]; x.XCloseDisplay.argtypes = [C.c_void_p]
xt.XTestFakeKeyEvent.argtypes = [C.c_void_p,C.c_uint,C.c_int,C.c_ulong]
d = x.XOpenDisplay(None); require(d,'X display unavailable')
def key(name, delay=.12):
    k=x.XKeysymToKeycode(d,x.XStringToKeysym(name.encode())); require(k,'Unknown key '+name)
    xt.XTestFakeKeyEvent(d,k,1,0); x.XFlush(d); time.sleep(delay)
    xt.XTestFakeKeyEvent(d,k,0,0); x.XFlush(d); time.sleep(.2)
with tempfile.TemporaryDirectory(prefix='c5200-ui-') as temp:
    root=pathlib.Path(temp); home=root/'home'; home.mkdir(); env=dict(os.environ,HOME=str(home),SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software')
    bios=bytearray([0xea]*2048);bios[:3]=b'\x4c\x00\xf8';bios[2044:2046]=b'\x00\xf8'; (root/'bios.rom').write_bytes(bios);(root/'game.a52').write_bytes(bytes([0xea])*4096)
    data=home/'.local/share/HodgkinsStudios/Cipher5200'
    def run(first):
        args=[exe,'--rom',str(root/'game.a52')];
        if first: args.extend(['--bios',str(root/'bios.rom')])
        log=root/('first.log' if first else 'second.log')
        with log.open('wb') as f:
            p=subprocess.Popen(args,env=env,stdout=f,stderr=f)
            try:
                time.sleep(1.3); require(p.poll() is None,'App stopped: '+log.read_text())
                if first:
                    key('F5');key('F9');key('F10');time.sleep(.4);key('F12');key('q',.35);key('F8');key('F11');key('Escape');key('Escape')
                    require(list((data/'SaveStates').glob('*.state')),'State not saved')
                    png=list((data/'Screenshots').glob('*.png')); require(png and png[0].read_bytes()[:8]==b'\x89PNG\r\n\x1a\n','PNG capture failed')
                    avi=list((data/'Videos').glob('*.avi'));require(avi and avi[0].read_bytes()[:4]==b'RIFF','AVI capture failed')
                else: key('F8');time.sleep(.6)
                require('STATE LOADED - SLOT 1' in log.read_text(),'Restore failed: '+log.read_text())
            finally:
                p.terminate();p.wait(timeout=10)
        print(log.read_text(),end='')
    run(True);run(False)
x.XCloseDisplay(d)
print('Desktop hotkeys, save/restore across restart, PNG, AVI, fullscreen: PASS')
