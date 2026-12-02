"""Execute Classic movement, path costs and the pathfinder in all three DOS games."""
import argparse
import csv
import ctypes as ct
import hashlib
import itertools
from pathlib import Path
import struct

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX, UC_X86_REG_SP
from compare_dos import (Cache, Distance, Move, Original, Point, VERSIONS, configure,
                         CACHE, MOVE, PATH, STACK, START, WORD, guarded, ptr, setup)

U8, U16 = ct.c_uint8, ct.c_uint16
P8, P16 = ct.POINTER(U8), ct.POINTER(WORD)
TERRAIN, WEIGHTS, OUTPUT = 0xa000, 0xb000, 0x6400
CELLS = 112 * 156


class TileMap(ct.Structure):
    _fields_ = [("tiles", ct.POINTER(U16)), ("classes", P8), ("cost", P16)]


class System(ct.Structure):
    pass


PS, PM = ct.POINTER(System), ct.POINTER(Move)
Allocate = ct.CFUNCTYPE(None, PS, U16)
Prepare = ct.CFUNCTYPE(None, PS, PM, WORD)
Scan = ct.CFUNCTYPE(WORD, PS, PM, WORD)
Action = ct.CFUNCTYPE(None, PS, PM)
System._fields_ = [("cache", ct.POINTER(Cache)), ("weights", P16), ("terrain", P8),
                   ("map", TileMap), ("ready", WORD), ("ai_distance", WORD), ("debug", WORD),
                   ("distance", Distance), ("allocate", Allocate), ("prepare", Prepare),
                   ("scan", Scan), ("trace", Action), ("debug_trace", Action), ("reset", Action),
                   ("search", ct.c_void_p)]


def configure_game(lib):
    configure(lib)
    definitions = {
        "terrainCost": ([PM, U8, ct.c_int, P16], U8),
        "generateCosting": ([PM, P8, WORD, P8], WORD),
        "lordsDirection": ([WORD] * 4, WORD),
        "setShortDist": ([PM, ct.POINTER(TileMap)], WORD),
        "setMoveMemory": ([PS], None), "testMovement": ([PS, PM], WORD),
        "scanThisArmyLoc": ([PS, WORD, Point, WORD, WORD], None),
    }
    for name, (arguments, result) in definitions.items():
        f = getattr(lib, "w2c_" + name)
        f.argtypes, f.restype = arguments, result


