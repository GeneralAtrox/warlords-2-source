"""Run the Classic map display code from each DOS executable and compare the C implementation."""

import argparse
import ctypes as ct
import hashlib
import itertools
from pathlib import Path
import random
import struct
from army_orders_dos import Army, Preview
from compare_dos import Point
from turn_dos import Item

from map_picture_dos import Machine, HERE, HEAP, VERSIONS, rows

U8 = ct.c_uint8
I16 = ct.c_int16
BUF = ct.POINTER(U8)
CELL_COUNT = 112 * 156
DISPLAY_BYTES = 678
Display = U8 * DISPLAY_BYTES


class Actors(ct.Structure):
    _fields_ = [
        ("armies", ct.POINTER(Army)),
        ("selected", ct.POINTER(Army)),
        ("items", ct.POINTER(Item)),
        ("route", ct.POINTER(Preview)),
        ("count", I16),
    ]


class View(ct.Structure):
    _fields_ = [
        ("low", Point),
        ("high", Point),
        ("tiles", ct.POINTER(ct.c_uint16)),
        ("overlay", BUF),
        ("army_bytes", BUF),
        ("priorities", BUF),
        ("hidden", I16),
        ("previous_view", I16),
        ("hidden_count", I16),
        ("fog", U8 * 81),
    ]


def callback(n):
    return ct.CFUNCTYPE(None, ct.c_void_p, *([ct.c_int] * n))


class Painter(ct.Structure):
    _fields_ = [
        ("context", ct.c_void_p),
        ("prepare", callback(1)),
        ("copy", callback(5)),
        ("overlay", callback(10)),
        ("army", callback(5)),
        ("fog", callback(4)),
        ("scroll", callback(6)),
    ]


