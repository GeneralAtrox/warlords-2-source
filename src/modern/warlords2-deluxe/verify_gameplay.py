"""Compare the movement overlay, palette wrappers and file checksum with the six DOS games."""
import argparse
import ctypes as ct
import itertools
from pathlib import Path
import struct

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DS, UC_X86_REG_SP
from verify_originals import (DATA, STACK, U8, U16, I16, U32, BYTES, COLORS, Palette,
                              Original, EDITIONS, native_library)


class Point(ct.Structure):
    _fields_ = [("x", I16), ("y", I16)]


class Move(ct.Structure):
    _fields_ = [("start", Point), ("to", Point), ("bonus", I16), ("status", I16), ("path", U8 * 200)]


class Route(ct.Structure):
    _fields_ = [("count", I16), ("status", I16), ("bonus", I16), ("start", Point), ("to", Point), ("path", U8 * 200)]


Cache = Route * 20
PM, PC, PI = ct.POINTER(Move), ct.POINTER(Route), ct.POINTER(I16)
CENTRE = ct.CFUNCTYPE(None, ct.c_void_p, I16, I16)
OPEN = ct.CFUNCTYPE(I16, ct.c_void_p, ct.c_char_p, U16)
READ_FILE = ct.CFUNCTYPE(U16, ct.c_void_p, I16, BYTES, U16)
CLOSE = ct.CFUNCTYPE(None, ct.c_void_p, I16)
CELLS = 112 * 156


class Frame(ct.Structure):
    _fields_ = [("terrain", U8 * CELLS), ("cache", Cache), ("weights", I16 * CELLS)]


class Table(ct.Structure):
    _fields_ = [("tiles", BYTES), ("classes", ct.POINTER(ct.c_int8)), ("costs", PI)]


ALLOC = ct.CFUNCTYPE(ct.c_void_p, ct.c_void_p)
LEGAL = ct.CFUNCTYPE(None, ct.c_void_p, PM, I16)
SCAN = ct.CFUNCTYPE(I16, ct.c_void_p, PM, I16)
GENERATE = ct.CFUNCTYPE(None, ct.c_void_p, PM)


class Bounds(ct.Structure):
    _fields_ = [("low", Point), ("high", Point)]


class ScanState(ct.Structure):
    _fields_ = [("active", Bounds), ("limit", Bounds), ("positive", Point), ("negative", Point),
                ("phase", I16), ("scanned", I16), ("reached", I16), ("random_map", I16), ("port_penalty", I16)]


class City(ct.Structure):
    _fields_ = [("position", Point), ("owner", ct.c_int8)]


REFRESH = ct.CFUNCTYPE(None, ct.c_void_p)


class World(ct.Structure):
    _fields_ = [("flags", BYTES), ("cities", ct.POINTER(City)), ("random_costs", PI),
                ("city_count", I16), ("side", I16), ("computer", I16), ("hidden", I16),
                ("legality_set", I16), ("terrain_player", I16), ("refresh_costs", REFRESH)]


class Finder(ct.Structure):
    _fields_ = [("frame", ct.POINTER(Frame)), ("ready", I16), ("radius", I16), ("table", Table),
                ("context", ct.c_void_p), ("allocate", ALLOC), ("legal", LEGAL), ("scan", SCAN),
                ("generate", GENERATE), ("reset", LEGAL), ("search", ScanState), ("world", World)]


class FileDriver(ct.Structure):
    _fields_ = [("context", ct.c_void_p), ("open", OPEN), ("read", READ_FILE), ("close", CLOSE)]


