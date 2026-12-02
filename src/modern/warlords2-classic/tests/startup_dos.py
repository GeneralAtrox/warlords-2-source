"""Execute Classic city and garrison setup on independently installed original scenarios."""

import argparse
import csv
import ctypes as ct
import hashlib
import struct
from pathlib import Path

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_SP
from compare_dos import STACK, Point, VERSIONS, WORD, Cache, Move, ptr
from gameplay_dos import U8, CELLS, TERRAIN, WEIGHTS
from production_dos import Round
from turn_dos import TurnDOS, PT, Service, Item
from army_movement_dos import Site
from search_dos import City
from overlay_dos import load_overlay

Die = ct.CFUNCTYPE(WORD, ct.c_void_p, WORD, WORD)


class Startup(ct.Structure):
    _fields_ = [
        ("turn", PT),
        ("cities", ct.POINTER(City)),
        ("defence", ct.POINTER(U8)),
        ("types", ct.POINTER(U8)),
        ("distribute", WORD),
        ("die", Die),
        ("context", ct.c_void_p),
    ]


class StartDOS(TurnDOS):
    def __init__(self, b, v, f):
        super().__init__(b, v, f)
        edges = list(csv.DictReader((f / "calls.tsv").open(), delimiter="\t"))
        self.dice = []
        for name in (
            "setupCapitals",
            "setupGarrisons",
            "setupCityProduction",
            "setCityTiles",
            "cityComputeDefence",
            "cityProductionCount",
            "diplomacyInit",
            "armytypeLookup",
            "buildArmyMoveFlags",
            "sortCityProduction",
        ):
            end = self.entries[name][1] + 1108 if name == "setupCityProduction" else None
            load_overlay(self, b, f, name, end_ip=end)
            if name in ("setupCapitals", "setupGarrisons", "setupCityProduction"):
                seg, ip = self.entries[name]
                calls = [e for e in edges if e["caller"] == f"{seg + 0x1000:04x}:{ip:04x}"]
                for row in calls:
                    if row["callee"].endswith(":02bf"):
                        pc = seg * 16 + int(row["call_site"][5:], 16)
                        self.cpu.mem_write(self.far_target(pc), bytes((0xCB,)))
                        self.cpu.hook_add(UC_HOOK_CODE, self.roll, begin=pc, end=pc)
        # The original lookup still scans the file-backed table and runs the DOS far copy.
        start = self.location("armytypeLookup")
        for at in (3, 0x42):
            assert self.cpu.mem_read(start + at, 2) == bytes((0x0E, 0xE8))
            self.cpu.mem_write(start + at, bytes((0x90,)) * 4)
        self.types = 0xD4000
        self.cpu.mem_write(self.ds * 16 + self.word(start + 0x12), struct.pack("<HH", 0, 0xD400))
        self.traits = self.ds * 16 + self.word(self.location("buildArmyMoveFlags") + 0x23)

    def roll(self, cpu, pc, size, data):
        off = 16 * STACK + cpu.reg_read(UC_X86_REG_SP)
        count, faces, add = struct.unpack("<3h", cpu.mem_read(off, 6))
        assert count == 1
        n = roll_value(len(self.dice), faces, add)
        self.dice.append((faces, add, n))
        cpu.reg_write(UC_X86_REG_AX, n & 65535)


