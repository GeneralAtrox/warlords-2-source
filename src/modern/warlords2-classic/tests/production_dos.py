"""Execute neutral production using independently supplied Classic DOS games and scenarios."""

import argparse
import ctypes as ct
import hashlib
import struct
from pathlib import Path
from unicorn.x86_const import UC_X86_REG_DX

from compare_dos import Point, WORD, VERSIONS
from gameplay_dos import CELLS, U8, U16, System
from army_orders_dos import Army, ArmyPtr, Selection
from army_movement_dos import World
from search_dos import City, Rules
from turn_dos import PT, Turn, TurnDOS, Service

I8 = ct.c_int8


class Production(ct.Structure):
    _fields_ = [(n, I8 * 4) for n in ("units", "time", "strength", "movement", "cost")] + [
        ("income", WORD),
        ("current", I8),
        ("remaining", I8),
        ("active", I8),
        ("vectoring", WORD),
        ("target", Point),
    ]


def army_bytes(army):
    return struct.pack(
        "<hhBBbbbbbbHBBBBhh",
        army.position.x,
        army.position.y,
        army.type,
        army.owner,
        army.base_movement,
        army.points,
        army.strength,
        army.home_city,
        army.experience,
        army.upkeep,
        army.flags,
        army.orders,
        army.vector,
        army.arrival,
        army.reserved,
        army.destination.x,
        army.destination.y,
    )