class Board(Machine):
    def __init__(self, root, version, draw_armies=False):
        super().__init__(root, version)
        path, _ = VERSIONS[version]
        binary = (root / "references/local-builds" / path / "WARLORD2.EXE").read_bytes()
        index = {
            r["address"]: r
            for r in rows(root / "decompilation" / ("classic-" + version) / "functions.tsv")
        }
        for row in rows(HERE / "name-map.tsv"):
            if row["edition"] == version and "map_display_dos.py" in row["verification"]:
                source = index[row["address"]]
                pos = int(source["original_file_offset"], 16)
                size = int(source["body_bytes"])
                assert hashlib.sha256(binary[pos : pos + size]).hexdigest() in row["evidence"]
        ds = self.ds * 16
        terrain = self.at("constructTerrainData")
        fog = self.at("updateFogTiles")
        remember = self.at("rememberMapDisplay")
        self.game = self.word(terrain + 9) * 16
        self.tiles = self.word(terrain + 0x4D) * 16
        self.roads = self.word(terrain + 0x152) * 16
        self.count = ds + self.word(fog + 0x20)
        self.visibility = ds + self.word(fog + 0x79)
        self.current = ds + self.word(remember + 9)
        self.previous = ds + self.word(remember + 5)
        assert self.previous - self.current == DISPLAY_BYTES
        self.events = []
        draw = self.at("drawMapDisplay")
        self.refresh = ds + self.word(draw + 0x18)
        route = self.at("constructMovePathData")
        assert self.cpu.mem_read(route + 8, 3) == b"\x66\x83\x3e"
        self.selected_ptr = ds + self.word(route + 0xB)
        self.route_count = ds + self.word(route + 0x15)
        self.route_coords = ds + self.word(route + 0x61)
        self.route_end = ds + self.word(route + 0xE3)
        # Picture descriptors and drawing callbacks from the original painter.
        # Offsets name the colour/mask role. Each descriptor occupies 59 bytes.
        addresses, side0, mask0, target, overlay, fog_cb = {
            "1.02": (
                (0x161B, 0x5133, 0x516E, 0x52D0, 0x5295, 0x57A7, 0x576C, 0x525A, 0x521F, 0x551E),
                0x4F20,
                0x4EE5,
                0x6795,
                0x489,
                0xAA5,
            ),
            "1.02a": (
                (0x162F, 0x5165, 0x51A0, 0x5302, 0x52C7, 0x57D9, 0x579E, 0x528C, 0x5251, 0x5550),
                0x4F52,
                0x4F17,
                0x67C7,
                0x4B9,
                0xAE5,
            ),
            "1.11": (
                (0x182D, 0x5892, 0x58CD, 0x59F4, 0x59B9, 0x5ECB, 0x5E90, 0x597E, 0x5644, 0x5C42),
                0x567F,
                0x5431,
                0x6FD1,
                0x4B9,
                0xB04,
            ),
        }[version]
        self.pic = {addr: i for i, addr in enumerate(addresses)}
        for i in range(9):
            self.pic[side0 + 59 * i] = 16 + i
        for i in range(9 if version == "1.11" else 1):
            self.pic[mask0 + 59 * i] = 32 + i
        self.target = target
        self.hook(self.far(draw + 0x25), lambda: self.events.append(("prepare", *self.args(1))))
        self.hook(self.at("copyMapTile"), self.copy)
        op, field = struct.unpack("<HH", self.cpu.mem_read(draw + overlay, 4))
        assert op == 0x1EFF
        self.cpu.mem_write(ds + field, struct.pack("<HH", 0x4000, HEAP))
        self.hook(HEAP * 16 + 0x4000, self.overlay)
        self.hook(self.far(draw + fog_cb), self.fog_draw)
        segment, _ = self.entries["drawMapDisplay"]
        army = segment * 16 + 0x335
        if draw_armies:
            self.entries["paintArmyStack"] = (segment, 0x335)
            later = version == "1.11"
            self.hook(self.far(army + 0x5C), lambda: None)
            self.hook(self.far(army + (0xA7 if later else 0xA1)), lambda: None)
            self.hook(self.far(army + (0xC1 if later else 0xBB)), self.vertical_line)
            self.side_symbols = ds + self.word(army + (0x1C8 if later else 0x1B6))
        else:
            self.hook(army, self.army)
        scroll = self.at("scrollMapDisplay")
        assert self.cpu.mem_read(scroll + 0x341, 2) == b"\xff\x1e"
        self.cpu.mem_write(ds + self.word(scroll + 0x343), struct.pack("<HH", 0x4100, HEAP))
        self.hook(HEAP * 16 + 0x4100, self.scroll)

    def scroll(self):
        src, ss, sx, sy, w, h, dst, ds, x, y = self.args(10)
        assert (src, ss, dst, ds) == (self.target, self.ds, self.target, self.ds)
        self.events.append(("scroll", sx, sy, w, h, x, y))

    def copy(self):
        pic, seg, sx, sy, dst, dseg, x, y = self.args(8)
        assert (seg, dst, dseg) == (self.ds, self.target, self.ds)
        self.events.append(("copy", self.pic[pic], sx, sy, x, y))

    def overlay(self):
        pic, seg, sx, sy, w, h, dst, dseg, x, y, mask, mseg, mx, my = self.args(14)
        assert (seg, dst, dseg, mseg) == (self.ds, self.target, self.ds, self.ds)
        self.events.append(("overlay", self.pic[pic], sx, sy, w, h, x, y, self.pic[mask], mx, my))

    def vertical_line(self):
        dest, seg, x, y, height, color = self.args(6)
        assert (dest, seg) == (self.target, self.ds)
        self.events.append(("line", x, y, height, color))

    def army(self):
        dst, seg, side, unit, count, x, y = self.args(7)
        assert (dst, seg) == (self.target, self.ds)
        self.events.append(("army", side, unit, count, x, y))

    def fog_draw(self):
        pic, seg, sx, sy, dst, dseg, x, y, mask, mseg, mx, my = self.args(12)
        assert (self.pic[pic], sx, sy, dst, self.pic[mask], seg, dseg, mseg) == (
            0,
            0,
            0,
            self.target,
            9,
            self.ds,
            self.ds,
            self.ds,
        )
        self.events.append(("fog", x, y, mx, my))

    def set_view(self, view):
        self.cpu.mem_write(self.game + 0x124, struct.pack("<H", view.hidden))
        self.cpu.mem_write(
            self.game + 0x175, struct.pack("<4h", view.low.y, view.low.x, view.high.y, view.high.x)
        )
        self.cpu.mem_write(self.visibility, struct.pack("<H", view.previous_view))
        self.cpu.mem_write(self.count, struct.pack("<h", view.hidden_count) + bytes(view.fog))

    def check_fog(self, view):
        assert self.cpu.mem_read(self.count, 83) == struct.pack("<h", view.hidden_count) + bytes(
            view.fog
        )


