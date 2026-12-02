"""Compare player recruitment, delayed transfers and report entries against Classic DOS."""

import argparse
import ctypes as ct
import hashlib
import struct
from pathlib import Path

from compare_dos import Point, VERSIONS, WORD
from gameplay_dos import CELLS, U8
from army_orders_dos import Army, ArmyPtr
from production_dos import Round, army_bytes
from turn_dos import TurnDOS, PT, Item, Service
from compare_dos import STACK
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_SP


class Recruit(ct.Structure):
    _fields_ = [("kind", U8), ("unit", U8), ("source", U8), ("target", U8), ("army", ArmyPtr)]


def setup(dos, path, mode):
    r = Round(dos, path, "shipped")
    r.turn.recruit_capacity = 100
    r.report = (Recruit * 100)()
    r.turn.recruits = ct.addressof(r.report)
    r.overlay = (U8 * CELLS).from_buffer_copy(path.with_suffix(".RD").read_bytes())
    r.rules.visibility = r.overlay
    r.costs = (WORD * 12)(1, 1, 1, 2, 4, 6, 0, 2, 5, 2, 1, 2)
    r.sys.map.cost = r.costs
    # The arrival table has the same contents across the three binaries.
    actual_costs = 16 * dos.ds + dos.word(dos.location("armyCanArrive") + 0x78)
    assert dos.cpu.mem_read(actual_costs, 24) == bytes(r.costs)
    r.items = (Item * 22)()
    r.turn.economy.items = r.items
    for i, item in enumerate(r.items):
        row = 0xCE9 + 29 * i
        item.location = r.source[row + 22]
        item.x, item.y = struct.unpack_from("<hh", r.source, row + 25)
        dos.cpu.mem_write(dos.map_data + row, bytes(r.source[row : row + 29]))

    def set_city(i, owner, remaining, vector=0, target=None):
        row = 0x157D + 65 * i
        r.cities[i].owner = owner
        r.source[row + 21] = owner
        q = r.queues[i]
        q.current = q.units[0]
        q.remaining = remaining
        q.vectoring = vector
        if target is not None:
            q.target = target

    if mode != "shipped":
        set_city(0, 2, 1)
        set_city(1, 2, 2)
        set_city(2, 2, 1, 1, r.cities[1].position)
        set_city(3, 2, 1, 1, Point(-2, -2))
        set_city(4, 3, 1)
    if mode in ("standard", "blocked_standard", "standard_removed"):
        x, y = 15, 13
        r.items[2].location, r.items[2].x, r.items[2].y = 1, x, y
        r.overlay[y * 112 + x] |= 0x40
        r.tiles[y * 112 + x] = 7
        r.classes[7] = 7
        row = dos.map_data + 0xCE9 + 29 * 2
        dos.cpu.mem_write(row + 22, bytes((1,)))
        dos.cpu.mem_write(row + 25, struct.pack("<hh", x, y))
    if mode == "poor":
        r.turn.gold[2] = 0
        r.write_word(0x185 + 40, 0)
    if mode in ("full_city", "blocked_standard", "captured", "return_home", "bad_terrain"):
        target = r.cities[0].position
        stacks = 32 if mode == "full_city" else 8 if mode == "blocked_standard" else 0
        for i in range(stacks):
            a = r.armies[i]
            a.owner, a.type = 2, 3
            a.position = (
                Point(target.x + (i // 8) % 2, target.y + (i // 16)) if mode == "full_city" else Point(15, 13)
            )
        r.world.army_count = stacks
    if mode in ("captured", "return_home", "bad_terrain"):
        a = r.armies[0]
        a.owner, a.type, a.arrival = 2, 2, 102
        a.position = Point(-1, -1)
        a.home_city = 4 if mode == "return_home" else 0
        a.vector = 2 * (1 if mode == "bad_terrain" else 4) + 1
        if mode == "bad_terrain":
            tile = r.cities[1].position
            r.tiles[tile.y * 112 + tile.x] = 6
            r.classes[6] = 6
            r.traits[12] = 0
        r.world.army_count = 1
    r.update_city_image()
    dos.cpu.mem_write(dos.map_data + 0x157D, bytes(r.source[0x157D : 0x157D + 65 * r.n]))
    dos.cpu.mem_write(dos.pool_seg * 16 + dos.pool_off, b"".join(map(army_bytes, r.armies)))
    r.write_word(0x181, r.world.army_count)
    dos.cpu.mem_write(dos.visible, bytes(r.overlay))
    dos.cpu.mem_write(dos.tile_base, bytes(r.tiles))
    dos.cpu.mem_write(dos.class_base, bytes(r.classes))
    return r


def compare_records(dos, r):
    raw = dos.cpu.mem_read(dos.report, 801)
    assert r.turn.recruit_count == raw[800], (dos.version, "count", r.turn.recruit_count, raw[800])
    for i in range(r.turn.recruit_count):
        row = r.report[i]
        off, seg = struct.unpack_from("<HH", raw, 400 + 4 * i)
        assert seg == dos.pool_seg
        index = (ct.addressof(row.army.contents) - ct.addressof(r.armies)) // ct.sizeof(Army)
        expected = (raw[i], raw[i + 100], raw[i + 200], raw[i + 300], (off - dos.pool_off) // 22)
        assert (row.kind, row.unit, row.source, row.target, index) == expected, (dos.version, i, expected)


def compare_phases(dos, lib, path):
    tests = 0
    for stage, round, gameover, stopped, surrender, accepted, offer in (
        (0, 1, 0, 0, 0, 0, 0),
        (0, 2, 0, 0, 0, 0, 0),
        (0, 3, 0, 0, 0, 0, 1),
        (1, 1, 0, 0, 0, 0, 0),
        (2, 1, 0, 0, 0, 0, 0),
        (3, 2, 0, 0, 0, 0, 0),
        (2, 2, 1, 0, 0, 0, 0),
        (0, 3, 0, 0, 1, 0, 0),
        (0, 3, 0, 0, 1, 1, 0),
        (0, 2, 1, 1, 0, 0, 0),
    ):
        r = setup(dos, path, "standard")
        r.turn.round, r.turn.game_over, r.turn.stop = round, gameover, stopped
        r.turn.surrender, r.turn.surrender_shown, r.turn.tutorial, r.turn.tutorial_flags = (
            surrender,
            accepted,
            1,
            0,
        )
        for off, value in (
            (0x135, round),
            (0x15B, gameover),
            (0x157, stopped),
            (0x15D, surrender),
            (0x15F, accepted),
            (0x12E, 1),
        ):
            r.write_word(off, value)
        dos.cpu.mem_write(dos.map_data + 0x134, bytes(1))
        calls = []

        def service(_, event, arg):
            calls.append((event, arg))
            return offer if event == 29 else 0

        r.turn.service = Service(service)
        dos.frames, dos.calls, dos.reply = [], [], lambda _: 0
        dos.turn_events = []
        dos.hero_offer = offer
        dos.cpu.mem_write(dos.report, bytes(801))
        dos.run("humanProductionPhase", stage, instruction_limit=4000000)
        lib.w2c_humanProductionPhase(ct.byref(r.turn), stage)
        assert calls == dos.turn_events, (dos.version, stage, calls, dos.turn_events)
        assert r.turn.tutorial_flags == dos.cpu.mem_read(dos.map_data + 0x134, 1)[0]
        r.check((dos.version, "human", stage, round, offer))
        compare_records(dos, r)
        tests += 1
    return tests


def compare_crowded_city(dos, lib, path):
    # DOS takes 1d3-2 separately for X and Y. Supply the rolls and let original code select the tile.
    sites = [dos.location("cityFreeTile") + ip - 0xBFF for ip in (0xCC7, 0xCEE)]
    rolls = []

    def roll(cpu, pc, size, _):
        frame = 16 * STACK + cpu.reg_read(UC_X86_REG_SP)
        assert struct.unpack("<hhh", cpu.mem_read(frame, 6)) == (1, 3, -2)
        cpu.reg_write(UC_X86_REG_AX, rolls.pop(0) & 65535)

    hooks = []
    for site in sites:
        assert dos.cpu.mem_read(site, 1) == bytes((0x9A,))
        dos.cpu.mem_write(dos.far_target(site), bytes((0xCB,)))
        hooks.append(dos.cpu.hook_add(UC_HOOK_CODE, roll, begin=site, end=site))
    for attempt in (0, 1, 2, 20, 21):
        r = setup(dos, path, "full_city")
        center = r.cities[0].position
        here = center.y * 112 + center.x
        r.tiles[here] |= 0x1000
        r.tiles[here - 113] &= 0xEFFF
        dos.cpu.mem_write(dos.tile_base, bytes(r.tiles))
        sequence = [0, 0] * min(20, max(0, attempt - 1)) + ([-1, -1] if 0 < attempt < 21 else [])
        rolls[:] = sequence
        expected_rolls = list(sequence)

        def native_roll(_, event, arg):
            assert (event, arg) == (25, 3)
            return expected_rolls.pop(0)

        r.turn.service = Service(native_roll)
        result = Point(-17, -21)
        dos.cpu.mem_write(0xD3000, bytes(result))
        expected = dos.run("cityFreeTile", 0, int(attempt > 0), 0, 0xD300, 2, 0xD300)
        actual = lib.w2c_cityFreeTile(ct.byref(r.turn), 0, int(attempt > 0), ct.byref(result))
        assert expected == actual == int(0 < attempt < 21)
        assert not rolls and not expected_rolls
        assert bytes(result) == dos.cpu.mem_read(0xD3000, 4), (dos.version, attempt, result.x, result.y)
    for h in hooks:
        dos.cpu.hook_del(h)
    return 5


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("library", "research", "install"):
        parser.add_argument(arg, type=Path)
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    lib = ct.CDLL(str(args.library.resolve()))
    lib.w2c_doSideProduction.argtypes, lib.w2c_doSideProduction.restype = [PT], WORD
    lib.w2c_humanProductionPhase.argtypes, lib.w2c_humanProductionPhase.restype = [PT, WORD], None
    lib.w2c_cityFreeTile.argtypes, lib.w2c_cityFreeTile.restype = [PT, WORD, WORD, ct.POINTER(Point)], WORD
    names = ("TUTORIA", "DRAGON", "ERYTHEA", "HADESHA", "ISLADIA", "RANDOM", "SORCERY")
    for v, (directory, digest) in VERSIONS.items():
        binary = (args.research / "references/local-builds" / directory / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(binary).hexdigest() == digest
        dos = TurnDOS(binary, v, args.research / "decompilation" / ("classic-" + v))
        count = 0
        events = [0, 0, 0]
        for name in names:
            path = args.install / name / (name + ".SCN")
            for mode in (
                "shipped",
                "funded",
                "poor",
                "standard",
                "standard_removed",
                "blocked_standard",
                "full_city",
                "captured",
                "return_home",
                "bad_terrain",
            ):
                r = setup(dos, path, mode)
                for phase in range(4):
                    if mode == "standard_removed" and phase == 1:
                        r.overlay[13 * 112 + 15] &= 0xBF
                        dos.cpu.mem_write(dos.visible, bytes(r.overlay))
                    returned = dos.run("doSideProduction", instruction_limit=4000000)
                    actual = lib.w2c_doSideProduction(ct.byref(r.turn))
                    assert returned == actual, (v, name, mode, phase, "return", returned, actual)
                    r.check((v, name, mode, phase))
                    compare_records(dos, r)
                    for i in range(actual):
                        events[r.report[i].kind] += 1
                    count += 1
        phase_checks = compare_phases(dos, lib, args.install / "TUTORIA/TUTORIA.SCN")
        crowded = compare_crowded_city(dos, lib, args.install / "TUTORIA/TUTORIA.SCN")
        print(
            f"Classic {v}: {count} recruitment phases, arrivals/dispatched/local={events}; {phase_checks} human dispatch and {crowded} crowded city cases."
        )