def configure(lib):
    signatures = {
        "setShortDist": (I16, [PM, I16, I16, I16]), "terrainInfo": (I16, [U8, PI, PI]),
        "terrainCost": (I16, [PM, U8, I16, PI]), "generateCosting": (I16, [PM, BYTES, I16, BYTES]),
        "onStorePath": (I16, [PC, Point, ct.c_uint]), "clearStore": (None, [PC, ct.c_uint]),
        "clearStorePaths": (None, [PC, ct.c_int]), "checkThisStore": (I16, [PC, PM, ct.c_uint]),
        "checkStore": (I16, [PC, PM, ct.c_int]), "setStorePath": (None, [PC, I16, PM, ct.c_int]),
        "andTrackIt": (None, [PM, ct.c_void_p, CENTRE]),
        "clearPaletteAttributes": (None, [BYTES]),
        "xFadeToBlack": (None, [ct.POINTER(Palette), BYTES]),
        "xFadeToColor": (None, [ct.POINTER(Palette), BYTES, I16, I16, I16]),
        "xFadePortionToBlack": (None, [ct.POINTER(Palette), BYTES, U16, U16]),
        "xFileCRC32": (U32, [ct.POINTER(FileDriver), ct.c_char_p]),
        "testMovement": (I16, [ct.POINTER(Finder), PM]),
        "scanThisArmyLoc": (None, [ct.POINTER(Finder), I16, I16, I16, I16, I16]),
        "setMoveMemory": (None, [ct.POINTER(Finder)]), "unlockMapSystem": (None, []),
        "lockMapSystem": (ct.c_void_p, [ct.POINTER(Finder)]),
        "inPortCity": (I16, [ct.POINTER(Table), I16, I16]),
    }
    signatures["resetCity"] = (None, [ct.POINTER(Finder), I16, I16])
    signatures["resetLegal"] = signatures["setLegal"] = (None, [ct.POINTER(Finder), PM, I16])
    signatures["setTerrain"] = (None, [ct.POINTER(Finder), I16, I16])
    signatures["generatePath"] = (None, [ct.POINTER(Finder), PM])
    signatures["doScan"] = (I16, [ct.POINTER(Finder), PM, I16])
    for i in range(1, 5):
        signatures["trySweep" + str(i)] = (None, [ct.POINTER(ScanState), ct.POINTER(Frame), PM])
    for name, (result, args) in signatures.items():
        fn = getattr(lib, "w2d_" + name)
        fn.argtypes, fn.restype = args, result


M = (0x100, STACK >> 4)
PATH = 0x400
PORT = 0x600


class Gameplay(Original):
    def location(self, name, disp=0):
        seg, off = self.entries[name]
        return seg * 16 + off + disp

    def word(self, where):
        return struct.unpack("<H", self.cpu.mem_read(where, 2))[0]

    def patch_call(self, name, delta, callback):
        at = self.location(name, delta)
        op = self.cpu.mem_read(at, 1)[0]
        if op == 0xe8:
            target = at + 3 + struct.unpack("<h", self.cpu.mem_read(at + 1, 2))[0]
        else:
            assert op == 0x9a
            off, seg = struct.unpack("<HH", self.cpu.mem_read(at + 1, 4))
            target = seg * 16 + off
        previous=bytes(self.cpu.mem_read(target,1))
        self.cpu.mem_write(target, b"\xcb")
        hook=self.cpu.hook_add(UC_HOOK_CODE, callback, begin=target, end=target)
        return target,previous,hook

    def setup(self):
        ds = self.cpu.reg_read(UC_X86_REG_DS) * 16
        self.ready = ds + self.word(self.location("clearStorePaths", 6))
        frame_ptr = ds + self.word(self.location("terrainCost", 0x18))
        self.cpu.mem_write(frame_ptr, struct.pack("<HH", 0, DATA >> 4))
        self.patch_call("terrainCost", 9, lambda *args: None)  # Map the already resident test EMS page.
        self.map_base = self.word(self.location("setShortDist", 0x1e)) * 16
        cls_seg = self.word(self.location("setShortDist", 0x2c)) * 16
        cls_off = self.word(self.location("setShortDist", 0x33))
        self.classes = cls_seg + cls_off
        self.cost_table = ds + self.word(self.location("setShortDist", 0x9a))
        self.attr = ds + self.word(self.location("clearPaletteAttributes", 10))
        centre_seg = self.word(self.location("andTrackIt", 0x1d))
        self.display = centre_seg * 16 + self.word(self.location("andTrackIt", 0x27))

        def centre(cpu, *unused):
            args = tuple(struct.unpack("<2h", self.args(4)))
            assert self.cpu.mem_read(self.display, 4) == struct.pack("<2h", *args)
            self.centred.append(args)

        def open_file(cpu, *unused):
            off, seg, flags = struct.unpack("<3H", self.args(6))
            name = bytes(cpu.mem_read(seg * 16 + off, 12)).split(b"\0")[0]
            self.file_events.append(("open", name, flags))
            cpu.reg_write(UC_X86_REG_AX, self.file_handle & 0xffff)

        def close(cpu, *unused):
            self.file_events.append(("close", *struct.unpack("<H", self.args(2))))

        self.patch_call("andTrackIt", 0x3c, centre)
        self.patch_call("xFileCRC32", 0x17, open_file)
        self.patch_call("xFileCRC32", 0x39, close)

    def setup_dispatch(self, keep_search=False):
        ds = self.cpu.reg_read(UC_X86_REG_DS) * 16
        self.radius = ds + self.word(self.location("scanThisArmyLoc", 11))
        self.ems_pointer = ds + self.word(self.location("setMoveMemory", 13))
        self.cpu.mem_write(self.ems_pointer, struct.pack("<HH", 0, DATA >> 4))
        def alloc(cpu, *unused):
            self.dispatch.append(("allocate",))
            cpu.reg_write(UC_X86_REG_AX, 31)
        self.patch_call("setMoveMemory", 3, alloc)
        def boundary(label, has_word):
            def call(cpu, *unused):
                off, seg = struct.unpack("<HH", self.args(4))
                start = off + seg * 16
                move = struct.unpack("<6h2H", cpu.mem_read(start, 16))
                path = move[6] + 16 * move[7]
                args = (I16(self.word(STACK + cpu.reg_read(UC_X86_REG_SP) + 8)).value,) if has_word else ()
                self.dispatch.append((label, *args, *move[:6], bytes(cpu.mem_read(path, 6))))
                if label == "scan":
                    cpu.reg_write(UC_X86_REG_AX, self.scan_results[args[0]] & 0xffff)
                elif label == "generate":
                    cpu.mem_write(path, b"\x02\x02\xff")
            return call
        for label, off, more in (("legal", 0xf3, True), ("scan", 0x185, True),
                                 ("generate", 0x1b6, False), ("reset", 0x1f9, True)):
            if keep_search and label in ("scan", "generate"):
                continue
            self.patch_call("testMovement", off, boundary(label, more))

    def args(self, count):
        return self.cpu.mem_read(STACK + self.cpu.reg_read(UC_X86_REG_SP) + 4, count)

    def write_move(self, move):
        self.cpu.mem_write(STACK + M[0], bytes(move)[:12] + struct.pack("<HH", PATH, STACK >> 4))
        self.cpu.mem_write(STACK + PATH, bytes(move.path))