def make_painter(result):
    funcs = [
        kind(lambda _, *args, name=name: result.append((name, *args)))
        for name, kind in Painter._fields_[1:]
    ]
    return Painter(None, *funcs)


def check_draw(d, lib, initial, hidden, refresh):
    result = []
    painter = make_painter(result)
    display = Display.from_buffer_copy(initial)
    d.cpu.mem_write(d.current, bytes(initial))
    d.cpu.mem_write(d.game + 0x124, struct.pack("<H", hidden))
    d.cpu.mem_write(d.refresh, struct.pack("<H", refresh))
    d.events.clear()
    d.run("drawMapDisplay")
    flag = I16(refresh)
    lib.w2c_drawMapDisplay(d.edition, display, hidden, ct.byref(flag), ct.byref(painter))
    assert d.word(d.refresh) == flag.value == 0
    assert bytes(display) == bytes(initial) == d.cpu.mem_read(d.current, DISPLAY_BYTES)
    if d.events != result:
        first = next(
            (i for i, (a, b) in enumerate(zip(d.events, result)) if a != b),
            min(len(result), len(d.events)),
        )
        raise AssertionError(
            (first, d.events[first : first + 2], result[first : first + 2], len(d.events), len(result))
        )
    return len(result)


def check_scroll(d, lib):
    rng = random.Random(1999)
    result = []
    painter = make_painter(result)
    checks = 0
    for x, y in itertools.product((-32768, -2, -1, 0, 1, 2, 32767), repeat=2):
        to = Point(x, y)
        assert d.run("mapScrollDirection", 0, 0, x & 65535, y & 65535) == lib.w2c_mapScrollDirection(
            Point(0, 0), to
        )
        for valid in (False, True):
            data = bytearray(rng.randbytes(DISPLAY_BYTES))
            data[670] = (data[670] & 0xFE) | valid
            old = Display.from_buffer_copy(data)
            struct.pack_into("<hh", old, 0, x, y)
            new = Display.from_buffer_copy(data)
            struct.pack_into("<hh", new, 0, 0, 0)
            for i in range(0, 81, 3):
                new[22 + 8 * i + i % 8] ^= 128
            d.cpu.mem_write(d.current, bytes(new))
            d.cpu.mem_write(d.previous, bytes(old))
            d.events.clear()
            result.clear()
            d.run("skipUnchangedMapSquares")
            lib.w2c_skipUnchangedMapSquares(new, old, ct.byref(painter))
            assert d.events == result, (x, y, d.events, result)
            assert bytes(old) == d.cpu.mem_read(d.previous, DISPLAY_BYTES), (x, y, "old")
            assert bytes(new) == d.cpu.mem_read(d.current, DISPLAY_BYTES), (x, y, "new")
            checks += 1
    return checks


