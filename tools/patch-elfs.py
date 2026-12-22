#!/usr/bin/env python3
"""Patcht die musl-gelinkten Binaries des BlocksDS-SDK fuer sudo-freien Betrieb.

Problem: Die Wonderful-Toolchain-Binaries sind musl-gelinkt mit festem
ELF-Interpreter /opt/wonderful/lib/ld-musl-x86_64.so.1 und RUNPATH
/opt/wonderful/lib - beides existiert auf dem Host nicht (dafuer waere
root noetig).

Loesung:
  * PT_INTERP  -> /tmp/w/ld-musl-x86_64.so.1  (passt in die bestehende Laenge)
  * RUNPATH    -> /tmp/w                     (dito)
/tmp/w enthaelt Kopien des Loaders und der musl-Libs.

Aufruf: patch-elfs.py <verzeichnis>
"""
import os
import struct
import sys

OLD_INTERP = b"/opt/wonderful/lib/ld-musl-x86_64.so.1\x00"
NEW_INTERP = b"/tmp/w/ld-musl-x86_64.so.1\x00"
OLD_RUNPATH = b"/opt/wonderful/lib\x00"
NEW_RUNPATH = b"/tmp/w\x00"


def patch_interpreter(data):
    if data[:4] != b"\x7fELF" or data[4] != 2:
        return False
    e_phoff, = struct.unpack_from("<Q", data, 0x20)
    e_phentsize, e_phnum = struct.unpack_from("<HH", data, 0x36)
    if e_phoff == 0 or e_phnum == 0:
        return False
    changed = False
    for i in range(e_phnum):
        off = e_phoff + i * e_phentsize
        p_type, = struct.unpack_from("<I", data, off)
        if p_type != 3:  # PT_INTERP
            continue
        p_offset, p_filesz = struct.unpack_from("<QQ", data, off + 8)
        interp = bytes(data[p_offset:p_offset + p_filesz])
        if interp == OLD_INTERP:
            if len(NEW_INTERP) > p_filesz:
                raise RuntimeError("PT_INTERP zu kurz")
            new = NEW_INTERP + b"\x00" * (p_filesz - len(NEW_INTERP))
            data[p_offset:p_offset + p_filesz] = new
            changed = True
    return changed


def patch_runpath(data):
    if data[:4] != b"\x7fELF" or data[4] != 2:
        return False
    e_shoff, = struct.unpack_from("<Q", data, 0x28)
    e_shentsize, e_shnum = struct.unpack_from("<HH", data, 0x3a)
    if e_shoff == 0 or e_shnum == 0:
        return False
    changed = False
    for i in range(e_shnum):
        off = e_shoff + i * e_shentsize
        sh_type, = struct.unpack_from("<I", data, off + 4)
        if sh_type != 3:  # SHT_STRTAB
            continue
        sh_offset, sh_size = struct.unpack_from("<QQ", data, off + 24)
        sec = bytes(data[sh_offset:sh_offset + sh_size])
        if OLD_RUNPATH not in sec:
            continue
        if not (b"libc.so" in sec or b".so" in sec or b"GCC" in sec):
            continue
        new_sec = sec.replace(
            OLD_RUNPATH, NEW_RUNPATH + b"\x00" * (len(OLD_RUNPATH) - len(NEW_RUNPATH)))
        data[sh_offset:sh_offset + sh_size] = new_sec
        changed = True
    return changed


def main():
    root = sys.argv[1]
    n_interp = n_path = 0
    for dirpath, _dirnames, filenames in os.walk(root):
        for fn in filenames:
            p = os.path.join(dirpath, fn)
            try:
                with open(p, "rb") as f:
                    data = bytearray(f.read())
            except OSError:
                continue
            if len(data) < 64 or data[:4] != b"\x7fELF":
                continue
            c1 = patch_interpreter(data)
            c2 = patch_runpath(data)
            if c1 or c2:
                with open(p, "wb") as f:
                    f.write(data)
                n_interp += int(c1)
                n_path += int(c2)
    print(f"PT_INTERP gepatcht: {n_interp}, RUNPATH gepatcht: {n_path}")


if __name__ == "__main__":
    main()