def movement(dos, lib):
    checks = 0
    grid = (U8 * (112 * 156))(*(i * 23 % 256 for i in range(112 * 156)))
    dos.cpu.mem_write(DATA, bytes(grid))
    move = Move(Point(10, 10), Point(11, 11), 0, 0)
    for source, dest, cost, group in itertools.product((1, 2, 3, 4), (1, 2, 3, 4), (0, 1, 7), (1, 2)):
        move.status = group
        move.path[0] = 123
        dos.write_move(move)
        for x, y, klass, tile in [(10, 10, source, 4), (11, 11, dest, 5)]:
            dos.cpu.mem_write(dos.map_base + 2 * (y * 112 + x), bytes([tile]))
            dos.cpu.mem_write(dos.classes + tile, bytes([klass]))
        dos.cpu.mem_write(dos.cost_table + 2 * dest, struct.pack("<h", cost))
        result, _ = dos.run("setShortDist", *M)
        assert result == lib.w2d_setShortDist(ct.byref(move), source, dest, cost)
        assert dos.cpu.mem_read(STACK + PATH, 200) == bytes(move.path)
        checks += 1

    for tile in range(256):
        dos.cpu.mem_write(DATA + 10 * 156 + 10, bytes([tile]))
        sea, land = I16(-1), I16(-1)
        val, _ = dos.run("terrainInfo", 10, 10, PORT, STACK >> 4, PORT + 2, STACK >> 4)
        assert val == lib.w2d_terrainInfo(tile, ct.byref(sea), ct.byref(land))
        assert struct.unpack("<2h", dos.cpu.mem_read(STACK + PORT, 4)) == (sea.value, land.value)
        checks += 1
        for group, path_bonus, group_bonus, initial in ((0, 32, 3, 0), (1, 32, 1, 0), (1, 8, 2, 0),
                                                        (1, 40, 3, 0), (2, 0, 0, 0), (1, 0, 0, 1)):
            move.status, move.bonus = group, group_bonus
            dos.write_move(move)
            stop = I16(initial)
            dos.cpu.mem_write(STACK + PORT, struct.pack("<h", initial))
            val, _ = dos.run("terrainCost", *M, 10, 10, path_bonus, PORT, STACK >> 4)
            assert val == lib.w2d_terrainCost(ct.byref(move), tile, path_bonus, ct.byref(stop))
            assert dos.word(STACK + PORT) == stop.value
            checks += 1
    dos.cpu.mem_write(DATA, bytes(grid))
    for path, start in [([2] * 100, (11, 50)), ([0] * 200, (5, 5)), ([8] * 200, (10, 10)),
                        ([2, 3, 0, 255], (7, 7)), ([255], (0, 0))]:
        for group, budget, record in itertools.product((0, 1, 2), (-1, 12, 127), (False, True)):
            move.start = Point(*start)
            move.status, move.bonus = group, 43
            move.path[:] = (path + [255] * 200)[:200]
            dos.write_move(move)
            dos.cpu.mem_write(STACK + PORT, b"\x5a" * 102)
            out = (U8 * 100)(*[90] * 100)
            val, _ = dos.run("generateCosting", *M, budget, PORT + 1 if record else 0, STACK >> 4 if record else 0)
            assert val == lib.w2d_generateCosting(ct.byref(move), grid, budget, out if record else None)
            assert dos.cpu.mem_read(STACK + PORT, 102) == b"\x5a" + bytes(out) + b"\x5a"
            checks += 1
    return checks


