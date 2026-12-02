"""Compare whole Classic routes using the original grid, scan and trace instructions."""
import argparse
import ctypes as ct
import hashlib
from pathlib import Path
import struct

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_CX, UC_X86_REG_DI, UC_X86_REG_AX
from compare_dos import VERSIONS, START, MOVE, CACHE, PATH, STACK, ptr, guarded, setup, Point
from gameplay_dos import (GameplayDOS, configure_game, CELLS, U8, U16, WORD, TileMap, System,
                          Distance, Scan, Action, Prepare, Allocate, PS, PM, TERRAIN, WEIGHTS)

class City(ct.Structure):
    _fields_ = [("position", Point), ("owner", U8)]


class Rules(ct.Structure):
    _fields_ = [("edition", ct.c_int), ("random_map", WORD), ("hidden_map", WORD),
                ("computer_turn", WORD), ("radius", WORD), ("sea_penalty", WORD),
                ("last_neighbor_cost", WORD), ("visibility", ct.POINTER(U8)), ("cities", ct.POINTER(City)),
                ("city_count", WORD), ("current_side", WORD), ("marked", WORD), ("marked_city", WORD),
                ("terrain_side", WORD), ("random_move_cost", ct.POINTER(WORD))]


class SearchDOS(GameplayDOS):
    original_jobs = {"prepare", "scan", "trace", "reset"}

    def __init__(self, binary, version, directory):
        super().__init__(binary, version, directory)
        prepare = self.location("setLegal")
        scan = self.location("doScan")
        trace = self.location("generatePath")
        base = self.word(prepare + 0x14) * 16
        self.hidden = base + 0x124
        self.city_count = base + 0x157b
        self.side = base + 0x110
        self.city_flag = self.ds * 16 + (0x1d0 if version == "1.11" else 0x1de)
        self.visible = self.word(prepare + (0xe5 if version == "1.11" else 0x10a)) * 16
        self.random = self.ds * 16 + (0xe2 if version == "1.11" else 0xe0)
        self.penalty = self.ds * 16 + self.word(prepare + 0xf)
        self.radius = self.ds * 16 + self.word(scan + (0x5c if version == "1.11" else 0x57))
        # Replace the BIOS time read and current-player query, never a route function.
        self.computer = self.far_target(prepare + 0x20)
        for target in (self.computer, self.far_target(scan + 0x10)):
            self.cpu.mem_write(target, b"\xcb")
        self.cpu.hook_add(UC_HOOK_CODE, self.observe, begin=self.computer, end=self.computer)
        self.cpu.hook_add(UC_HOOK_CODE, self.observe, begin=trace, end=trace)
        self.cpu.hook_add(UC_HOOK_CODE, self.observe, begin=scan, end=scan)
        self.cpu.hook_add(UC_HOOK_CODE, self.observe, begin=prepare, end=prepare)
        self.port = self.location("inPortCity")
        self.cpu.hook_add(UC_HOOK_CODE, self.observe, begin=self.port, end=self.port)

    def location(self, name):
        seg, off = self.entries[name]
        return 16 * seg + off

    def far_target(self, at):
        assert self.cpu.mem_read(at, 1) == b"\x9a"
        off, seg = struct.unpack("<2H", self.cpu.mem_read(at + 1, 4))
        return 16 * seg + off

    def observe(self, cpu, address, size, user_data):
        if address == self.computer:
            cpu.reg_write(UC_X86_REG_AX, self.computer_turn)
        elif address == self.port:
            self.port_calls += 1
        elif address == self.location("generatePath"):
            self.headings.append((cpu.reg_read(UC_X86_REG_DI), cpu.reg_read(UC_X86_REG_CX)))
        elif address == self.location("doScan"):
            self.scans += 1
        else:
            self.prepares += 1


