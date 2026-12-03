"""Execute original side transitions and human moves from a real round-20 Classic save."""

import argparse
import csv
import ctypes as ct
import hashlib
import struct
import tempfile
from pathlib import Path

from army_orders_dos import Army, Notify
from compare_dos import Point, VERSIONS, WORD
from gameplay_dos import CELLS, U8
from production_dos import Round, army_bytes
from startup_dos import connect_turn
from random_dos import Random, prepare
from turn_dos import Service
from new_world_dos import NewWorldDOS, NewWorld
from overlay_dos import load_overlay


def load_parts(saved, path):
    path.write_bytes(saved[84:12085])
    path.with_suffix(".MAP").write_bytes(saved[12085:47029])
    path.with_suffix(".RD").write_bytes(saved[69029:86501])
    return saved[47029:69029]


def configure_end(d, b, f):
    for n in ("endTurn", "scoreDiplomacy", "heroFlightItems"):
        load_overlay(d, b, f, n)
    edges = list(csv.DictReader((f / "calls.tsv").open(), delimiter="\t"))
    seg, ip = d.entries["endTurn"]
    calls = [e for e in edges if e["caller"] == f"{seg + 0x1000:04x}:{ip:04x}"]
    assert len(calls) == 11
    for row in calls[1:3] + calls[4:9]:
        pc = seg * 16 + int(row["call_site"][5:], 16)
        if d.cpu.mem_read(pc, 1) == bytes((0x9A,)):
            d.cpu.mem_write(pc, bytes((0x90,)) * 5)
        else:
            assert d.cpu.mem_read(pc - 1, 2) == bytes((0x0E, 0xE8))
            d.cpu.mem_write(pc - 1, bytes((0x90,)) * 4)
    return prepare(d, b, f)


def restore_save(v, lib, d, b, f, path, pool, types, explored, seed):
    state = configure_end(d, b, f)
    d.cpu.mem_write(d.map_data, path.read_bytes())
    r = Round(d, path, "shipped")
    for i, a in enumerate(r.armies):
        (
            x,
            y,
            a.type,
            a.owner,
            a.base_movement,
            a.points,
            a.strength,
            a.home_city,
            a.experience,
            a.upkeep,
            a.flags,
            a.orders,
            a.vector,
            a.arrival,
            a.reserved,
            tx,
            ty,
        ) = struct.unpack_from("<hhBBbbbbbbHBBBBhh", pool, i * 22)
        a.position, a.destination = Point(x, y), Point(tx, ty)
    for i in range(8):
        r.turn.active[i] = r.word(0x137 + 2 * i)
        r.turn.home[i], r.turn.capitol[i] = (
            Point(*struct.unpack_from("<hh", r.source, 0x189 + 20 * i)),
            Point(*struct.unpack_from("<hh", r.source, 0x193 + 20 * i)),
        )
    r.rules.edition = {"1.02": 0, "1.02a": 2, "1.11": 1}[v]
    connect_turn(d, lib, r, path)
    world_map = NewWorld()
    for i in range(r.n):
        world_map.region[i] = r.source[0x157d + 65*i + 47]
    world_map.overlay = r.overlay
    world_map.explored = (U8 * CELLS).from_buffer_copy(explored)
    r.turn.world_map = ct.addressof(world_map)
    d.cpu.mem_write(d.FOG * 16 + 512, explored)
    # Restore exact live scalar fields after the construction fixture allocated storage.
    for name, off in (
        ("round", 0x135),
        ("index", 0x173),
        ("wrap", 0x118),
        ("neutral_level", 0x11A),
        ("surrender", 0x15D),
        ("surrender_shown", 0x15F),
    ):
        setattr(r.turn, name, r.word(off))
        r.write_word(off, r.word(off))
    r.turn.score[:] = struct.unpack_from("<8h", r.source, 0x10E3)
    r.world.army_count = r.word(0x181)
    r.write_word(0x181, r.world.army_count)
    d.cpu.mem_write(d.pool_seg * 16 + d.pool_off, pool)
    r.strength[:] = struct.unpack_from("<261b", r.source, 0x60B)
    d.cpu.mem_write(d.map_data + 0x60B, bytes(r.strength))
    lib.w2c_buildArmyMoveFlags((U8 * len(types)).from_buffer_copy(types), r.traits)
    d.cpu.mem_write(d.fly_base, bytes(r.traits))
    r.flight = (U8 * 29)(*r.traits[::6])
    r.world.flight = r.flight
    rnd = Random()
    lib.w2c_srand(ct.byref(rnd), seed)
    d.run("srand", seed)
    r.turn.service = Service(
        lambda t, event, argument: lib.w2c_dice(ct.byref(rnd), 1, argument, 0) if event == 36 else 0
    )
    r.s.notify = Notify(lambda *_: None)
    d.run("setTerrain", r.rules.current_side, 1, instruction_limit=4000000)
    lib.w2c_setTerrain(ct.byref(r.sys), r.rules.current_side, 1)
    d.reply = lambda job: 1 if job in (2, 5) else 0xFFFFFFFF if job == 8 else 0
    world_map.viewport = Point(*struct.unpack_from("<hh", r.source, 0x17d))
    r.s.viewport = Point(r.word(0x177), r.word(0x175))
    world_map.diplomacy = r.word(0x11c)
    return r, world_map, rnd, state


