"""Execute the Classic move-all and skip commands on the six existing WC97 army orders."""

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
from human_combat_dos import HumanDOS
from play_dos import load_parts


def compare_fog(d, lib, r):
    before = bytes(r.overlay)
    old_hidden = r.rules.hidden_map
    r.rules.hidden_map = 1
    r.write_word(0x124, 1)
    x, y = r.s.viewport.x + 4, r.s.viewport.y + 4
    cell = y * 112 + x
    directions = (-112, -111, 1, 113, 112, 111, -1, -113)

    def set_seen(index, seen):
        r.overlay[index] = (r.overlay[index] & ~32) | (32 if seen else 0)
        d.cpu.mem_write(d.visible + index, bytes((r.overlay[index],)))

    def compare(x, y, visible):
        assert d.run("queryVisibility", 1, x, y) == visible, (x, y, visible, d.version)
        assert lib.w2c_humanRouteTileVisible(ct.byref(r.turn), Point(x, y)) == visible

    set_seen(cell, False)
    for mask in range(256):
        for i, offset in enumerate(directions):
            set_seen(cell + offset, not mask & (1 << i))
        d.run("refreshFog", x, y)
        compare(x, y, int(mask != 255))
    set_seen(cell, True)
    d.run("refreshFog", x, y)
    compare(x, y, 1)
    x = x - 5 if x >= 5 else x + 5
    for seen in (False, True):
        set_seen(y * 112 + x, seen)
        compare(x, y, int(seen))
    r.overlay[:] = before
    d.cpu.mem_write(d.visible, before)
    d.run("refreshFog", -1, -1)
    r.rules.hidden_map = old_hidden
    r.write_word(0x124, old_hidden)


def change_destination(d, lib, r, snapshot):
    d.alias("queryVisibility", "setSelectedArmyDestination", 1)
    seg, ip = d.entries["queryVisibility"]
    # The original switch has four disjoint ranges up to the next routine.
    d.load("queryVisibility", ip + 0x15D)
    d.entries["refreshFog"] = seg, ip - 0x237
    d.load("refreshFog")
    for i in (2, 5, 8, 9):
        d.omit("setSelectedArmyDestination", i)
    target = {"new-route": (49, 49), "long-route": (60, 49), "unreachable": (68, 49)}[d.action]
    for tile in ((46, 49), target):
        d.mouse_input = (400 + 2 * tile[0], 30 + 2 * tile[1])
        d.visible_input, d.calls = 0, []
        d.run("setSelectedArmyDestination", 0, 1, instruction_limit=15000000)
        assert ("tile", *tile) in d.calls
        assert lib.w2c_humanRouteTileVisible(ct.byref(r.turn), Point(*tile))
        accepted = lib.w2c_orderSelectedArmyToTile(ct.byref(r.s), Point(*tile), 1)
        assert bool(accepted) == (tile == (46, 49) or d.action != "unreachable")
        expected = (-1, -1) if tile == (46, 49) else tile
        assert all(
            (r.armies[i].destination.x, r.armies[i].destination.y) == expected for i in (47, 77, 122)
        )
        snapshot("cleared and reassigned the group")
    if d.action != "unreachable":
        assert (r.s.preview.endpoint.x, r.s.preview.endpoint.y) == target
        assert (r.s.preview.count, r.s.preview.affordable) == (d.word(d.count), d.word(d.affordable))
        assert bytes(r.s.preview.points)[: 4 * r.s.preview.count] == d.cpu.mem_read(
            d.coordinates, 4 * r.s.preview.count
        )
    if d.action == "new-route":
        compare_fog(d, lib, r)
    return target


