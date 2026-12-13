#!/usr/bin/env python3
"""Xvfb / GTK3 / XTest end-to-end chooser and TAS test; synthetic media only."""
import ctypes as C
import os
import re
import signal
from pathlib import Path
import subprocess as S
import sys
import tempfile
import time

exe = str(Path(sys.argv[1]).resolve())
x = C.CDLL('libX11.so.6'); xt = C.CDLL('libXtst.so.6')
x.XOpenDisplay.argtypes = [C.c_char_p]; x.XOpenDisplay.restype = C.c_void_p
x.XStringToKeysym.argtypes = [C.c_char_p]; x.XStringToKeysym.restype = C.c_ulong
x.XKeysymToKeycode.argtypes = [C.c_void_p,C.c_ulong]; x.XKeysymToKeycode.restype = C.c_uint
x.XSetInputFocus.argtypes = [C.c_void_p,C.c_ulong,C.c_int,C.c_ulong]
x.XFlush.argtypes = [C.c_void_p]; x.XCloseDisplay.argtypes = [C.c_void_p]
xt.XTestFakeKeyEvent.argtypes = [C.c_void_p,C.c_uint,C.c_int,C.c_ulong]
d = x.XOpenDisplay(None)
if not d: raise RuntimeError('X display unavailable')

def event(name, down):
    k = x.XKeysymToKeycode(d, x.XStringToKeysym(name.encode()))
    if not k: raise RuntimeError('Unknown key '+name)
    xt.XTestFakeKeyEvent(d,k,down,0); x.XFlush(d)

def key(name, ctrl=False, delay=.12):
    if ctrl: event('Control_L',1)
    event(name,1); time.sleep(.04); event(name,0)
    if ctrl: event('Control_L',0)
    time.sleep(delay)

def wait_for(test, desc, timeout=8):
    end=time.monotonic()+timeout
    while time.monotonic()<end:
        if test(): return
        time.sleep(.1)
    raise RuntimeError('Timeout: '+desc)

def focus(title):
    def window():
        tree=S.check_output(["xwininfo","-root","-tree"],text=True)
        return next((int(re.search(r"0x[0-9a-f]+", line).group(),16) for line in tree.splitlines() if f'"{title}' in line),0)
    wait_for(window,"window "+title)
    x.XSetInputFocus(d,window(),1,0);x.XFlush(d);time.sleep(.2)

def select_path(path):
    key('l',ctrl=True,delay=.25)
    for ch in str(path):
        
        if ch == '_':
            event('Shift_L',1); key('minus',delay=.015); event('Shift_L',0)
        else: key({'/':'slash','-':'minus','.':'period'}.get(ch,ch),delay=.015)
    key('Return',delay=.4)

with tempfile.TemporaryDirectory(prefix='c5200tas') as temp:
    root=Path(temp); home=root/'home'; home.mkdir(); env=dict(os.environ,HOME=str(home),SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software',GSETTINGS_BACKEND='memory',GDK_BACKEND='x11')
    bios=bytearray([0xea]*2048);bios[:3]=b'\x4c\x00\xf8';bios[2044:2046]=b'\x00\xf8'; (root/'bios.rom').write_bytes(bios); (root/'game.a52').write_bytes(bytes([0xea])*4096)
    data=home/'.local/share/HodgkinsStudios/Cipher5200'; log=root/'app.log'
    with log.open('wb') as out:
        app=S.Popen([exe,'--bios',str(root/'bios.rom')],env=env,stdout=out,stderr=out,start_new_session=True)
        def text(): return log.read_text(errors='replace')
        def chooser(): return '--native-chooser-helper' in S.check_output(['ps','--ppid',str(app.pid),'-o','args='],text=True) if S.run(['ps','--ppid',str(app.pid)],stdout=S.DEVNULL).returncode==0 else False
        def tas_menu(index):
            key('F1')
            for _ in range(4): key('Right')
            key('Down');key('Return')
            for _ in range(index): key('Down')
            key('Return')
        try:
            time.sleep(1.4);focus('Cipher5200')
            key('o',ctrl=True); wait_for(chooser,'open chooser'); time.sleep(.8); focus('Load Atari 5200 ROM'); key('Escape'); wait_for(lambda:not chooser(),'cancel chooser')
            print('PASS: native ROM dialog opens and cancels');focus('Cipher5200')
            key('o',ctrl=True); wait_for(chooser,'reopen chooser'); time.sleep(.8); focus('Load Atari 5200 ROM'); select_path(root/'game.a52'); wait_for(lambda:'ROM LOADED:' in text(),'native ROM selection')
            print('PASS: native ROM selection');focus('Cipher5200 - game')
            tas_menu(0);wait_for(lambda:'TAS RECORDING' in text(),'TAS starts');time.sleep(.6);tas_menu(1);wait_for(lambda:'TAS SAVED:' in text(),'TAS saved')
            movie=next((data/'TAS').glob('*.tas')); short=root/'movie.tas';short.write_bytes(movie.read_bytes());tas_menu(2);wait_for(chooser,'TAS chooser');time.sleep(.8);focus('View Recorded Inputs');select_path(short);wait_for(lambda:not chooser(),'TAS chooser exits');focus('Cipher5200 - game')
            wait_for(lambda:'TAS PLAYBACK COMPLETE' in text(),'TAS reaches completion',15)
            print('PASS: recorded TAS selected in GTK and replayed to completion')
            if app.poll() is not None: raise RuntimeError('Desktop exited unexpectedly')
        finally:
            if app.poll() is None:
                os.killpg(app.pid,signal.SIGTERM)
                try: app.wait(timeout=3)
                except S.TimeoutExpired: os.killpg(app.pid,signal.SIGKILL);app.wait()
            print(text())
x.XCloseDisplay(d)