def check_maps(d, lib, install):
    rng = random.Random(1989)
    total = calls = 0
    for name in ("DRAGON", "ERYTHEA", "HADESHA", "ISLADIA", "SORCERY", "TUTORIA"):
        (path,) = install.rglob(name + ".MAP")
        tiles = path.read_bytes()
        roads = path.with_suffix(".RD").read_bytes()
        units = rng.randbytes(250)
        ranks = b"".join(bytes(rng.sample(range(29), 29)) for _ in range(9))
        data = (ct.c_uint16 * CELL_COUNT).from_buffer_copy(tiles)
        overlay = (U8 * CELL_COUNT).from_buffer_copy(roads)
        army = (U8 * len(units)).from_buffer_copy(units)
        priorities = (U8 * len(ranks)).from_buffer_copy(ranks)
        d.cpu.mem_write(d.tiles, tiles + units)
        d.cpu.mem_write(d.roads, roads)
        d.cpu.mem_write(d.game + 0x60B, ranks)
        for x, y in ((0, 0), (103, 0), (0, 147), (103, 147), (104, 148), (51, 73)):
            for hidden, previous in ((0, 0), (1, 0), (1, 1)):
                view = View(
                    Point(x, y),
                    Point(min(111, x + 8), min(155, y + 8)),
                    data,
                    overlay,
                    army,
                    priorities,
                    hidden,
                    previous,
                    172,
                )
                view.fog[:] = rng.randbytes(81)
                d.set_view(view)
                d.run("clearFogTiles")
                lib.w2c_clearFogTiles(ct.byref(view))
                d.check_fog(view)
                for cx, cy in ((x, y), (-1, y), (x, -1), (-1, -1)):
                    d.run("updateFogTiles", cx & 65535, cy & 65535)
                    lib.w2c_updateFogTiles(ct.byref(view), cx, cy)
                    d.check_fog(view)
                initial = rng.randbytes(DISPLAY_BYTES)
                out = Display.from_buffer_copy(initial)
                d.cpu.mem_write(d.current, initial)
                for original, fn in (
                    ("initializeMapSquares", lib.w2c_initializeMapSquares),
                    ("constructTerrainData", lib.w2c_constructTerrainData),
                ):
                    d.run(original, d.current - d.ds * 16, d.ds)
                    fn(ct.byref(view), out)
                    assert bytes(out) == d.cpu.mem_read(d.current, DISPLAY_BYTES), (name, x, y, original)
                d.check_fog(view)
                d.run("rememberMapDisplay")
                saved = Display()
                lib.w2c_rememberMapDisplay(saved, out)
                assert bytes(saved) == d.cpu.mem_read(d.previous, DISPLAY_BYTES)
                d.run("invalidateMapDisplay")
                lib.w2c_invalidateMapDisplay(saved)
                assert bytes(saved) == d.cpu.mem_read(d.previous, DISPLAY_BYTES)
                calls += check_draw(d, lib, bytes(out), hidden, 1)
                total += 1
    return total, calls