class GameplayDOS(Original):
    original_jobs = set()

    def __init__(self, binary, version, directory):
        super().__init__(binary, version)
        self.version = version
        self.events = []
        with (directory / "calls.tsv").open() as stream:
            rels = list(csv.DictReader(stream, delimiter="\t"))
        def targets(name):
            seg, ip = self.entries[name]
            address = f"{seg + 0x1000:04x}:{ip:04x}"
            rows = [r for r in rels if r["caller"] == address and r["callee"]]
            return [16 * (int(r["callee"][:4], 16) - 0x1000) + int(r["callee"][5:], 16) for r in rows]
        pf = targets("testMovement")
        assert len(pf) == 16
        self.jobs = dict(zip((pf[7], pf[8], pf[9], pf[10], pf[13], targets("setMoveMemory")[0]),
                             ("prepare", "scan", "trace", "debug", "reset", "alloc")))
        for address in self.jobs:
            if self.jobs[address] in self.original_jobs:
                continue
            self.cpu.mem_write(address, b"\xcb")
            self.cpu.hook_add(UC_HOOK_CODE, self.external, begin=address, end=address)
        def data_word(entry, relative):
            seg, ip = self.entries[entry]
            return self.word(16 * seg + ip + relative)
        # Immediate segment constants and displacements from setShortDist.
        self.tile_base = 16 * data_word("setShortDist", 0x18)
        self.class_base = 16 * data_word("setShortDist", 0x28) + data_word("setShortDist", 0x2f)
        self.cost_base = self.ds * 16 + data_word("setShortDist", 0xb0)
        self.ai_global = self.ds * 16 + data_word("scanThisArmyLoc", 0x0b)
        self.handles = {34944: WEIGHTS, 17472: TERRAIN, 4280: CACHE}
        for delta, segment in ((12, CACHE), (16, TERRAIN), (20, WEIGHTS)):
            self.cpu.mem_write(self.cache_pointer + delta, struct.pack("<2H", 0, segment))
    def word(self, address):
        return int.from_bytes(self.cpu.mem_read(address, 2), "little")

    def service(self, cpu, address, size, user_data):
        if address != self.lock:
            return super().service(cpu, address, size, user_data)
        sp = cpu.reg_read(UC_X86_REG_SP)
        handle = self.word(16 * STACK + sp + 6)
        assert handle in (CACHE, TERRAIN, WEIGHTS)
        cpu.reg_write(UC_X86_REG_AX, START)
        cpu.reg_write(UC_X86_REG_DX, handle)

    def external(self, cpu, address, size, user_data):
        job = self.jobs[address]
        stack = 16 * STACK + cpu.reg_read(UC_X86_REG_SP) + 4
        if job == "alloc":
            length, zero1, zero2 = struct.unpack("<IHI", cpu.mem_read(stack, 10))
            assert zero1 == zero2 == 0
            self.events.append((job, length))
            cpu.reg_write(UC_X86_REG_AX, 0)
            cpu.reg_write(UC_X86_REG_DX, self.handles[length])
            return
        off, seg = struct.unpack("<HH", cpu.mem_read(stack, 4))
        pointer = 16 * seg + off
        x, y, xx, yy, bonus, status = struct.unpack("<6h", cpu.mem_read(pointer, 12))
        destination = xx * 156 + yy
        assert 0 <= destination < CELLS
        event = (job, x, y, xx, yy, bonus, status)
        if job == "prepare" and self.version == "1.11":
            assert self.word(stack + 4) == self.metric(xx, yy, x, y)
        if job == "scan":
            scan_pass = self.word(stack + 4)
            event += (scan_pass, self.word(ptr(WEIGHTS) + 2 * destination))
            cpu.reg_write(UC_X86_REG_AX, self.scan_results[scan_pass] & 0xffff)
        if job == "trace":
            out, bank = struct.unpack("<HH", cpu.mem_read(pointer + 12, 4))
            cpu.mem_write(16 * bank + out, bytes([2, 3, 4, 255]))
        if job == "reset":
            assert self.word(stack + 4) == 0
        self.events.append(event)

    def memory(self, cache, move, ready, metric, terrain, weights):
        self.prepare(cache, move, ready, metric)
        self.cpu.mem_write(ptr(TERRAIN), bytes(terrain))
        self.cpu.mem_write(ptr(WEIGHTS), bytes(weights))
        for delta, segment in ((4, TERRAIN), (8, WEIGHTS)):
            self.cpu.mem_write(self.cache_pointer + delta, struct.pack("<2H", START, segment))


