"""Follow Roger's actual party over deep water and compare the army sinking rules."""

import argparse
import ctypes as ct
import hashlib
import struct
import tempfile
from pathlib import Path
from unicorn import UC_HOOK_CODE

from compare_dos import Point, VERSIONS
from field_combat_dos import check
from fortified_site_dos import prepare_selection
from hero_combat_dos import compare_hero_records
from hero_inventory_dos import ITEM_SEG
from human_combat_dos import HumanDOS
from play_dos import load_parts
from production_dos import army_bytes
from army_orders_dos import ArmyPtr


def compare_flight(d, lib, r):
    indices = (5, 11, 27)
    candidates = (ArmyPtr * 3)(*(ct.pointer(r.armies[i]) for i in indices))
    enabled = (ct.c_int16 * 3)()
    flying_type = next(i for i in range(28) if r.traits[6 * i])
    original = (r.armies[11].type, r.armies[11].flags, r.items[9].location)
    scratch = 0x300
    segment = 0xF800
    d.cpu.mem_write(
        segment * 16 + scratch,
        b"".join(struct.pack("<HH", d.pool_off + 22 * i, d.pool_seg) for i in indices),
    )
    for item in (True, False):
        r.items[9].location = 3 if item else 0
        d.cpu.mem_write(d.map_data + 0xCE9 + 29 * 9 + 22, bytes([r.items[9].location]))
        for embarked in (True, False):
            r.armies[11].type = flying_type
            r.armies[11].flags = (original[1] & ~0x1000) | (0x1000 if embarked else 0)
            d.cpu.mem_write(d.pool_seg * 16 + d.pool_off + 22 * 11, army_bytes(r.armies[11]))
            for mask in range(8):
                enabled[:] = [(mask >> i) & 1 for i in range(3)]
                d.cpu.mem_write(segment * 16 + scratch + 20, bytes(enabled))
                original_result = d.run("flight", scratch, segment, scratch + 20, segment, 3)
                native = lib.w2c_armyGroupCanFly(ct.byref(r.turn), candidates, enabled, 3)
                expect = (
                    not mask or bool(mask & 1 and item) or (not mask & 4 and mask & 2 and not embarked)
                )
                assert bool(original_result) == bool(native) == bool(expect), (
                    d.version,
                    item,
                    embarked,
                    mask,
                )
    r.armies[11].type, r.armies[11].flags, r.items[9].location = original
    d.cpu.mem_write(d.pool_seg * 16 + d.pool_off + 22 * 11, army_bytes(r.armies[11]))
    d.cpu.mem_write(d.map_data + 0xCE9 + 29 * 9 + 22, bytes([original[2]]))