def check_save(d, lib, path, check_frame=None):
    save = path.read_bytes()
    game = bytearray(save[84 : 84 + 12001])
    pos = 84 + len(game)
    tiles = save[pos : pos + CELL_COUNT * 2]
    pos += len(tiles)
    roster = save[pos : pos + 22000]
    roads = save[pos + 22000 : pos + 22000 + CELL_COUNT]
    count = struct.unpack_from("<H", game, 0x181)[0]
    army = (Army * count)()
    for i, a in enumerate(army):
        x, y, a.type, a.owner = struct.unpack_from("<hhBB", roster, 22 * i)
        a.position = Point(x, y)
        a.flags = struct.unpack_from("<H", roster, 22 * i + 12)[0]
    items = (Item * 22)()
    for i, item in enumerate(items):
        offset = 0xCFF + 29 * i
        item.location = game[offset]
        item.x, item.y = struct.unpack_from("<hh", game, offset + 3)
    d.cpu.mem_write(d.game, bytes(game))
    d.cpu.mem_write(d.tiles, tiles + roster)
    d.cpu.mem_write(d.roads, roads)
    view = View()
    tile_data = (ct.c_uint16 * CELL_COUNT).from_buffer_copy(tiles)
    overlay = (U8 * CELL_COUNT).from_buffer_copy(roads)
    priorities = (U8 * 261).from_buffer_copy(game[0x60B : 0x60B + 261])
    army_bank = (U8 * len(roster)).from_buffer_copy(roster)
    view.tiles, view.overlay, view.army_bytes, view.priorities = (
        tile_data,
        overlay,
        army_bank,
        priorities,
    )
    preview = Preview()
    actors = Actors(army, None, items, ct.pointer(preview), count)
    coords = {}
    for i, a in enumerate(army):
        if a.position.x >= 0 and a.owner != 255:
            coords.setdefault((a.position.x, a.position.y), i)
    rng = random.Random(1997)
    calls = 0
    for k, ((x, y), idx) in enumerate(coords.items()):
        center = Point(x, y)
        lx, ly = max(0, min(104, x - 4)), max(0, min(148, y - 4))
        view.low, view.high = Point(lx, ly), Point(min(111, lx + 8), min(155, ly + 8))
        view.hidden, view.previous_view = k % 2, k % 3 == 1
        d.set_view(view)
        d.cpu.mem_write(d.game + 0x17D, struct.pack("<2h", x, y))
        selected = k % 7 != 0
        actors.selected = ct.pointer(army[idx]) if selected else None
        d.cpu.mem_write(
            d.selected_ptr,
            struct.pack("<HH", 2 * CELL_COUNT + 22 * idx, d.tiles // 16) if selected else bytes(4),
        )
        for step in range(8):
            preview.points[step] = Point(max(0, x + step - 4), y)
        preview.count, preview.cursor, preview.affordable = 8, k % 4, 3
        preview.endpoint = preview.points[7]
        d.cpu.mem_write(
            d.route_count, struct.pack("<hhh", preview.count, preview.cursor, preview.affordable)
        )
        d.cpu.mem_write(d.route_coords, bytes(preview.points))
        d.cpu.mem_write(d.route_end, bytes(preview.endpoint))
        initial = rng.randbytes(DISPLAY_BYTES)
        d.cpu.mem_write(d.current, initial)
        out = Display.from_buffer_copy(initial)
        d.run("buildMapDisplay")
        lib.w2c_buildMapDisplay(ct.byref(view), ct.byref(actors), out, center)
        expected = bytes(d.cpu.mem_read(d.current, DISPLAY_BYTES))
        if expected != bytes(out):
            d.cpu.mem_write(d.current, initial)
            stages = Display.from_buffer_copy(initial)
            for step in (
                "initializeMapSquares",
                "constructTerrainData",
                "constructArmyData",
                "constructItemData",
                "constructMovePathData",
            ):
                d.run(step, d.current - d.ds * 16, d.ds)
                fn = getattr(lib, "w2c_" + step)
                if step in ("initializeMapSquares", "constructTerrainData"):
                    fn(ct.byref(view), stages)
                else:
                    fn(ct.byref(view), ct.byref(actors), stages)
                original = bytes(d.cpu.mem_read(d.current, DISPLAY_BYTES))
                assert bytes(stages) == original, (
                    step,
                    k,
                    x,
                    y,
                    [(i, a, b) for i, (a, b) in enumerate(zip(original, stages)) if a != b][:12],
                )
            raise AssertionError(("buildMapDisplay", k, x, y))
        d.check_fog(view)
        if check_frame:
            check_frame(d, out, view.hidden)
            continue
        calls += check_draw(d, lib, expected, view.hidden, 0)
        # Redraw the same view, and a one-square scroll from each compass
        # direction, through the original top-level call rather than its parts.
        prev = Display.from_buffer_copy(out)
        struct.pack_into("<hh", prev, 0, x + k % 3 - 1, y + (k // 3) % 3 - 1)
        prev[670] |= 1
        out = Display.from_buffer_copy(initial)
        d.cpu.mem_write(d.previous, bytes(prev))
        d.cpu.mem_write(d.current, initial)
        d.cpu.mem_write(d.refresh, bytes(2))
        d.events.clear()
        result = []
        flag = I16(0)
        painter = make_painter(result)
        d.run("redrawMapDisplay")
        lib.w2c_redrawMapDisplay(
            d.edition,
            ct.byref(view),
            ct.byref(actors),
            center,
            out,
            prev,
            ct.byref(flag),
            ct.byref(painter),
        )
        assert d.events == result and bytes(out) == d.cpu.mem_read(d.current, DISPLAY_BYTES), (
            k,
            "redraw",
        )
        assert bytes(prev) == d.cpu.mem_read(d.previous, DISPLAY_BYTES), (k, "remember")
        calls += len(result)
    return len(coords), calls


def asset_free_sequence(d):
    """Generate the full original trace checked by the DOS and native CTest."""
    tiles = bytearray(CELL_COUNT * 2)
    roads = bytearray(CELL_COUNT)
    for y in range(14):
        for x in range(14):
            pos = y * 112 + x
            struct.pack_into(
                "<H", tiles, 2 * pos, (pos % 153) | ((x % 8) << 8) | (0x8000 if x == 6 else 0)
            )
            roads[pos] = ((x + y) % 18) | (32 if (x + 2 * y) % 5 else 0)
    roads[4 * 112 + 4] |= 64
    ranks = bytes(range(29)) * 9
    d.cpu.mem_write(d.tiles, bytes(tiles))
    d.cpu.mem_write(d.roads, bytes(roads))
    roster = bytearray(66)
    for i, (x, y, t, s) in enumerate(((4, 4, 2, 1), (4, 4, 7, 1), (6, 5, 8, 15))):
        struct.pack_into("<hhBB", roster, 22 * i, x, y, t, s)
    d.cpu.mem_write(d.tiles + CELL_COUNT * 2, bytes(roster))
    d.cpu.mem_write(d.game + 0x181, struct.pack("<H", 3))
    d.cpu.mem_write(d.game + 0x60B, ranks)
    d.cpu.mem_write(d.selected_ptr, struct.pack("<HH", CELL_COUNT * 2, d.tiles // 16))
    d.cpu.mem_write(d.route_count, struct.pack("<hhh", 3, 0, 1))
    d.cpu.mem_write(d.route_coords, struct.pack("<6h", 4, 4, 5, 4, 6, 4))
    d.cpu.mem_write(d.route_end, struct.pack("<hh", 6, 4))
    items = bytearray(29 * 22)
    for i, x, y in ((3, 4, 4), (13, 5, 6)):
        struct.pack_into("<Bhhh", items, 29 * i + 22, 1, 0, x, y)
    d.cpu.mem_write(d.game + 0xCFF - 22, bytes(items))
    d.cpu.mem_write(d.current, bytes(DISPLAY_BYTES))
    d.cpu.mem_write(d.previous, bytes(DISPLAY_BYTES))
    d.cpu.mem_write(d.refresh, struct.pack("<H", 1))
    d.cpu.mem_write(d.visibility, bytes(2))
    d.cpu.mem_write(d.game + 0x124, struct.pack("<H", 1))
    output = bytearray()
    tags = {"prepare": 1, "copy": 2, "overlay": 3, "army": 4, "fog": 5, "scroll": 6}
    for x, y in ((4, 4), (4, 4), (5, 4), (6, 5), (4, 6)):
        d.cpu.mem_write(d.game + 0x175, struct.pack("<6h", y - 4, x - 4, y + 4, x + 4, x, y))
        d.events.clear()
        d.run("redrawMapDisplay")
        for name, *args in d.events:
            output.extend(struct.pack("<" + "H" * (len(args) + 1), tags[name], *args))
        output.extend(d.cpu.mem_read(d.current, DISPLAY_BYTES))
        output.extend(d.cpu.mem_read(d.previous, DISPLAY_BYTES))
    result = 2166136261
    for v in output:
        result = ((result ^ v) * 16777619) & 0xFFFFFFFF
    return result


def check_layers(d, lib):
    rng = random.Random(1939)
    calls = 0
    for pattern in (0, 1, 2, 4, 8, 16, 32, 64, 128, 255, 255, 255):
        screen = bytearray(rng.randbytes(DISPLAY_BYTES))
        for cell in range(81):
            pos = 22 + cell * 8
            screen[pos + 3] = (screen[pos + 3] & 0xE1) | ((cell % 9) << 1)
            screen[pos + 2] = (screen[pos + 2] & 15) | ((cell % 9) << 4)
        screen[670] = pattern
        struct.pack_into("<hhh", screen, 672, 3, 6, 25)
        for hidden in (0, 1):
            for refresh in (0, 1):
                calls += check_draw(d, lib, screen, hidden, refresh)
    return calls


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    for name in ("library", "research", "install"):
        p.add_argument(name, type=Path)
    p.add_argument("--edition", choices=VERSIONS)
    p.add_argument("--save", type=Path, help="Classic tournament save for complete board comparisons")
    args = p.parse_args()
    lib = ct.CDLL(str(args.library.resolve()))
    for v in [args.edition] if args.edition else VERSIONS:
        d = Board(args.research, v)
        scroll_cases = check_scroll(d, lib)
        count, calls = check_maps(d, lib, args.install)
        calls += check_layers(d, lib)
        print(
            v,
            count,
            "scenario viewports; 48 layered displays;",
            scroll_cases,
            "cache cases;",
            calls,
            "original drawing and resource calls matched",
        )
        if args.save:
            boards, draws = check_save(d, lib, args.save)
            print(v, boards, "complete saved-game boards;", draws, "drawing and resource calls matched")
        checksum = asset_free_sequence(d)
        assert checksum == (0x35EA1606 if v == "1.11" else 0x0BFB145A)
        print(v, "asset-free redraw sequence", f"{checksum:08x}")