def check_cost(lib, dos):
    cache, move = setup()
    terrain = (U8 * CELLS)()
    weights = (WORD * CELLS)()
    dos.memory(cache, move, 1, lambda *_: 0, terrain, weights)
    comparisons = 0
    for status, bonus in itertools.product((0, 1, 2), (0, 1, 2, 8, 11)):
        move.status, move.bonus = status, bonus
        dos.cpu.mem_write(ptr(MOVE), bytes(move)[:12])
        for value, latch in itertools.product(range(256), (0, 1)):
            stop = WORD(latch)
            dos.cpu.mem_write(ptr(TERRAIN), bytes([value]))
            dos.cpu.mem_write(ptr(OUTPUT), struct.pack("<h", latch))
            observed = dos.run("terrainCost", START, MOVE, 0, 0, bonus & 8, START, OUTPUT) & 255
            native = lib.w2c_terrainCost(ct.byref(move), value, bonus & 8, ct.byref(stop))
            assert (native, stop.value) == (observed, dos.word(ptr(OUTPUT))), (status, bonus, value, latch)
            comparisons += 1
    terrain[:] = [(i * 89 + (i // 156) * 31) & 255 for i in range(CELLS)]
    for status, bonus, budget, kind, use_output in itertools.product(
            (0, 1, 2), (0, 3, 8), (-1, 0, 15, 255, 30000), range(3), (False, True)):
        move.status, move.bonus = status, bonus
        move.origin = Point(2, 2)
        move.path[:] = ([255] * 200 if kind == 0 else [6, 6, 6] + [255] * 197
                        if kind == 1 else [2] * 200)
        dos.memory(cache, move, 1, lambda *_: 0, terrain, weights)
        out = (U8 * 100)(*[31] * 100)
        dos.cpu.mem_write(OUTPUT * 16, guarded(bytes(out)))
        previous = bytes(out)
        result = dos.run("generateCosting", START, MOVE, budget, START if use_output else 0, OUTPUT if use_output else 0)
        native = lib.w2c_generateCosting(ct.byref(move), terrain, budget, out if use_output else None)
        assert native == result and dos.cpu.mem_read(OUTPUT * 16, 164) == guarded(bytes(out) if use_output else previous)
        comparisons += 1
    return comparisons


def check_short(lib, dos):
    cache, move = setup()
    terrain, weights = (U8 * CELLS)(), (WORD * CELLS)()
    tiles, classes, costs = (U16 * CELLS)(), (U8 * 256)(), (WORD * 128)()
    classes[:] = [i % 6 for i in range(256)]
    costs[:6] = (0, 5, 4, 3, 6, 7)
    dos.cpu.mem_write(dos.class_base, bytes(classes))
    dos.cpu.mem_write(dos.cost_base, bytes(costs))
    tileset = TileMap(tiles, classes, costs)
    count = 0
    for status, old, new in itertools.product((0, 1, 2), range(6), range(6)):
        move.origin, move.to, move.status = Point(7, 8), Point(8, 7), status
        for tile, v in ((8 * 112 + 7, old), (7 * 112 + 8, new)):
            tiles[tile] = 256 + v
            dos.cpu.mem_write(dos.tile_base + 2 * tile, struct.pack("<H", tiles[tile]))
        move.path[:] = [0x89] * 200
        dos.memory(cache, move, 1, lambda *_: 0, terrain, weights)
        native = lib.w2c_setShortDist(ct.byref(move), ct.byref(tileset))
        assert native == dos.run("setShortDist", START, MOVE) and dos.cpu.mem_read(ptr(PATH), 200) == bytes(move.path)
        count += 1
    for args in itertools.product((-32768, 0, 1, 32767), repeat=4):
        assert lib.w2c_lordsDirection(*args) == dos.run("lordsDirection", *args)
        count += 1
    return count


def check_dispatch(lib, dos):
    count = 0
    for action, distance, dst, ready, results, illegal, city, debug, ai in (
        ("test", 2, (-1, 0), True, (0, 0), False, False, 0, False),
        ("test", 2, (112, 100), True, (0, 0), False, False, 0, False),
        ("test", 2, (53, 156), False, (0, 0), False, False, 0, False),
        ("test", 1, (6, 8), True, (0, 0), False, False, 0, False),
        ("test", 14, (9, 8), False, (0, 1), False, False, 13, False),
        ("test", 15, (9, 8), True, (1, 0), False, False, 0, False),
        ("cache0", 4, (10, 11), True, (0, 0), False, False, 0, False),
        ("cache1", 15, (10, 11), True, (0, 0), False, False, 0, False),
        ("test", 7, (10, 11), True, (0, 0), False, False, 0, True),
        ("test", 7, (10, 11), True, (3, 0), True, True, 0, True),
        ("test", 7, (10, 11), True, (1, 0), True, False, 0, False),
        ("test", 7, (10, 11), True, (-7, 0), False, False, 0, False),
        ("ai", 0, (10, 11), False, (0, 1), False, False, 0, True),
        ("ai", 2, (10, 11), True, (0, 0), True, False, 0, True),
        ("alloc", 0, (10, 11), False, (0, 0), False, False, 0, False),
    ):
        cache, move = setup()
        move.to = Point(*dst)
        if action == "cache1":
            cache.slots[0].to = Point(0, 0)
        elif action != "cache0":
            for s in cache.slots:
                s.to = Point(0, 0)
        if ai:
            move.bonus |= 16
        terrain, weights = (U8 * CELLS)(), (WORD * CELLS)()
        index = dst[0] * 156 + dst[1] if 0 <= dst[0] < 112 and 0 <= dst[1] < 156 else 0
        terrain[index], weights[index] = 128 if city else 0, 30001 if illegal else 111
        tiles, classes, costs = (U16 * CELLS)(), (U8 * 256)(), (WORD * 128)()
        costs[0] = 4
        dos.cpu.mem_write(dos.tile_base, bytes(tiles))
        dos.cpu.mem_write(dos.class_base, bytes(classes))
        dos.cpu.mem_write(dos.cost_base, bytes(costs))
        dos.memory(cache, move, int(ready), lambda *_: distance, terrain, weights)
        dos.events, dos.scan_results = [], results
        native_events = []
        distance_calls = []
        @Distance
        def metric(*coords):
            distance_calls.append(coords)
            return distance
        def event(name, m):
            q = m.contents
            return (name, q.origin.x, q.origin.y, q.to.x, q.to.y, q.bonus, q.status)
        @Prepare
        def prepare(_, m, d):
            assert d == distance
            native_events.append(event("prepare", m))
        @Scan
        def scan(_, m, n):
            native_events.append(event("scan", m) + (n, weights[index] & 0xffff))
            return results[n]
        @Action
        def trace(_, m):
            native_events.append(event("trace", m))
            m.contents.path[:4] = [2, 3, 4, 255]
        system = System(ct.pointer(cache), weights, terrain, TileMap(tiles, classes, costs), int(ready), 0,
                        debug, metric, Allocate(lambda _, n: native_events.append(("alloc", n))), prepare,
                        scan, trace, Action(lambda _, m: native_events.append(event("debug", m))),
                        Action(lambda _, m: native_events.append(event("reset", m))))
        # Simulate the uninitialized two-byte debug key in the original's stack frame.
        dos.cpu.mem_write(16 * STACK + 0xfdfc, struct.pack("<h", debug))
        if action == "ai":
            lib.w2c_scanThisArmyLoc(ct.byref(system), 17, move.to, move.status, move.bonus & ~16)
            dos.run("scanThisArmyLoc", 17, *dst, move.status, move.bonus & ~16)
            assert system.ai_distance == dos.word(dos.ai_global) == 17
        elif action == "alloc":
            lib.w2c_setMoveMemory(ct.byref(system))
            dos.run("setMoveMemory")
        else:
            result = lib.w2c_testMovement(ct.byref(system), ct.byref(move))
            observed = dos.run("testMovement", START, MOVE)
            assert result == observed, (action, distance, dst, result, observed)
            assert bytes(move.path) == dos.cpu.mem_read(ptr(PATH), 200)
        assert dos.events == native_events, (dos.version, action, dos.events, native_events)
        assert distance_calls == dos.distance_calls
        assert bytes(cache) == dos.cpu.mem_read(ptr(CACHE), ct.sizeof(cache))
        assert bytes(weights) == dos.cpu.mem_read(ptr(WEIGHTS), 2 * CELLS)
        assert bytes(terrain) == dos.cpu.mem_read(ptr(TERRAIN), CELLS)
        assert dos.word(dos.ready) == system.ready
        count += 1
    return count


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("library", type=Path)
    parser.add_argument("research", type=Path, help="local Warlords 2 research folder")
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    lib = ct.CDLL(str(args.library.resolve()))
    configure_game(lib)
    for version, (directory, expected) in VERSIONS.items():
        image = (args.research / "references/local-builds" / directory / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(image).hexdigest() == expected
        dos = GameplayDOS(image, version, args.research / "decompilation" / ("classic-" + version))
        sums = [checker(lib, dos) for checker in (check_cost, check_short, check_dispatch)]
        print(f"Classic {version}: {sums[0]} cost, {sums[1]} adjacent movement, {sums[2]} pathfinder cases matched.")