def replay(d, lib, r, world, combat, snapshot, end_turn):
    prepare_selection(d)
    hero = (d.pool_off + 5 * 22, d.pool_seg)

    def select(expected):
        actual = d.run("selectHuman", *hero, instruction_limit=18000000)
        assert actual == expected, (actual, expected, d.computer_turn, list(d.reached))
        assert lib.w2c_selectArmyGroup(ct.byref(r.turn), ct.byref(r.armies[5])) == expected
        assert r.world.group_count == d.word(d.groups)

    d.alias("sinking", "selectHuman", 2)
    d.alias("flight", "sinking", 0)
    # The human turn startup and the selection overlay both call the resident check.
    pc = d.location("sinking")
    mz = 16 * struct.unpack_from("<H", d.binary, 8)[0]
    assert bytes(d.cpu.mem_read(pc, 3)) == d.binary[mz + pc : mz + pc + 3] == bytes.fromhex("558bec")
    d.alias("humanTurnSinking", "originalHuman", 37)
    assert d.entries["humanTurnSinking"] == d.entries["sinking"]
    d.alias("release", "sinking", 1)
    assert d.entries["release"] == d.entries["releaseArmy"]
    d.alias("sinkingOwners", "sinking", 5)
    assert d.entries["sinkingOwners"] == d.entries["refreshMapOwners"]
    for i in (4, 6, 7, 8, 9, 10, 11):
        d.omit("sinking", i)
    d.reached = []
    for name in ("sinking", "flight", "release", "sinkingOwners", "heroFlightItems"):
        pc = d.location(name)
        d.cpu.hook_add(UC_HOOK_CODE, lambda c, a, s, n: d.reached.append(n), name, begin=pc, end=pc)
    if d.case == "select":
        compare_flight(d, lib, r)
    select(1)
    assert r.world.group_count == 8
    d.alias("queryVisibility", "setSelectedArmyDestination", 1)
    d.load("queryVisibility", d.entries["queryVisibility"][1] + 0x15D)
    for i in (2, 5, 8, 9):
        d.omit("setSelectedArmyDestination", i)
    x, y = (91, 94) if d.case == "alternate" else (92, 93)
    d.mouse_input, d.visible_input, d.calls = (400 + 2 * x, 30 + 2 * y), 0, []
    d.run("setSelectedArmyDestination", 0, 1, instruction_limit=20000000)
    assert lib.w2c_orderSelectedArmyToTile(ct.byref(r.s), Point(x, y), 1)
    d.run("issueMove", x, y, instruction_limit=20000000)
    lib.w2c_moveHumanSelection(ct.byref(r.turn), Point(x, y))
    snapshot("first route toward the water")
    if d.case == "alternate" and d.version == "1.11":
        assert (r.armies[5].position.x, r.armies[5].position.y) == (91, 86)
        end_turn(21, 4)
        print(f"{d.version}: the alternate 91,94 route stopped before the first step.", flush=True)
        return
    party = [
        i for i, a in enumerate(r.armies) if a.owner == 2 and (a.position.x, a.position.y) == (x, y)
    ]
    assert len(party) == 8
    assert r.classes[r.tiles[112 * y + x] & 255] == 2
    snapshot("arrived in deep water")
    select(1)
    assert r.world.group_count == 8
    if d.case in ("keep", "alternate"):
        d.run("keyboardStep", 0, instruction_limit=20000000)
        lib.w2c_stepSelectedGroup(ct.byref(r.turn), 0)
        assert all((r.armies[i].position.x, r.armies[i].position.y) == (x, y - 1) for i in party)
        snapshot("the flying party moved on over the sea")
        for round_no, side in ((21, 4), (21, 6), (22, 0), (22, 2)):
            end_turn(round_no, side)
        assert all(r.armies[i].owner == 2 for i in party)
        select(1)
        end_turn(22, 4)
        print(f"{d.version}, {d.case}: all eight survived the next human turn.", flush=True)
        return
    seg, _, ip, _ = ITEM_SEG[d.version]
    d.entries["drop"] = seg - 0x1000, ip
    d.load("drop")
    d.omit("drop", 1)
    d.run("drop", *hero, 9)
    assert lib.w2c_dropHeroItem(ct.byref(r.turn), 5, 9) and r.items[9].location == 0
    compare_hero_records(d, r, combat, "flight item sank")
    if d.case == "fleet":
        r.armies[11].flags |= 0x1000
        r.armies[26].type = next(i for i in range(28) if r.traits[6 * i])
        for i in (11, 26):
            d.cpu.mem_write(d.pool_seg * 16 + d.pool_off + 22 * i, army_bytes(r.armies[i]))
    if d.case in ("shallow", "marked"):
        index = y * 112 + x
        terrain = 3 if d.case == "shallow" else 7
        terrain_id = next(i for i in range(256) if r.classes[i] == terrain)
        r.tiles[index] = (r.tiles[index] & 0x7F00) | terrain_id | (0x8000 if d.case == "marked" else 0)
        d.cpu.mem_write(d.tile_base + index * 2, struct.pack("<H", r.tiles[index]))
        if d.case == "shallow":
            select(1)
            assert all(r.armies[i].owner == 2 for i in party)
            snapshot("shallow water bypassed sinking")
            print(f"{d.version}: class 3 retained the seven unprotected units.", flush=True)
            return
    if d.case == "slot-zero":
        old = bytes(r.armies[0])
        ct.memmove(ct.byref(r.armies[0]), ct.byref(r.armies[11]), len(old))
        ct.memmove(ct.byref(r.armies[11]), old, len(old))
        for i in (0, 11):
            d.cpu.mem_write(d.pool_seg * 16 + d.pool_off + 22 * i, army_bytes(r.armies[i]))
        assert d.run("sinking", -1, -1, instruction_limit=15000000) == 1
        assert lib.w2c_sinkUnsupportedArmies(ct.byref(r.turn), Point(-1, -1)) == 1
        assert r.armies[0].owner == 2 and r.armies[26].owner == 255
        snapshot("whole-map scan preserved slot zero")
        select(0)
        assert r.armies[0].owner == 255
        snapshot("tile scan included slot zero")
        return
    if d.case == "turn":
        for round_no, side in ((21, 4), (21, 6), (22, 0), (22, 2)):
            end_turn(round_no, side)
    else:
        select(0)
    assert not d.word(d.leader) and not r.s.leader
    assert r.world.group_count == d.word(d.groups) == 0
    assert not r.s.multiple and not d.word(d.multiple)
    assert not any(r.s.armies) and bytes(d.cpu.mem_read(d.slots, 32)) == bytes(32)
    lost = [i for i in party if r.armies[i].owner == 255]
    survivors = [i for i in party if r.armies[i].owner == 2]
    assert survivors == ([5, 11, 26] if d.case == "fleet" else [5])
    assert lost == [i for i in (11, 26, 27, 32, 84, 116, 200) if i not in survivors]
    snapshot("non-flying armies sank")
    select(1)
    assert r.world.group_count == len(survivors)
    end_turn(22 if d.case == "turn" else 21, 4)
    print(
        f"{d.version}: {d.case} saved {len(survivors)} and removed {len(lost)} armies before side 4.",
        flush=True,
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("library", "research", "install", "save"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--edition", choices=VERSIONS, action="append")
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    saved = args.save.read_bytes()
    assert (
        hashlib.sha256(saved).hexdigest()
        == "8bbbff56f905335108156dc85fa56318be0c9640462778d7315a59745fc72979"
    )
    lib = ct.CDLL(str(args.library.resolve()))
    types = (args.install / "TERRAIN0/ARMYTYPE.DAT").read_bytes()
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp) / "ROUND.SCN"
        pool = load_parts(saved, path)
        for v in args.edition or VERSIONS:
            directory, digest = VERSIONS[v]
            binary = (
                args.research / "references/local-builds" / directory / "WARLORD2.EXE"
            ).read_bytes()
            assert hashlib.sha256(binary).hexdigest() == digest
            for case in (
                "select",
                "turn",
                "keep",
                "alternate",
                "fleet",
                "shallow",
                "marked",
                "slot-zero",
            ):
                d = HumanDOS(
                    binary, v, args.research / "decompilation" / ("classic-" + v), args.install
                )
                d.case = case
                check(d, lib, path, pool, saved, types, 42, encounter=replay)
