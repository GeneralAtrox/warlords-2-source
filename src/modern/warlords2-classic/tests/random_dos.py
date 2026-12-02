"""Compare original Borland random generation and game dice against compiled Classic C."""

import argparse
import ctypes as ct
import hashlib
import struct
from pathlib import Path
from compare_dos import Original, VERSIONS, WORD
from overlay_dos import load_overlay
from distance_dos import install_distance


class Random(ct.Structure):
    _fields_ = [("state", ct.c_uint32)]


def prepare(d, b, f):
    load_overlay(d, b, f, "dice")
    seg, ip = d.entries["dice"]
    pc = seg * 16 + ip
    assert d.cpu.mem_read(pc + 0x13, 2) == bytes((0x83, 0x3E))
    ready = struct.unpack("<H", d.cpu.mem_read(pc + 0x15, 2))[0]
    d.cpu.mem_write(16 * d.ds + ready, bytes((1, 0)))
    seg, ip = d.entries["rand"]
    state = struct.unpack("<H", d.cpu.mem_read(16 * seg + ip + 6, 2))[0]
    return 16 * d.ds + state


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("library", type=Path)
    p.add_argument("research", type=Path)
    a = p.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    l = ct.CDLL(str(a.library.resolve()))
    l.w2c_srand.argtypes = [ct.POINTER(Random), ct.c_uint16]
    l.w2c_rand.argtypes = [ct.POINTER(Random)]
    l.w2c_dice.argtypes = [ct.POINTER(Random), WORD, WORD, WORD]
    l.w2c_dice.restype = WORD
    for v, (folder, h) in VERSIONS.items():
        b = (a.research / "references/local-builds" / folder / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(b).hexdigest() == h
        d = Original(b, v)
        install_distance(d, b)
        state = prepare(d, b, a.research / "decompilation" / ("classic-" + v))
        r = Random()
        n = 0
        for seed in (0, 1, 2, 32767, 32768, 65535):
            d.run("srand", seed)
            l.w2c_srand(ct.byref(r), seed)
            assert bytes(r) == d.cpu.mem_read(state, 4)
            for j in range(512):
                assert d.run("rand") == l.w2c_rand(ct.byref(r))
                assert bytes(r) == d.cpu.mem_read(state, 4)
                n += 1
            for i in range(256):
                count, faces, adjust = ((i % 5), (0, 3, 4, 10, 100, 32767)[i % 6], (i % 7) - 3)
                expected = d.run("dice", count, faces, adjust)
                actual = l.w2c_dice(ct.byref(r), count, faces, adjust)
                assert expected == actual and bytes(r) == d.cpu.mem_read(state, 4), (
                    v,
                    seed,
                    i,
                    count,
                    faces,
                    adjust,
                    expected,
                    actual,
                )
                n += 1
        print(f"Classic {v}: {n} original random results and exact 32-bit states matched.")