def cache_cases(dos, lib):
    checks = 0
    for name in ("clearStore", "clearStorePaths", "onStorePath", "checkThisStore", "checkStore", "setStorePath"):
        for index in range(20):
            for mode in (0, 1, 2, 3):
                route = Cache()
                move = Move(Point(52, 50), Point(57, 50), 3, 1)
                move.path[:] = [90] * 200
                for i, entry in enumerate(route):
                    entry.count, entry.bonus, entry.status = 5, 3, 1
                    entry.start, entry.to = Point(50, 50), Point(57 + int(i != index), 50)
                    entry.path[:] = [2] * 7 + [255] * 193
                if mode == 1: route[index].count = 0
                if mode == 2: route[index].path[1] = 255
                if mode == 3: move.start = Point(52, 48)
                before = bytes(route)
                dos.cpu.mem_write(DATA + 0x443f, b"\x5a" + before + b"\x5a")
                dos.write_move(move)
                if name == "clearStore":
                    dos.run(name, index)
                    lib.w2d_clearStore(route, index)
                elif name == "clearStorePaths":
                    dos.cpu.mem_write(dos.ready, struct.pack("<H", mode))
                    dos.run(name)
                    lib.w2d_clearStorePaths(route, mode)
                elif name == "onStorePath":
                    val, _ = dos.run(name, move.start.x, move.start.y, index)
                    assert I16(val).value == lib.w2d_onStorePath(route, move.start, index)
                elif name in ("checkThisStore", "checkStore"):
                    arg = index if name == "checkThisStore" else mode
                    val, _ = dos.run(name, *M, arg)
                    assert val == getattr(lib, "w2d_" + name)(route, ct.byref(move), arg)
                else:
                    length = (0, 1, 7, 20)[mode]
                    dos.run(name, length, *M, mode)
                    lib.w2d_setStorePath(route, length, ct.byref(move), mode)
                assert dos.cpu.mem_read(DATA + 0x443f, 4282) == b"\x5a" + bytes(route) + b"\x5a", (name, index, mode)
                assert dos.cpu.mem_read(STACK + PATH, 200) == bytes(move.path)
                checks += 1
    for x, path in [(2, [2, 6, 1, 0, 255]), (0, [6, 2, 255]), (10, [255]), (0, [8] * 199 + [255])]:
        move = Move(Point(x, 8), Point(0, 0), 3, 1)
        move.path[:] = (path + [255] * 200)[:200]
        dos.write_move(move)
        dos.centred = []
        dos.run("andTrackIt", *M)
        emitted = []
        observe = CENTRE(lambda _, a, b: emitted.append((a, b)))
        lib.w2d_andTrackIt(ct.byref(move), None, observe)
        assert dos.centred == emitted
        checks += 1
    return checks