def scenario(lib, dos, version, start, target, status, mode, bonus=0, computer=False, distance=15):
    # The host supplies already-decoded tiles, movement terrain and city records.
    cache, move = setup()
    ct.memset(ct.byref(cache), 0, ct.sizeof(cache))
    move.origin, move.to = Point(*start), Point(*target)
    move.status, move.bonus = status, bonus
    move.path[:] = [0x91] * 200
    terrain = (U8 * CELLS)()
    tiles, classes, costs = (U16 * CELLS)(), (U8 * 256)(), (WORD * 128)()
    visibility = (U8 * CELLS)()
    weights = (WORD * CELLS)()
    classes[:8] = list(range(8))
    costs[:8] = (0, 2, 3, 3, 4, 5, 6, 7)
    costs[10], classes[10] = 3, 10
    for x in range(112):
        for y in range(156):
            tile, row = x * 156 + y, y * 112 + x
            attr = 16 | 1
            kind = 4
            if mode == "weighted":
                attr = 16 | (1 + (x * 5 + y) % 7)
                if x % 3 == 0:
                    attr |= 32
            elif mode in ("wall", "sealed") and x == min(start[0], target[0]) + 2:
                if mode == "sealed" or y != min(start[1], target[1]) + 9:
                    attr = 0
            elif mode == "water":
                kind = 2 if x % 4 == 2 else 3
                attr = (8 if x % 4 == 2 else 24) | 3
            elif mode == "random":
                attr = (8 if (x + y) % 3 == 0 else 16) | 2
                kind = 1 if x % 4 else 2
            terrain[tile], tiles[row] = attr, kind
            visibility[row] = 32 if (x + y) % 4 else 0
            weights[tile] = 201
    cities = (City * 3)()
    records = []
    if mode.startswith("city"):
        owner = 3 if "own" in mode else 15 if "neutral" in mode else 5
        records = [(13, 11, 15), (18, 12, owner), (31, 17, 3)]
        for i, (cx, cy, side) in enumerate(records):
            cities[i] = City(Point(cx, cy), side)
            for x in (cx, cx + 1):
                for y in (cy, cy + 1):
                    tiles[y * 112 + x] = (side << 8) | 10
                    terrain[x * 156 + y] = 128 | (3 if side == 3 else 0)
            if "port" in mode:
                tiles[(cy + 2) * 112 + cx + 1] = 3
                terrain[(cx + 1) * 156 + cy + 2] = 8 | 2
    dos.memory(cache, move, 1, lambda *_: distance, terrain, weights)
    dos.cpu.mem_write(dos.tile_base, bytes(tiles))
    dos.cpu.mem_write(dos.class_base, bytes(classes))
    dos.cpu.mem_write(dos.cost_base, bytes(costs))
    dos.cpu.mem_write(dos.visible, bytes(visibility))
    dos.cpu.mem_write(dos.city_count, struct.pack("<h", len(records)))
    dos.cpu.mem_write(dos.side, struct.pack("<h", 3))
    for i, (cx, cy, side) in enumerate(records):
        city = dos.city_count + 2 + 65 * i
        dos.cpu.mem_write(city, struct.pack("<hh", cx, cy))
        dos.cpu.mem_write(city + 21, bytes((side,)))
    dos.cpu.mem_write(dos.city_flag, b"\x00\x00")
    dos.cpu.mem_write(dos.ai_global, b"\x06\x00")
    dos.cpu.mem_write(dos.hidden, struct.pack("<h", mode == "fog"))
    dos.cpu.mem_write(dos.random, struct.pack("<h", mode == "random"))
    dos.cpu.mem_write(dos.radius, b"\x00\x00")
    dos.cpu.mem_write(16 * STACK + 0xfdfc, b"\x00\x00")
    dos.headings, dos.scans, dos.prepares, dos.computer_turn = [], 0, 0, int(computer)
    dos.port_calls = 0
    observed = dos.run("testMovement", START, MOVE, instruction_limit=15000000)
    heading = dos.headings[0] if dos.headings else (0, 0)
    rules = Rules(int(version == "1.11"), int(mode == "random"), int(mode == "fog"),
                  int(computer), 0, 0, 0, visibility, cities, len(records), 3, 0, 0)
    metric = Distance(lambda *_: distance)
    sys = System(ct.pointer(cache), weights, terrain, TileMap(tiles, classes, costs), 1, 6, 0,
                 metric, Allocate(), Prepare(), Scan(), Action(), Action(), Action(), ct.addressof(rules))
    result = lib.w2c_testMovement(ct.byref(sys), ct.byref(move))
    case = (version, start, target, status, mode, bonus, computer)
    assert dos.prepares == 1, case
    if mode in ("city", "city-port", "city-neutral-port") and target[0] in (18,19):
        assert dos.port_calls >= 4, case
    assert result == observed, (case, "result", result, observed)
    if dos.headings and version != "1.11":
        assert heading == (1, rules.last_neighbor_cost), (case, "trace seed", heading)
    actual = dos.cpu.mem_read(ptr(WEIGHTS), 2 * CELLS)
    if bytes(weights) != actual:
        raw = list(struct.unpack("<" + str(CELLS) + "h", actual))
        raise AssertionError((case, "weights", [(divmod(i, 156), a, b) for i, (a,b) in enumerate(zip(weights,raw)) if a!=b][:10], rules.radius, dos.word(dos.radius)))
    assert bytes(terrain) == dos.cpu.mem_read(ptr(TERRAIN), CELLS), case
    assert bytes(move)[:12] == dos.cpu.mem_read(ptr(MOVE),12), (case, "move", bytes(move)[:12],dos.cpu.mem_read(ptr(MOVE),12))
    assert bytes(move.path) == dos.cpu.mem_read(ptr(PATH), 200), (case, "path", list(move.path[:16]), list(dos.cpu.mem_read(ptr(PATH),16)),heading)
    assert guarded(bytes(cache)) == dos.cpu.mem_read(CACHE * 16, ct.sizeof(cache) + 2 * START), case
    assert (rules.radius, rules.sea_penalty) == (dos.word(dos.radius), dos.word(dos.penalty)), case
    return (dos.scans, len(dos.headings))


