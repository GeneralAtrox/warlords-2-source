"""Differential tests for all four sweeps, the scan dispatcher and reverse path tracing."""
import argparse
import ctypes as ct
import itertools
from pathlib import Path
import struct

from unicorn.x86_const import UC_X86_REG_DS
from verify_gameplay import (Bounds, CELLS, DATA, EDITIONS, Finder, Frame, Gameplay, I16, LEGAL, M, Move,
                             PATH, Point, STACK, Table, U8, configure, native_library)


class SearchOracle:
    def __init__(self, dos):
        self.dos = dos
        ds = dos.cpu.reg_read(UC_X86_REG_DS) * 16
        self.base = ds + dos.word(dos.location("doScan", 0x52)) - 12
        self.random = ds + dos.word(dos.location("generatePath", 0x11d))
        self.phase = ds + dos.word(dos.location("doScan", 0x364))
        self.radius = ds + dos.word(dos.location("scanThisArmyLoc", 11))
        dos.cpu.mem_write(self.base + 0x1a, struct.pack("<2H", *M))
        self.write(self.base + 0x2a, 155)
        self.write(self.base + 0x2c, 111)
        classes = (ct.c_int8 * 256)(*(i % 5 for i in range(256)))
        tiles = (U8 * (CELLS * 2))(*(i // 2 % 256 if i % 2 == 0 else 0 for i in range(2 * CELLS)))
        self.table = Table(tiles, classes, None)
        dos.cpu.mem_write(dos.classes, bytes(classes))
        dos.cpu.mem_write(dos.map_base, bytes(tiles))
        self.blocked = struct.pack("<h", 30001) * CELLS

    def write(self, address, val):
        self.dos.cpu.mem_write(address, struct.pack("<h", val))

    def frame(self):
        f = Frame()
        ct.memmove(f.weights, self.blocked, len(self.blocked))
        return f

    def fields(self, finder):
        s = finder.search
        return {self.phase: s.phase, self.radius: finder.radius, self.random: s.random_map,
                self.random + 2: s.port_penalty,
                **{self.base + offset: value for offset, value in (
                    (0, s.positive.x), (2, s.positive.y), (4, s.negative.x), (6, s.negative.y),
                    (0x12, s.active.high.y), (0x14, s.active.high.x),
                    (0x16, s.active.low.y), (0x18, s.active.low.x),
                    (0x1e, s.limit.low.y), (0x20, s.limit.low.x),
                    (0x22, s.limit.high.y), (0x24, s.limit.high.x),
                    (0x26, s.reached), (0x2e, s.scanned))}}

    def prepare(self, finder, frame, move):
        finder.frame, finder.table = ct.pointer(frame), self.table
        for addr, val in self.fields(finder).items(): self.write(addr, val)
        self.dos.write_move(move)
        self.dos.cpu.mem_write(DATA, bytes(frame))

    def compare(self, finder, frame, move):
        for addr, val in self.fields(finder).items():
            original = I16(self.dos.word(addr)).value
            assert original == val, (hex(addr-self.base), original, val)
        assert bytes(frame) == self.dos.cpu.mem_read(DATA, ct.sizeof(Frame))
        assert bytes(move)[:12] == self.dos.cpu.mem_read(STACK + M[0], 12)
        assert bytes(move.path) == self.dos.cpu.mem_read(STACK + PATH, 200)


def sweep_cases(o, lib):
    checks = 0
    for quadrant, (x, y), mode, group in itertools.product(range(1, 5),
            ((0,0), (111,0), (0,155), (111,155), (0,78), (56,0), (111,78), (56,155), (52,70)),
            (0, 1), (1, 2)):
        f, finder = o.frame(), Finder()
        s = finder.search
        for px in range(max(0,x-4), min(112,x+5)):
            for py in range(max(0,y-4), min(156,y+5)):
                i = 156 * px + py
                f.terrain[i] = (px * 29 + py * 67) % 256
                f.weights[i] = 30000 if (px + py) % 7 else 30001
        mid = 156*x + y
        f.weights[mid], f.terrain[mid] = -10, 27
        tx, ty = max(0,x-1), max(0,y-1)
        for nx, ny in ((tx,ty), (x,y), (min(111,x+1),min(155,y+1))):
            f.terrain[156*nx+ny] |= 24
        move = Move(Point(x,y), Point(tx,ty), 3, group)
        s.active = Bounds(Point(max(0,x-3), max(0,y-3)), Point(min(111,x+3),min(155,y+3)))
        s.limit = Bounds(Point(max(0,x-2), max(0,y-1)), Point(min(111,x+2),min(155,y+2)))
        s.random_map, s.port_penalty = mode, 17
        name = "trySweep" + str(quadrant)
        o.prepare(finder, f, move)
        o.dos.run(name)
        getattr(lib, "w2d_" + name)(ct.byref(s), ct.byref(f), ct.byref(move))
        o.compare(finder, f, move)
        checks += 1
    return checks


def scan_cases(o, lib):
    checks = 0
    for mode, phase, bonus, radius, pass_number in itertools.product((0,1), (-2,0,1,32767),
                                                                    (0,16), (0,3), (0,1)):
        finder, f = Finder(), o.frame()
        s = finder.search
        s.phase, s.random_map, s.port_penalty = phase, mode, 12
        s.positive, s.negative = Point(3,4), Point(5,6)
        finder.radius = radius
        move = Move(Point(8,9), Point(13,10), bonus, 1)
        for x in range(5,16):
            for y in range(6,14):
                offset = x*156 + y
                f.weights[offset] = 30000 if x != 11 or y == 12 else 30001
                f.terrain[offset] = 16 | (1 + (x*y) % 6)
        f.weights[8*156+9] = -10
        o.prepare(finder, f, move)
        result, _ = o.dos.run("doScan", *M, pass_number)
        assert result == lib.w2d_doScan(ct.byref(finder), ct.byref(move), pass_number)
        o.compare(finder, f, move)
        checks += 1
    return checks


def trace_cases(o, lib):
    checks = 0
    for mode, group, layout in itertools.product((0,1), (1,2), range(10)):
        finder, f = Finder(), o.frame()
        finder.search.random_map = mode
        move = Move(Point(31,25), Point(35,28), 0, group)
        for x in range(30,37):
            for y in range(24,30):
                i = x*156+y
                f.terrain[i] = (8, 16, 24)[(x+y+layout)%3]
                f.weights[i] = (abs(x-31)+abs(y-25))*2 + 10
                if (x*y+layout)%7 == 0: f.weights[i] = -f.weights[i]
        if layout == 1: move.start = Point(35,28)
        if layout == 2: move.to = Point(0,0)
        if layout == 3: move.to = Point(111,155)
        if layout == 4: f.weights[33*156+27] = 30000
        if layout == 5: f.weights[32*156+26] = 30001
        if layout == 6: f.weights[35*156+28] = -32768
        if layout == 7:
            for x in range(30,37):
                for y in range(24,30): f.weights[x*156+y] = 5
            move.start = Point(1,1)
        if layout == 8: f.weights[35*156+28] = 32767
        if layout == 9: move.to = Point(30,24)
        move.path[:] = [0xa5]*200
        o.prepare(finder, f, move)
        o.dos.run("generatePath", *M)
        lib.w2d_generatePath(ct.byref(finder), ct.byref(move))
        o.compare(finder, f, move)
        checks += 1
    return checks


def connected_cases(o, lib):
    checks = 0
    o.dos.setup_dispatch(keep_search=True)
    for mode, group, connected, bonus in itertools.product((0,1), (1,2), (0,1), (0,16)):
        f, finder = o.frame(), Finder()
        move = Move(Point(7,6), Point(15,9), bonus, group)
        move.path[:] = [0xa5]*200
        s = finder.search
        s.random_map, s.phase, s.port_penalty = mode, 32767, 13
        finder.ready, finder.radius = 1, 4
        native = []
        def record(label):
            def callback(context, ref, arg):
                m = ref.contents
                native.append((label, arg, m.start.x, m.start.y, m.to.x, m.to.y,
                               m.bonus, m.status, bytes(m.path[:6])))
            return LEGAL(callback)
        finder.legal, finder.reset = record("legal"), record("reset")
        for x in range(5,18):
            for y in range(4,12):
                i = x*156+y
                f.weights[i] = 30001 if x == 12 and (not connected or y != 10) else 30000
                f.terrain[i] = 17 + (x+y)%4
        o.prepare(finder, f, move)
        o.write(o.dos.ready, 1)
        o.dos.dispatch = []
        result, _ = o.dos.run("testMovement", *M)
        assert result == lib.w2d_testMovement(ct.byref(finder), ct.byref(move))
        assert native == o.dos.dispatch
        if not bonus:
            assert bool(result) == bool(connected)
            assert bool(f.cache[0].count) == bool(connected)
        o.compare(finder, f, move)
        checks += 1
    return checks


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("library", type=Path)
    parser.add_argument("--research", type=Path, required=True)
    args = parser.parse_args()
    if not __debug__: raise SystemExit("Run Python without -O to enable the comparisons.")
    lib = native_library(args.library)
    configure(lib)
    for version in EDITIONS:
        dos = Gameplay(args.research, version)
        dos.setup()
        oracle = SearchOracle(dos)
        counts = [test(oracle, lib) for test in (sweep_cases, scan_cases, trace_cases, connected_cases)]
        print(f"{version}: {counts[0]} sweeps, {counts[1]} wavefronts, {counts[2]} route traces and {counts[3]} integrated paths passed.")