def services(dos, lib):
    checks = 0
    initial = bytes(range(256))
    for name, args in [("clearPaletteAttributes", ()), ("xFadeToBlack", ()), ("xFadeToColor", (20, 30, 63)),
                       ("xFadePortionToBlack", (11, 16)), ("xFadePortionToBlack", (255, 0))]:
        dos.input_rgb = bytes((n * 61) % 256 for n in range(3 * (args[1] if name == "xFadePortionToBlack" else 256)))
        dos.events, dos.result_rgb = [], None
        dos.cpu.mem_write(dos.attr - 1, b"!" + initial + b"!")
        dos.run(name, *args)
        attr = (U8 * 258).from_buffer_copy(b"!" + initial + b"!")
        pointer = ct.cast(ct.byref(attr, 1), BYTES)
        events, emitted = [], []
        @COLORS
        def load(_, first, count, out):
            events.append(("get_palette", first, count))
            ct.memmove(out, dos.input_rgb, count * 3)
        @COLORS
        def submit(_, first, count, src):
            assert bytes(attr)[1:257] == initial
            events.append(("submit_palette", first, count))
            emitted.append(ct.string_at(src, count * 3))
        palette = Palette(None, load, submit)
        if name == "clearPaletteAttributes": lib.w2d_clearPaletteAttributes(pointer)
        else: getattr(lib, "w2d_" + name)(ct.byref(palette), pointer, *args)
        assert events == dos.events and (emitted[-1] if emitted else None) == dos.result_rgb
        assert dos.cpu.mem_read(dos.attr - 1, 258) == bytes(attr) == b"!" + bytes(256) + b"!"
        checks += 1
    for handle, chunks in [(-5, []), (43, [b""]), (43, [b"abc", b"123456", b""]), (43, [initial, b"123", b""])]:
        dos.cpu.mem_write(STACK + PORT, b"ARMIES.DAT\0")
        dos.file_handle, dos.file_events, dos.pending = handle, [], list(chunks)
        ax, dx = dos.run("xFileCRC32", PORT, STACK >> 4)
        events, pending = [], list(chunks)
        @OPEN
        def start(_, filename, flags):
            events.append(("open", filename, flags))
            return handle
        @READ_FILE
        def read(_, got, dest, cap):
            assert got == handle and cap == 256
            chunk = pending.pop(0)
            ct.memmove(dest, chunk, len(chunk))
            return len(chunk)
        @CLOSE
        def close(_, got):
            events.append(("close", got))
        driver = FileDriver(None, start, read, close)
        assert lib.w2d_xFileCRC32(ct.byref(driver), b"ARMIES.DAT") == (dx << 16 | ax)
        assert events == dos.file_events and not pending and not dos.pending
        checks += 1
    return checks