def check(v, lib, d, b, f, path, pool, types, explored):
    r, world_map, rnd, state = restore_save(v, lib, d, b, f, path, pool, types, explored, 42)
    # Orders redirect no unrelated armies. The test player selects a single unit by original army index.
    moved = 0
    for phase in range(9):
        side = r.rules.current_side
        candidates = [
            i
            for i, a in enumerate(r.armies[: r.world.army_count])
            if a.owner == side and a.position.x >= 0 and a.points >= 3
        ]
        if candidates or phase == 0:
            selected = (
                16
                if phase == 0
                else next((i for i in candidates if r.armies[i].destination.x < 0), candidates[0])
            )
            a = r.armies[selected]
            position = (a.position.x, a.position.y)
            pointer = struct.pack("<HH", d.pool_off + 22 * selected, d.pool_seg)
            r.s.leader = ct.pointer(a)
            for j in range(8):
                r.s.armies[j] = ct.pointer(a) if j == 0 else None
            d.cpu.mem_write(d.leader, pointer)
            d.cpu.mem_write(d.slots, pointer + bytes(28))
            d.run("stackMovementMode", instruction_limit=12000000)
            lib.w2c_stackMovementMode(ct.byref(r.turn))
            assert (r.s.status, r.s.bonus, r.s.budget) == (
                d.word(d.status),
                d.word(d.bonus),
                d.word(d.budget),
            ), (v, phase, selected, "selection")
            for dx, dy in ((1, 0), (0, 1), (-1, 0), (0, -1)):
                x, y = position[0] + dx, position[1] + dy
                if not (0 <= x < 112 and 0 <= y < 156):
                    continue
                original = d.run("moveStack", x, y, 1, instruction_limit=16000000)
                actual = lib.w2c_moveStack(ct.byref(r.world), Point(x, y), 1)
                assert original == actual, (v, phase, "move result", original, actual)
                r.check((v, phase, "move"))
                if (a.position.x, a.position.y) != position:
                    moved += 1
                    break
        d.run("endTurn", instruction_limit=20000000)
        lib.w2c_endTurn(ct.byref(r.turn))
        assert bytes(r.overlay) == d.cpu.mem_read(d.visible, CELLS), (v, phase, "road and fog overlay")
        assert ct.string_at(world_map.explored, CELLS) == d.cpu.mem_read(d.FOG * 16 + 512, CELLS)
        assert bytes(r.turn.score) == d.cpu.mem_read(d.map_data + 0x10E3, 16), (v, phase, "scores")
        assert bytes(rnd) == d.cpu.mem_read(state, 4), (v, phase, "random state")
        assert (r.turn.round, r.turn.index, r.rules.current_side) == (
            d.word(d.map_data + 0x135),
            d.word(d.map_data + 0x173),
            d.word(d.side),
        ), (v, phase, "turn")
        assert bytes(r.relations) == d.cpu.mem_read(d.map_data + 0x153B, 64), (v, phase, "diplomacy")
        r.check((v, phase, "endTurn"))
    assert moved >= 2 and r.turn.round == 22, (v, moved, r.turn.round)
    # Exercise the patch-specific signed overflow on the save's side-4 hero, and the flight item branch.
    r.rules.current_side = 4
    r.write_word(0x110, 4)
    hero = r.armies[4]
    assert hero.owner == 4 and hero.type == 28
    hero.base_movement = 75
    hero.points = 2
    hero.flags &= 0xEFFF
    d.cpu.mem_write(d.pool_seg * 16 + d.pool_off + 22 * 4, army_bytes(hero))
    for power in (5, 6):
        r.items[8].power = power
        r.items[8].carrier = 4
        r.items[8].location = 3
        addr = d.map_data + 0xCE9 + 29 * 8
        d.cpu.mem_write(addr + 20, bytes((power,)))
        d.cpu.mem_write(addr + 22, struct.pack("<Bh", 3, 4))
        args = (d.pool_off + 22 * 4, d.pool_seg)
        for name, effect in (("heroFlightItems", 5), ("heroDoubleMoveItems", 6)):
            actual = getattr(lib, "w2c_" + name)(ct.byref(r.turn), 4)
            assert actual == d.run(name, *args) and (power != effect or actual > 0)
    d.run("resetMovement")
    lib.w2c_resetMovement(ct.byref(r.turn))
    r.check((v, "hero-stack overflow"))
    assert hero.points == (-104 if v == "1.02" else 99), (v, hero.points)
    # A unilateral peace or truce offer uses the real game die before changing the score.
    for current, offered, other in ((2, 0, 2), (2, 1, 2), (1, 0, 1), (2, 0, 0)):
        r.relations[4 * 8 + 2] = (offered << 2) | current
        r.relations[2 * 8 + 4] = other << 2
        d.cpu.mem_write(d.map_data + 0x153B, bytes(r.relations))
        d.run("scoreDiplomacy")
        lib.w2c_scoreDiplomacy(ct.byref(r.turn))
        assert bytes(r.turn.score) == d.cpu.mem_read(d.map_data + 0x10E3, 16) and bytes(
            rnd
        ) == d.cpu.mem_read(state, 4)
    return moved


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    for n in ("library", "research", "save", "army_file"):
        p.add_argument(n, type=Path)
    args = p.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    lib = ct.CDLL(str(args.library.resolve()))
    for name in ("moveStack", "dice"):
        getattr(lib, "w2c_" + name).restype = WORD
    saved = args.save.read_bytes()
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp) / "ROUND.SCN"
        pool = load_parts(saved, path)
        for v, (folder, digest) in VERSIONS.items():
            f = args.research / "decompilation" / ("classic-" + v)
            b = (args.research / "references/local-builds" / folder / "WARLORD2.EXE").read_bytes()
            assert hashlib.sha256(b).hexdigest() == digest
            d = NewWorldDOS(b, v, f)
            moves = check(v, lib, d, b, f, path, pool, args.army_file.read_bytes(), saved[86501:103973])
            print(
                f"Classic {v}: {moves} actual army moves and nine human end-turns through tournament round 22."
            )
