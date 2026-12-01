#!/usr/bin/env python3
"""End-to-end ZIP cartridge acceptance/validation through the unchanged C ABI.
All fixture bytes are synthetic; no BIOS or game ROMs are bundled.
"""
import ctypes
import io
import os
import subprocess
import ctypes.util
import pathlib
import struct
import sys
import tempfile
import zipfile

# When loading an ASan-instrumented shared core from Python, the ASan runtime
# must be preloaded before libpython. Re-exec with LD_PRELOAD only for ASan libs.
shared = str(pathlib.Path(sys.argv[1]).resolve())
if os.environ.get("CIPHER5200_ASAN_PRELOADED") != "1":
    dependencies = subprocess.run(["ldd", shared], capture_output=True, text=True, check=True).stdout
    if "libasan.so" in dependencies:
        asan = ctypes.util.find_library("asan")
        if not asan:
            raise RuntimeError("ASan-instrumented core requires libasan for Python ctypes")
        env = dict(os.environ)
        env["CIPHER5200_ASAN_PRELOADED"] = "1"
        env["LD_PRELOAD"] = asan + (":" + env["LD_PRELOAD"] if env.get("LD_PRELOAD") else "")
        os.execvpe(sys.executable, [sys.executable, *sys.argv], env)
lib = ctypes.CDLL(shared)
lib.cipher5200_create.argtypes = [ctypes.c_char_p]
lib.cipher5200_create.restype = ctypes.c_void_p
lib.cipher5200_destroy.argtypes = [ctypes.c_void_p]
lib.cipher5200_import_bios.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
lib.cipher5200_import_bios.restype = ctypes.c_int
lib.cipher5200_load_rom.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
lib.cipher5200_load_rom.restype = ctypes.c_int
lib.cipher5200_peek.argtypes = [ctypes.c_void_p, ctypes.c_uint16]
lib.cipher5200_peek.restype = ctypes.c_uint8
lib.cipher5200_has_rom.argtypes = [ctypes.c_void_p]
lib.cipher5200_has_rom.restype = ctypes.c_int
lib.cipher5200_last_message.argtypes = [ctypes.c_void_p]
lib.cipher5200_last_message.restype = ctypes.c_char_p
assert lib.cipher5200_abi_version() == 1


def archive(path, members, compression=zipfile.ZIP_DEFLATED, comment=b""):
    with zipfile.ZipFile(path,"w",compression=compression) as z:
        for name,data in members:
            z.writestr(name,data)
        z.comment = comment


def status(handle):
    return lib.cipher5200_last_message(handle).decode("utf-8",errors="replace")


def load(handle,path,expected):
    ok = bool(lib.cipher5200_load_rom(handle,str(path).encode()))
    if ok != expected:
        raise AssertionError(f"load {path.name}: expected={expected}, got={ok}: {status(handle)}")
    return status(handle)


def patch_central(path, offset, data):
    raw=bytearray(path.read_bytes()); pos=raw.rfind(b"PK\x01\x02")
    assert pos >= 0
    raw[pos+offset:pos+offset+len(data)] = data
    path.write_bytes(raw)


with tempfile.TemporaryDirectory(prefix="cipher5200_zip_cp20_") as temp:
    root = pathlib.Path(temp)
    bios = bytearray([0xea]*2048)
    bios[-4:-2] = bytes([0x00,0x80])
    (root/'bios.bin').write_bytes(bios)
    handle=lib.cipher5200_create(str(root/'userdata').encode())
    assert handle
    try:
        assert lib.cipher5200_import_bios(handle,str(root/'bios.bin').encode())
        rom = bytes([0x78,0xea,0x5a]) + bytes([0xea])* (16384-3)
        rom2=bytes([0x4c,0x00,0x80]) + bytes([0xea])* (16384-3)
        (root/'plain.a52').write_bytes(rom)
        load(handle,root/'plain.a52',True)
        assert lib.cipher5200_peek(handle,0x8000)==0x78
        # ZIP_STORED entry with a nested directory and harmless README.
        archive(root/'stored.zip',[("readme.txt",b"Hi"),("Nested/Space Game.a52",rom)],zipfile.ZIP_STORED)
        assert "Nested/Space Game.a52" in load(handle,root/'stored.zip',True)
        assert lib.cipher5200_peek(handle,0x8000)==0x78
        # ZIP_DEFLATED and archive comments, uppercase extensions.
        archive(root/'deflate.ZIP',[("ROMs/GAME.ROM",rom2)],comment=b"ZIP comment")
        assert "GAME.ROM" in load(handle,root/'deflate.ZIP',True)
        assert lib.cipher5200_peek(handle,0x8000)==0x4c
        # Type 16 header inside ZIP still follows the CART header decoder.
        header=b"CART"+struct.pack(">II",16,sum(rom))+bytes(4)
        archive(root/'header.zip',[("header.CAR",header+rom)])
        load(handle,root/'header.zip',True)
        assert lib.cipher5200_peek(handle,0x8000)==0x78
        # Detection by file signature, regardless of the filename suffix.
        (root/'renamed.dat').write_bytes((root/'stored.zip').read_bytes())
        load(handle,root/'renamed.dat',True)
        # Failed attempts must preserve the successfully installed ROM.
        archive(root/'two.zip',[("a.a52",rom),("b.bin",rom2)])
        assert "multiple ROMs" in load(handle,root/'two.zip',False)
        assert lib.cipher5200_peek(handle,0x8000)==0x78
        archive(root/'empty.zip',[("README.txt",b"not a rom")])
        assert "no Atari 5200 ROM" in load(handle,root/'empty.zip',False)
        (root/'notzip.zip').write_bytes(b"not a ZIP")
        load(handle,root/'notzip.zip',False)
        archive(root/'crc.zip',[("good.a52",rom)])
        patch_central(root/'crc.zip',16,b'\0\0\0\0')
        assert "CRC-32" in load(handle,root/'crc.zip',False)
        archive(root/'encrypted.zip',[("good.a52",rom)])
        patch_central(root/'encrypted.zip',8,struct.pack("<H",1))
        assert "Encrypted" in load(handle,root/'encrypted.zip',False)
        archive(root/'wrong_header.zip',[("bad.car",b'CART'+struct.pack('>I',999)+bytes(8)+rom)])
        assert "Unsupported Atari CART" in load(handle,root/'wrong_header.zip',False)
        archive(root/'oversized.zip',[("large.bin",bytes(4*1024*1024+1))])
        assert "4 MiB" in load(handle,root/'oversized.zip',False)
        # Verify an archive with a data descriptor (bit 3 in general-purpose flag).
        class WriteOnly(io.BytesIO):
            def seekable(self): return False
            def seek(self,*args): raise io.UnsupportedOperation('non-seekable')
        stream=WriteOnly()
        with zipfile.ZipFile(stream,'w',zipfile.ZIP_DEFLATED) as z:
            z.writestr('desc.a52',rom)
        (root/'descriptor.zip').write_bytes(stream.getvalue())
        load(handle,root/'descriptor.zip',True)
        assert lib.cipher5200_peek(handle,0x8000)==0x78
        # Truncated central directory and payload bounds checks.
        (root/'truncated.zip').write_bytes((root/'descriptor.zip').read_bytes()[:-10])
        load(handle,root/'truncated.zip',False)
        assert lib.cipher5200_has_rom(handle)
        assert lib.cipher5200_peek(handle,0x8000)==0x78
    finally:
        lib.cipher5200_destroy(handle)
print('PASS: CP20 raw, stored/Deflate ZIP, CART, filename/magic, descriptor, CRC, encryption, ambiguity, malformed ZIP, size guard, C ABI')