def roll_value(index, faces, add):
    return ((index * 17 + (index // 9) * 11 + 3) % faces) + 1 + add


def compare(dos, lib, path, army_file, spread, neutral):
    dos.cpu.mem_write(dos.map_data, path.read_bytes())
    r = Round(dos, path, "shipped")
    units = (U8 * (29 * 62)).from_buffer_copy(army_file.read_bytes())
    s = Startup(ct.pointer(r.turn), r.cities, (U8 * r.n)(), units, spread)
    r.rules.edition = {"1.02": 0, "1.02a": 2, "1.11": 1}[dos.version]
    r.world.army_count = 10
    r.turn.round = 1
    r.turn.neutral_level = neutral
    r.write_word(0x181, 10)
    r.write_word(0x135, 1)
    r.write_word(0x11A, neutral)
    r.write_word(0x128, spread)
    for i in range(8):
        row = 20 * i
        r.turn.active[i] = r.word(0x137 + 2 * i)
        r.turn.home[i] = Point(r.word(row + 0x189), r.word(row + 0x18B))
        r.turn.capitol[i] = Point(r.word(row + 0x193), r.word(row + 0x195))
        dos.cpu.mem_write(dos.map_data + row + 0x189, bytes(r.turn.home[i]))
        dos.cpu.mem_write(dos.map_data + row + 0x193, bytes(r.turn.capitol[i]))
    dos.cpu.mem_write(dos.map_data + 0x137, bytes(r.turn.active))
    dos.cpu.mem_write(dos.types, bytes(units))
    dos.run("buildArmyMoveFlags")
    lib.w2c_buildArmyMoveFlags(units, r.traits)
    assert dos.cpu.mem_read(dos.traits, 29 * 6) == bytes(r.traits)
    dos.dice = []
    rolls = []

    def die(_, f, a):
        n = roll_value(len(rolls), f, a)
        rolls.append((f, a, n))
        return n

    s.die = Die(die)
    for i in range(r.n):
        s.defence[i] = r.source[0x157D + 65 * i + 20]
    for routine in ("setupCapitals", "setupGarrisons"):
        identity = (dos.version, path.stem, spread, neutral, routine)
        dos.run(routine, instruction_limit=14000000)
        getattr(lib, "w2c_" + routine)(ct.byref(s))
        assert dos.dice == rolls, (
            identity,
            "rolls",
            len(dos.dice),
            len(rolls),
            next(((i, x, y) for i, (x, y) in enumerate(zip(dos.dice, rolls)) if x != y), None),
        )
        for i, q in enumerate(r.queues):
            offset = 0x157D + 65 * i
            r.source[offset + 20] = s.defence[i]
            r.source[offset + 21] = r.cities[i].owner
            for j, field in enumerate(("units", "time", "strength", "movement", "cost")):
                r.source[offset + 22 + 4 * j : offset + 26 + 4 * j] = bytes(getattr(q, field))
        for i in range(8):
            assert bytes(r.turn.capitol[i]) == dos.cpu.mem_read(dos.map_data + 0x193 + 20 * i, 4), identity
        r.check(identity)
    compare_opening(dos, lib, r, path, spread)
    return sum(a.owner != 255 for a in r.armies)


def connect_turn(dos, lib, r, path, diplomacy=None):
    side = r.word(0x110)
    r.rules.current_side = side
    r.write_word(0x110, side)
    r.rules.hidden_map = r.word(0x124)
    r.turn.levels[:] = struct.unpack_from("<8h", r.source, 0xD0)
    r.turn.enhanced[:] = struct.unpack_from("<8h", r.source, 0xF0)
    r.turn.order[:] = struct.unpack_from("<8h", r.source, 0x163)
    r.turn.hide_sites = r.word(0x11E)
    r.turn.tutorial = r.word(0x12E)
    r.turn.tutorial_flags = r.source[0x134]
    for i in range(8):
        r.turn.gold[i] = r.word(0x185 + 20 * i) if r.turn.active[i] else 0
        r.write_word(0x185 + 20 * i, r.turn.gold[i])
    r.overlay = (U8 * CELLS).from_buffer_copy(path.with_suffix(".RD").read_bytes())
    r.rules.visibility = r.overlay
    r.sys.map.cost = (WORD * 12)(1, 1, 1, 2, 4, 6, 0, 2, 5, 2, 1, 2)
    dos.cpu.mem_write(dos.visible, bytes(r.overlay))
    dos.cpu.mem_write(dos.cost_base, struct.pack("<12h", *r.sys.map.cost[:12]))
    r.relations = (U8 * 64).from_buffer_copy(r.source[0x153B:0x157B])
    r.world.relations = r.turn.diplomacy = r.relations
    r.items = (Item * 22)()
    r.turn.economy.items = r.items
    for i, a in enumerate(r.items):
        row = 0xCE9 + 29 * i
        a.name = bytes(r.source[row : row + 20])
        a.power, a.amount, a.location = struct.unpack_from("<bbb", r.source, row + 20)
        a.carrier, a.x, a.y = struct.unpack_from("<hhh", r.source, row + 23)
    r.sites = (Site * r.word(0x80F))()
    r.world.sites = r.sites
    r.world.site_count = len(r.sites)
    dos.site_positions = []
    for i, a in enumerate(r.sites):
        row = 0x811 + 31 * i
        x, y = struct.unpack_from("<hh", r.source, row)
        a.position = Point(x, y)
        a.type = r.source[row + 24]
        a.rich, a.revealed_to = struct.unpack_from("<HH", r.source, row + 27)
        dos.site_positions.append((x, y))
    if diplomacy is not None:
        r.write_word(0x11C, diplomacy)
        dos.run("diplomacyInit")
        lib.w2c_diplomacyInit(ct.byref(r.turn), diplomacy)
        assert bytes(r.relations) == dos.cpu.mem_read(dos.map_data + 0x153B, 64)
    r.cache = Cache()
    r.terrain = (U8 * CELLS)()
    r.weights = (WORD * CELLS)()
    dos.memory(r.cache, Move(), 1, None, r.terrain, r.weights)
    r.sys.terrain, r.sys.weights, r.sys.cache, r.sys.ready = r.terrain, r.weights, ct.pointer(r.cache), 1
    dos.configure_human_command(False)
    dos.turn_events = []
    dos.balances = []
    dos.change_income_at = -1
    dos.frames, dos.calls, dos.headings, dos.port_calls, dos.scans, dos.prepares, dos.computer_turn = (
        [],
        [],
        [],
        0,
        0,
        0,
        0,
    )
    dos.reply = lambda _: 0
    dos.cpu.mem_write(dos.after_ai, bytes(2))
    dos.cpu.mem_write(dos.report, bytes(801))
    dos.cpu.mem_write(dos.income, bytes(32))
    dos.cpu.mem_write(dos.owned, bytes(16))
    dos.cpu.mem_write(dos.displayed, struct.pack("<h", -1))
    r.turn.displayed = -1


def compare_opening(dos, lib, r, path, diplomacy, connected=False):
    if not connected:
        connect_turn(dos, lib, r, path, diplomacy)
    side = r.rules.current_side
    city = next(
        i
        for i, c in enumerate(r.cities)
        if (c.position.x, c.position.y) == (r.turn.home[side].x, r.turn.home[side].y)
    )
    chosen = r.queues[city].units[0]
    assert chosen >= 0
    # Inject the same home-screen selection in both runtimes. DOS executes its real order handler.
    pc = next(site for site, event in dos.turn_hooks.items() if event == 32)
    if dos.cpu.mem_read(pc, 1) == bytes((0x9A,)):
        target = dos.far_target(pc)
    else:
        target = pc + 3 + struct.unpack("<h", dos.cpu.mem_read(pc + 1, 2))[0]
    seg, ip = dos.entries["setCityProduction"]
    cmd = (
        bytes.fromhex("6aff6a00")
        + bytes((0x6A, chosen, 0x6A, city))
        + struct.pack("<BHH", 0x9A, ip, seg)
        + bytes.fromhex("83c408cb")
    )
    dos.cpu.mem_write(0xD5000, cmd)
    dos.cpu.mem_write(target, struct.pack("<BHH", 0xEA, 0, 0xD500))
    dos.cpu.ctl_remove_cache(target, target + 5)
    dos.cpu.ctl_remove_cache(0xD5000, 0xD5020)
    calls = []

    def service(_, event, arg):
        calls.append((event, arg))
        if event == 32:
            assert lib.w2c_setCityProduction(ct.byref(r.turn), city, chosen, 0, -1) == 1
        return 0

    r.turn.service = Service(service)
    dos.run("turnLoop", instruction_limit=16000000)
    lib.w2c_turnLoop(ct.byref(r.turn))
    identity = (dos.version, path.stem, diplomacy, "first turn")
    assert calls == dos.turn_events and (32, 2) in calls, (identity, calls, dos.turn_events)
    assert r.turn.displayed == side == dos.word(dos.displayed)
    assert r.queues[city].current == chosen and r.queues[city].remaining > 0
    assert bytes(r.terrain) == dos.cpu.mem_read(ptr(TERRAIN), CELLS), identity
    assert bytes(r.relations) == dos.cpu.mem_read(dos.map_data + 0x153B, 64), identity
    r.check(identity)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for n in ("library", "research", "install"):
        parser.add_argument(n, type=Path)
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    lib = ct.CDLL(str(args.library.resolve()))
    lib.w2c_buildArmyMoveFlags.argtypes = [ct.POINTER(U8), ct.POINTER(U8)]
    for n in ("setupCapitals", "setupGarrisons"):
        getattr(lib, "w2c_" + n).argtypes = [ct.POINTER(Startup)]
        getattr(lib, "w2c_" + n).restype = None
    for v, (folder, digest) in VERSIONS.items():
        b = (args.research / "references/local-builds" / folder / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(b).hexdigest() == digest
        dos = StartDOS(b, v, args.research / "decompilation" / ("classic-" + v))
        total = 0
        count = 0
        for name in ("DRAGON", "ERYTHEA", "HADESHA", "ISLADIA", "RANDOM", "SORCERY", "TUTORIA"):
            path = args.install / name / (name + ".SCN")
            for spread, neutral, file in ((0, 0, "ARMYTYPE"), (0, 2, "ARMYTYP2"), (1, 2, "ARMYTYPE")):
                total += compare(dos, lib, path, args.install / "TERRAIN0" / (file + ".DAT"), spread, neutral)
                count += 1
        print(
            f"Classic {v}: {count} scenario startups and opening human orders, {total} original garrisons matched."
        )