def pathfinder(dos, lib):
    dos.setup_dispatch()
    checks = 0
    tiles = (U8 * (2 * CELLS))()
    classes = (ct.c_int8 * 256)(*range(12))
    costs = (I16 * 12)(*[3] * 12)
    table = Table(tiles, classes, costs)
    dos.cpu.mem_write(dos.classes, bytes(classes)[:12])
    dos.cpu.mem_write(dos.cost_table, bytes(costs))
    for x, y, adjust in [(10, 10, 0), (10, 10, 1), (10, 10, 2), (10, 10, 3), (2, 1, 0), (110, 80, 0)]:
        directions = (0, 2, 2, 4, 4, 4, 6, 6, 6, 0, 0, 0)
        dx, dy = (0, 1, 1, 1, 0, -1, -1, -1), (-1, -1, 0, 1, 1, 1, 0, -1)
        for index, klass in itertools.product(range(13), (1, 2, 3, 4)):
            ct.memset(tiles, 0, len(tiles))
            px, py = x, y
            if adjust & 1:
                px -= 1
                tiles[2 * (py * 112 + px)] = 10
            if adjust & 2:
                py -= 1
                tiles[2 * (py * 112 + px)] = 10
            for key in directions[:index + 1]:
                px += dx[key]
                py += dy[key]
            if index < 12 and 0 <= px < 112 and 0 <= py < 156:
                tiles[2 * (py * 112 + px)] = klass
            dos.cpu.mem_write(dos.map_base, bytes(tiles))
            val, _ = dos.run("inPortCity", x, y)
            assert val == lib.w2d_inPortCity(ct.byref(table), x, y), (x, y, adjust, index, klass)
            checks += 1

    ct.memset(tiles, 0, len(tiles))
    dos.cpu.mem_write(dos.map_base, bytes(tiles))
    for name, distance, initially_ready, cached, ai, allowed, scans in (
        ("testMovement", distance, ready, cached, ai, legal, scans)
        for distance, ready, cached, ai, legal, scans in itertools.product(
            (-15, 0, 1, 14, 15, 105), (0, 1), (None, 0, 19), (0, 16),
            (0, 1, 2), ((0, 0), (1, 0), (0, 1), (2, 0)))
    ):
        frame = Frame()
        move = Move(Point(10, 10), Point(10 + distance, 10), ai, 1)
        move.path[:] = [90] * 200
        if cached is not None:
            slot = frame.cache[cached]
            slot.count, slot.status, slot.bonus, slot.start, slot.to = 1, 1, ai, move.start, move.to
            slot.path[:] = [2, 255] + [98] * 198
        if 0 <= move.to.x < 112:
            target = move.to.x * 156 + move.to.y
            frame.weights[target] = 0 if allowed == 1 else 30001
            frame.terrain[target] = 128 if allowed == 2 else 0
        dos.cpu.mem_write(DATA, bytes(frame))
        dos.cpu.mem_write(dos.ready, struct.pack("<h", initially_ready))
        dos.write_move(move)
        dos.dispatch, dos.scan_results = [], scans
        val, _ = dos.run(name, *M)
        native = []
        def record(label, pointer, *args):
            m = pointer.contents
            native.append((label, *args, m.start.x, m.start.y, m.to.x, m.to.y,
                           m.bonus, m.status, bytes(m.path[:6])))
        @ALLOC
        def alloc(_):
            native.append(("allocate",))
            return ct.addressof(frame)
        @SCAN
        def scan(_, mv, num):
            record("scan", mv, num)
            return scans[num]
        @GENERATE
        def generate(_, mv):
            record("generate", mv)
            mv.contents.path[:3] = [2, 2, 255]
        finder = Finder(ct.pointer(frame), initially_ready, 0, table, None, alloc,
                        LEGAL(lambda _, mv, d: record("legal", mv, d)), scan, generate,
                        LEGAL(lambda _, mv, d: record("reset", mv, d)))
        assert I16(val).value == lib.w2d_testMovement(ct.byref(finder), ct.byref(move))
        assert native == dos.dispatch and dos.word(dos.ready) == finder.ready
        assert bytes(frame) == dos.cpu.mem_read(DATA, ct.sizeof(frame))
        assert bytes(move.path) == dos.cpu.mem_read(STACK + PATH, 200)
        checks += 1

    for name, ready in itertools.product(("setMoveMemory", "lockMapSystem", "unlockMapSystem", "scanThisArmyLoc"), (0, 1)):
        frame = Frame()
        ct.memset(ct.addressof(frame.cache), 90, ct.sizeof(Cache))
        finder.frame, finder.ready = ct.pointer(frame), ready
        dos.cpu.mem_write(DATA, bytes(frame))
        dos.cpu.mem_write(dos.ready, struct.pack("<h", ready))
        native.clear()
        dos.dispatch = []
        args = (19, 12, 15, 1, 7) if name == "scanThisArmyLoc" else ()
        ax, dx = dos.run(name, *args)
        if name == "unlockMapSystem": lib.w2d_unlockMapSystem()
        else:
            out = getattr(lib, "w2d_" + name)(ct.byref(finder), *args)
            if name == "lockMapSystem": assert out == ct.addressof(frame) and (dx << 4) + ax == DATA
        if name == "scanThisArmyLoc": assert finder.radius == dos.word(dos.radius) == 19
        assert dos.dispatch == native and bytes(frame) == dos.cpu.mem_read(DATA, ct.sizeof(frame))
        assert dos.word(dos.ready) == finder.ready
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
    assert ct.sizeof(Route) == 214 and ct.sizeof(Move) == 212
    for version in EDITIONS:
        dos = Gameplay(args.research, version)
        dos.setup()
        counts = [test(dos, lib) for test in (movement, cache_cases, services, pathfinder)]
        print(f"{version}: {counts[0]} terrain/path, {counts[1]} cache/tracking, "
              f"{counts[2]} palette/file and {counts[3]} pathfinder cases passed.")