class Round:
    def __init__(self, dos, path, mode):
        self.dos = dos
        self.source = bytearray(path.read_bytes())
        self.word = lambda off: struct.unpack_from("<h", self.source, off)[0]
        self.n = self.word(0x157B)
        self.tiles = (U16 * CELLS).from_buffer_copy(path.with_suffix(".MAP").read_bytes())
        self.classes = (U8 * 256).from_buffer_copy(self.source[0x710:0x810])
        self.cities = (City * self.n)()
        self.queues = (Production * self.n)()
        self.traits = (U8 * (29 * 6))()
        for i in range(29):
            self.traits[6 * i] = int(i % 3 == 0)
            self.traits[6 * i + 5] = int(i % 4 == 0)
        self.armies = (Army * 1000)()
        for a in self.armies:
            a.position = a.destination = Point(-1, -1)
            a.owner = 255
            a.orders, a.vector, a.arrival, a.reserved = 0xBD, 0xAF, 0xCD, 0xDA
        self.rules, self.sys, self.s, self.world, self.turn = Rules(), System(), Selection(), World(), Turn()
        self.rules.cities, self.rules.city_count = self.cities, self.n
        self.sys.map.tiles, self.sys.map.classes, self.sys.search = (
            self.tiles,
            self.classes,
            ct.addressof(self.rules),
        )
        self.s.system, self.world.selection, self.turn.world = (
            ct.pointer(self.sys),
            ct.pointer(self.s),
            ct.pointer(self.world),
        )
        self.world.tiles, self.world.armies, self.world.army_capacity = self.tiles, self.armies, 1000
        self.strength = (I8 * (29 * 9))()
        self.world.strength = self.strength
        self.turn.production, self.turn.unit_traits = ct.addressof(self.queues), self.traits
        self.rules.current_side = 2
        self.turn.round = 3
        self.turn.neutral_level = 1 if mode == "quiet" else 2
        self.turn.active[2] = 1
        self.turn.service = Service(lambda *_: 0)
        for i in range(8):
            self.turn.gold[i] = self.word(0x185 + 20 * i)
            self.turn.enhanced[i] = int(i == 2 and mode in ("enhanced", "poor"))
        if mode == "poor":
            self.turn.gold[2] = 0
            self.turn.round = 8
        for i, queue in enumerate(self.queues):
            row = 0x157D + 65 * i
            self.cities[i] = City(Point(*struct.unpack_from("<hh", self.source, row)), self.source[row + 21])
            for slot, field in enumerate(("units", "time", "strength", "movement", "cost")):
                getattr(queue, field)[:] = struct.unpack_from("<4b", self.source, row + 22 + 4 * slot)
            queue.income = self.word(row + 42)
            queue.current, queue.remaining = struct.unpack_from("<bb", self.source, row + 44)
            queue.active = self.source[row + 48]
            queue.vectoring = self.word(row + 49)
            queue.target = Point(self.word(row + 51), self.word(row + 53))
            if mode != "shipped" and i < 5:
                # Activate a subset exactly as an in-progress game would. Preserve original unit choices.
                queue.active = 1
                queue.current = queue.units[0]
                queue.remaining = i % 3
                if i == 3:
                    for a in self.armies[:4]:
                        a.position = self.cities[i].position
                        a.owner = 15
                    self.world.army_count = 4
        self.initial_armies = b"".join(map(army_bytes, self.armies))
        dos.cpu.mem_write(dos.pool_seg * 16 + dos.pool_off, self.initial_armies)
        dos.cpu.mem_write(dos.tile_base, bytes(self.tiles))
        dos.cpu.mem_write(dos.class_base, bytes(self.classes))
        dos.cpu.mem_write(dos.map_data + 0x60B, bytes(self.strength))
        dos.cpu.mem_write(dos.map_data + 0xF0, bytes(self.turn.enhanced))
        for i in range(8):
            self.write_word(0x185 + 20 * i, self.turn.gold[i])
        for off, value in (
            (0x110, 2),
            (0x11A, self.turn.neutral_level),
            (0x135, self.turn.round),
            (0x181, self.world.army_count),
            (0x157B, self.n),
        ):
            self.write_word(off, value)
        self.update_city_image()
        dos.cpu.mem_write(dos.map_data + 0x157D, bytes(self.source[0x157D : 0x157D + 65 * self.n]))
        traits_address = 16 * dos.ds + dos.word(dos.location("bestProductionFor") + 0xFA)
        dos.cpu.mem_write(traits_address, bytes(self.traits))

    def write_word(self, offset, value):
        self.dos.cpu.mem_write(self.dos.map_data + offset, struct.pack("<H", value & 65535))

    def update_city_image(self):
        for i, c in enumerate(self.queues):
            row = 0x157D + i * 65
            struct.pack_into("<bb", self.source, row + 44, c.current, c.remaining)
            self.source[row + 48] = c.active & 255
            struct.pack_into("<hhh", self.source, row + 49, c.vectoring, c.target.x, c.target.y)

    def check(self, identity):
        d = self.dos
        self.update_city_image()
        expected = d.cpu.mem_read(d.map_data + 0x157D, 65 * self.n)
        assert self.source[0x157D : 0x157D + 65 * self.n] == expected, (
            identity,
            "queues",
            [
                (i // 65, i % 65, v, expected[i])
                for i, v in enumerate(self.source[0x157D : 0x157D + 65 * self.n])
                if v != expected[i]
            ][:8],
        )
        assert bytes(self.tiles) == d.cpu.mem_read(d.tile_base, 2 * CELLS), (identity, "tiles")
        assert self.world.army_count == d.word(d.map_data + 0x181), (identity, "army count")
        a = b"".join(map(army_bytes, self.armies))
        b = d.cpu.mem_read(d.pool_seg * 16 + d.pool_off, len(a))
        assert a == b, (
            identity,
            "army pool",
            [(i // 22, i % 22, v, b[i]) for i, v in enumerate(a) if v != b[i]][:8],
        )
        assert list(self.turn.gold) == [d.word(d.map_data + 0x185 + 20 * i) for i in range(8)], (
            identity,
            "gold",
        )


def check_options(dos, lib, r):
    count = 0
    for mode in range(7):
        for inspect in (0, 1):
            dos_result = dos.run("bestProductionFor", 0, mode, 1, inspect)
            value = lib.w2c_bestProductionFor(ct.byref(r.turn), 0, mode, 1, inspect)
            assert value == dos_result, (dos.version, "choice", mode, inspect, value, dos_result)
            count += 1
    for target in (-1, 12, 101):
        at = Point(15, 14)
        old = r.world.army_count
        actual = dos.run("cityProduceArmy", 0, at.x, at.y, target) & 65535
        segment = dos.cpu.reg_read(UC_X86_REG_DX)
        army = lib.w2c_cityProduceArmy(ct.byref(r.turn), 0, at, target)
        assert (actual, segment) == (dos.pool_off + 22 * old, dos.pool_seg)
        assert ct.addressof(army.contents) == ct.addressof(r.armies[old])
        r.check((dos.version, "spawn", target))
        count += 1
    for round, gold in ((5, 0), (6, 0), (6, 500)):
        r.turn.round = round
        r.turn.gold[2] = gold
        r.write_word(0x135, round)
        r.write_word(0x185 + 2 * 20, gold)
        unit = r.queues[0].units[1]
        expected = dos.run("setCityProduction", 0, unit, 1, 1)
        assert lib.w2c_setCityProduction(ct.byref(r.turn), 0, unit, 1, 1) == expected
        r.check((dos.version, "treasury", round, gold))
        count += 1
    r.queues[0].remaining = 7
    r.source[0x157D + 45] = 7
    dos.cpu.mem_write(dos.map_data + 0x157D + 45, bytes((7,)))
    dos.run("vectorCityTo", 0, 1)
    lib.w2c_vectorCityTo(ct.byref(r.turn), 0, 1)
    r.check((dos.version, "vector"))
    count += 1
    # Enter via the caller and let the original nextSide run production before dispatching side 2.
    r.turn.wrap = 1
    r.write_word(0x118, 1)
    r.write_word(0x122, 0)
    dos.cpu.mem_write(dos.map_data + 0x137, bytes(r.turn.active))
    dos.turn_events = []
    dos.run("nextSide", instruction_limit=3000000)
    lib.w2c_nextSide(ct.byref(r.turn))
    r.check((dos.version, "round rollover"))
    assert r.turn.round == dos.word(dos.map_data + 0x135) and r.rules.current_side == dos.word(dos.side)
    count += 1
    # The DOS garrison routine writes zero through the far null result when all 1000 slots are full.
    for a in r.armies:
        a.owner = 3
    r.world.army_count = 1000
    r.write_word(0x181, 1000)
    dos.cpu.mem_write(dos.pool_seg * 16 + dos.pool_off, b"".join(map(army_bytes, r.armies)))
    null_slot = bytes(dos.cpu.mem_read(7, 1))
    dos.cpu.mem_write(7, bytes((0xA5,)))
    dos.run("produceGarrison", 0)
    lib.w2c_produceGarrison(ct.byref(r.turn), 0)
    assert dos.cpu.mem_read(7, 1) == bytes(1)
    dos.cpu.mem_write(7, null_slot)
    r.check((dos.version, "full army pool"))
    count += 1
    return count


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("library", "research", "install"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    lib = ct.CDLL(str(args.library.resolve()))
    lib.w2c_doNeutralProduction.argtypes, lib.w2c_doNeutralProduction.restype = [PT], None
    lib.w2c_bestProductionFor.argtypes, lib.w2c_bestProductionFor.restype = [PT, WORD, WORD, WORD, WORD], WORD
    lib.w2c_cityProduceArmy.argtypes, lib.w2c_cityProduceArmy.restype = [PT, WORD, Point, WORD], ArmyPtr
    lib.w2c_nextSide.argtypes, lib.w2c_nextSide.restype = [PT], None
    lib.w2c_setCityProduction.argtypes, lib.w2c_setCityProduction.restype = [PT, WORD, WORD, WORD, WORD], WORD
    lib.w2c_vectorCityTo.argtypes, lib.w2c_vectorCityTo.restype = [PT, WORD, WORD], None
    lib.w2c_produceGarrison.argtypes, lib.w2c_produceGarrison.restype = [PT, WORD], None
    maps = ("TUTORIA", "DRAGON", "ERYTHEA", "HADESHA", "ISLADIA", "RANDOM", "SORCERY")
    for v, (directory, digest) in VERSIONS.items():
        binary = (args.research / "references/local-builds" / directory / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(binary).hexdigest() == digest
        dos = TurnDOS(binary, v, args.research / "decompilation" / ("classic-" + v))
        tests, produced = 0, 0
        for name in maps:
            path = args.install / name / (name + ".SCN")
            for mode in ("shipped", "quiet", "active", "enhanced", "poor"):
                r = Round(dos, path, mode)
                for _ in range(3):
                    dos.run("doNeutralProduction", instruction_limit=3000000)
                    lib.w2c_doNeutralProduction(ct.byref(r.turn))
                    r.check((v, name, mode, tests))
                    tests += 1
                produced += sum(a.owner == 15 for a in r.armies) - (4 if mode != "shipped" and r.n > 3 else 0)
        r = Round(dos, args.install / "TUTORIA/TUTORIA.SCN", "active")
        extra = check_options(dos, lib, r)
        assert produced > 0
        print(
            f"Classic {v}: {tests} production rounds, {produced} new garrisons, {extra} boundary and caller cases."
        )