CASES = [
    ((5, 5), (12, 7), 1, "plain"), ((9, 10), (20, 1), 1, "weighted", 3),
    ((0, 0), (8, 6), 2, "plain"), ((111, 155), (101, 151), 1, "plain"),
    ((10, 10), (18, 12), 1, "wall"), ((10, 10), (18, 12), 1, "sealed"),
    ((10, 10), (19, 12), 0, "water"), ((10, 10), (19, 12), 1, "water", 8),
    ((10, 10), (19, 12), 1, "fog"), ((10, 10), (19, 12), 1, "fog", 0, True),
    ((21, 20), (12, 18), 2, "random"), ((10, 10), (10, 10), 1, "plain", 16),
    ((1, 2), (17, 2), 2, "weighted"), ((10, 10), (17, 3), 1, "plain", 0, False, 8),
    ((5, 5), (18, 12), 1, "city"), ((5, 5), (19, 13), 1, "city-port"),
    ((5, 5), (18, 13), 1, "city-own-port"), ((5, 5), (18, 12), 2, "city-port"),
    ((5, 5), (19, 13), 1, "city-neutral-port", 0, True),
    ((9, 7), (22, 14), 1, "city-port", 0, True),
]


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("library", type=Path)
    parser.add_argument("research", type=Path)
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    lib = ct.CDLL(str(args.library.resolve()))
    configure_game(lib)
    for version, (directory, expected) in VERSIONS.items():
        image = (args.research / "references/local-builds" / directory / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(image).hexdigest() == expected
        dos = SearchDOS(image, version, args.research / "decompilation" / ("classic-" + version))
        counts = [scenario(lib, dos, version, *case) for case in CASES]
        print(f"Classic {version}: {len(counts)} original route comparisons, {sum(a for a,b in counts)} wavefront calls and {sum(b for a,b in counts)} traces.")