def replay(d, lib, r, world, combat, snapshot, end_turn):
    prepare_selection(d)
    seg, ip = d.entries["keyboardStep"]
    d.entries["moveAll"] = seg, ip + 165
    # The keyboard and move-all handlers are resident DOS instructions.
    d.alias("findUnvisited", "moveAll", 3)
    d.load("findUnvisited")
    d.alias("selectionPanel", "moveAll", 1)
    d.load("selectionPanel")
    # Preserve the panel's armies-at-tile query, original sorting and solo
    # selection writes. Calls 6 and 15 are Borland far-argument copies
    # which adjust SP when a portrait is displayed. Omit only drawing effects.
    for i in range(2, len(d.edges_from("selectionPanel"))):
        if i not in (6, 15):
            d.omit("selectionPanel", i)
    d.omit("moveAll", 4)
    if not d.resumed:
        end_turn(21, 4)
    selected = d.entries["defendSelected"]
    d.entries["skipGroup"] = selected[0], selected[1] - 19
    d.load("skipGroup")
    d.omit("skipGroup", 0)
    d.alias("markDone", "issueMove", 3)
    d.load("markDone")
    d.omit("markDone", 0)
    for i, target in ((1, "markDone"), (2, "nextArmy")):
        site = d.site("skipGroup", i)
        source_seg = d.entries["skipGroup"][0]
        raw = bytes(d.cpu.mem_read(site - 1, 4))
        assert raw[:2] == b"\x0e\xe8"
        dest = (site - source_seg * 16 + 3 + struct.unpack("<h", raw[2:])[0]) & 65535
        assert (source_seg, dest) == d.entries[target]

    if d.action != "all":
        d.run("selectHuman", d.pool_off + 22 * 47, d.pool_seg, instruction_limit=15000000)
        lib.w2c_selectArmyGroup(ct.byref(r.turn), ct.byref(r.armies[47]))
        assert r.world.group_count == d.word(d.groups) == 3
        if d.action == "skip-first":
            r.s.preview.count = 9
            d.cpu.mem_write(d.count, struct.pack("<h", 9))
            d.run("skipGroup", instruction_limit=15000000)
            lib.w2c_skipArmyGroup(ct.byref(r.turn))
            assert all(r.armies[i].flags & 0x40 for i in (47, 77, 122))
            assert r.s.preview.count == d.word(d.count) == 0
        snapshot("selected or skipped the existing three-dwarf order")
    before = [
        (i, a.destination.x, a.destination.y)
        for i, a in enumerate(r.armies[: r.world.army_count])
        if a.owner == 4 and a.position.x >= 0 and a.destination.x >= 0
    ]
    assert before == [
        (47, 47, 49),
        (62, 37, 39),
        (77, 47, 49),
        (95, 90, 39),
        (115, 36, 39),
        (122, 47, 49),
    ]
    assigned = d.action in ("new-route", "long-route", "unreachable")
    if assigned:
        target = change_destination(d, lib, r, snapshot)
        before = [(i, target[0] if i in (47, 77, 122) else x, y) for i, x, y in before]
    order_calls = []

    def entered(cpu, pc, size, data):
        order_calls.append((d.word(d.leader) - d.pool_off) // 22)

    addr = d.location("issueMove")
    d.cpu.hook_add(UC_HOOK_CODE, entered, begin=addr, end=addr)
    d.run("moveAll", instruction_limit=40000000)
    lib.w2c_moveAssignedGroups(ct.byref(r.turn))
    snapshot("six existing army orders")
    expected = [115, 122, 62, 95] if d.resumed else [122, 62, 115, 95]
    if d.action == "leader-first" or assigned:
        expected = [122, 115, 95, 62] if d.resumed else [122, 62, 115, 95]
    elif d.action == "skip-first":
        expected = [115, 95, 62]
    if d.action in ("long-route", "unreachable"):
        assert order_calls[0] == 122 and sorted(order_calls) == [62, 95, 115, 122], order_calls
    else:
        assert order_calls == expected, (d.version, d.action, order_calls, expected)
    for i, x, y in before:
        a = r.armies[i]
        skipped = i in (47, 77, 122) and d.action == "skip-first"
        deferred = i in (47, 77, 122) and d.action in ("long-route", "unreachable")
        pos = (59, 49) if d.action == "long-route" else (46, 49)
        assert (a.position.x, a.position.y) == (pos if deferred or skipped else (x, y))
        assert (a.destination.x, a.destination.y) == (
            (x, y) if deferred or skipped or i in (47, 77) else (-1, -1)
        )
    calls = len(order_calls)
    d.run("moveAll", instruction_limit=9000000)
    lib.w2c_moveAssignedGroups(ct.byref(r.turn))
    assert len(order_calls) == calls
    snapshot("no remaining destinations")
    for command in ("nextArmy", "skipGroup"):
        d.run(command, instruction_limit=14000000)
        if command == "nextArmy":
            lib.w2c_selectNextArmy(ct.byref(r.turn))
        else:
            lib.w2c_skipArmyGroup(ct.byref(r.turn))
        snapshot(command)
        selected = (ct.addressof(r.s.leader.contents) - ct.addressof(r.armies)) // ct.sizeof(
            r.armies[0]
        )
        assert d.word(d.leader) == d.pool_off + 22 * selected
    end_turn(20 if d.resumed else 21, 6)
    if d.action in ("skip-first", "long-route", "unreachable"):
        round_no = 21 if d.resumed else 22
        for side in (0, 2, 4):
            end_turn(round_no, side)
        assert not any(r.armies[i].flags & 0x40 for i in (47, 77, 122))
        d.run("moveAll", instruction_limit=40000000)
        lib.w2c_moveAssignedGroups(ct.byref(r.turn))
        end = {"skip-first": (47, 49), "long-route": (60, 49), "unreachable": (46, 49)}[d.action]
        assert all((r.armies[i].position.x, r.armies[i].position.y) == end for i in (47, 77, 122))
        snapshot("destination resumed next round")
        end_turn(round_no, 6)
    print(
        f"{d.version} round {20 if d.resumed else 21}, {d.action}: saved orders and handoff matched.",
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
            for resumed, action in (
                (True, "long-route"),
                (True, "unreachable"),
                (True, "new-route"),
                (True, "all"),
                (False, "all"),
                (True, "leader-first"),
                (True, "skip-first"),
            ):
                d = HumanDOS(
                    binary, v, args.research / "decompilation" / ("classic-" + v), args.install
                )
                d.resumed, d.action = resumed, action
                check(
                    d,
                    lib,
                    path,
                    pool,
                    saved,
                    types,
                    1,
                    encounter=replay,
                    initial_turns=() if resumed else ((20, 6), (21, 0), (21, 2)),
                )
