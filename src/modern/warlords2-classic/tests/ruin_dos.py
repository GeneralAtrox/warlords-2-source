"""Exercise the original Classic ruin dispatcher and compare all gameplay state."""

import argparse
import csv
import ctypes as ct
import hashlib
from pathlib import Path
from collections import deque
from unicorn import UC_HOOK_CODE
import struct

from army_movement_dos import Site
from combat_dos import Combat, HeroBattleRecords
from compare_dos import Point, VERSIONS, WORD
from computer_dos import Computer
from gameplay_dos import U8
from overlay_dos import load_overlay
from production_dos import Round, army_bytes
from random_dos import Random, prepare
from turn_dos import Item, PT, TurnDOS


ENTRIES = {"1.02": (0x6536, 0x07AD), "1.02a": (0x64F9, 0x07AD), "1.11": (0x6773, 0x0814)}
KEYBOARD = {"1.02": "17be:0064", "1.02a": "17c0:0064", "1.11": "1800:0068"}
AI_ARRIVAL = {"1.02": "5ad0:15c3", "1.02a": "5a90:15e7", "1.11": "5c85:154f"}


class RuinState(ct.Structure):
    _fields_ = [("contents", ct.POINTER(U8)), ("guards", ct.POINTER(U8)), ("guardian_strength", WORD * 10)]


def item_bytes(item):
    return struct.pack("<20s3b3h", item.name, item.power, item.amount, item.location, item.carrier, item.x, item.y)


def compare(lib, binary, edition, analysis, scenario, unit_types):
    dos = TurnDOS(binary, edition, analysis)
    dos.frames, dos.reply = [], lambda _: 0
    segment, guardian = ENTRIES[edition]
    with (analysis / "calls.tsv").open() as file:
        edges = list(csv.DictReader(file, delimiter="\t"))
    with (analysis / "functions.tsv").open() as file:
        functions = {row["address"]: row for row in csv.DictReader(file, delimiter="\t")}

    def calls(address):
        return [edge for edge in edges if edge["caller"] == address]

    def load(name, address, end_ip=None):
        seg, ip = (int(part, 16) for part in address.split(":"))
        dos.entries[name] = seg - 0x1000, ip
        if functions[address]["section"] == "overlay":
            load_overlay(dos, binary, analysis, name, end_ip=end_ip)

    ruin = f"{segment:04x}:01ab"
    load("siteSearch", f"{segment:04x}:0000", 0x1AB)
    load("humanKey", KEYBOARD[edition])
    load("aiArrival", AI_ARRIVAL[edition], 0x182F if edition == "1.02a" else None)
    scout = calls(AI_ARRIVAL[edition])[2]["callee"]
    load("scoutArrival", scout)
    scout_setup = calls(scout)[0]["callee"]
    load("scoutSetup", scout_setup)
    setup_call = calls(scout_setup)[-1]
    setup_segment, setup_ip = (int(part, 16) for part in setup_call["call_site"].split(":"))
    setup_pc = (setup_segment - 0x1000) * 16 + setup_ip
    assert dos.cpu.mem_read(setup_pc, 1) == b"\x9a"
    # This fixture gives the recruited allies one movement point. Keep the
    # original scout invocation and order setup and omit the display callback.
    dos.cpu.mem_write(setup_pc, b"\x90" * 5)
    load("ruin", ruin)
    load("guardian", f"{segment:04x}:{guardian:04x}")
    rng_state = prepare(dos, binary, analysis)
    ruin_calls = calls(ruin)
    later = edition == "1.11"
    real = ((0, 1, 8, 18, 19, 20, 21, 22, 23, 34, 35, 36, 37, 42, 51, 52, 53)
            if later else (0, 1, 8, 17, 18, 19, 20, 21, 22, 33, 34, 35, 36, 41, 50, 51, 52))
    real_targets = {ruin_calls[i]["callee"] for i in real}
    # Stub presentation only. Repeat calls to the same mechanic still execute original code.
    for edge in ruin_calls:
        target = edge["callee"]
        if target in real_targets:
            continue
        pc = (segment - 0x1000) * 16 + int(edge["call_site"][5:], 16)
        opcode = bytes(dos.cpu.mem_read(pc, 1))[0]
        if opcode == 0xE8:
            assert dos.cpu.mem_read(pc - 1, 1) == b"\x0e", (edition, edge)
            dos.cpu.mem_write(pc - 1, b"\x90" * 4)
        else:
            assert opcode == 0x9A, (edition, edge, opcode)
            dos.cpu.mem_write(pc, b"\x90" * 5)
    for i, name in ((8, "experience"), (19 if later else 18, "history"), (21 if later else 20, "dropItems"),
                    (22 if later else 21, "release"), (34 if later else 33, "armyIndex"),
                    (51 if later else 50, "createAlly"), (52 if later else 51, "markAlly")):
        load(name, ruin_calls[i]["callee"])
    drop_calls = calls(ruin_calls[21 if later else 20]["callee"])
    load("standardVectors", drop_calls[2]["callee"])
    ally_calls = calls(ruin_calls[51 if later else 50]["callee"])
    for i, name in ((0, "typeLookup"), (1, "tileArmies"), (4, "allocate")):
        load(name, ally_calls[i]["callee"])
    inventory = dos.entries["originalInventory"]
    assert (inventory[0] + 0x1000, inventory[1]) == tuple(int(p, 16) for p in
            calls(f"{segment:04x}:{guardian:04x}")[0]["callee"].split(":"))
    search_pc = dos.location("siteSearch")
    hero_pointer = dos.ds * 16 + dos.word(search_pc + 0x9E)
    # Keep the DOS unit table scan and far copy. Provide the locked file buffer.
    lookup = dos.location("typeLookup")
    for at in (3, 0x42):
        assert dos.cpu.mem_read(lookup + at, 2) == b"\x0e\xe8"
        dos.cpu.mem_write(lookup + at, b"\x90" * 4)
    dos.cpu.mem_write(dos.ds * 16 + dos.word(lookup + 0x12), struct.pack("<HH", 0, 0xD400))
    cases = (
        # Type, guardian, richness, hero strength, tile army count, move points, expected result, AI.
        (0, 0, 0, 5, 1, 8, 1, 0), (2, 0, 0, 5, 1, 8, 2, 0), (2, 0, 0, 5, 1, 1, 2, 1),
        (4, 0, 0, 5, 1, 8, 3, 0), (4, 0, 1, 5, 1, 8, 3, 0),
        (4, 8, 1, 9, 2, 8, 3, 0), (4, 8, 0, 1, 2, 8, 5, 0), (2, 8, 0, 1, 1, 8, 5, 0),
        (5, 19, 0, 5, 1, 8, 4, 0), (5, 19, 1, 5, 8, 8, 4, 0),
        (2, 0, 0, 5, 1, 0, 0, 0), (2, 0, 0, 5, 1, 8, 0, 0),
        (4, 8, 1, 9, 2, 8, 3, 1), (2, 8, 0, 1, 2, 8, 5, 1),
        (5, 19, 1, 5, 2, 8, 4, 1),
        (5, 19, 1, 5, 2, 8, 4, 1),
    )
    trace = deque(maxlen=20)
    dos.cpu.hook_add(UC_HOOK_CODE, lambda _, pc, *_args: trace.append(hex(pc)))
    for case, (kind, guard, rich, strength, count, moves, expected, computer) in enumerate(cases):
        r = Round(dos, scenario, "shipped")
        side, p = 2, Point(30, 24)
        hidden = case == len(cases) - 1
        type_data = bytearray(unit_types)
        if hidden:
            unit = next(offset for offset in range(0, len(type_data), 62)
                        if struct.unpack_from("<h", type_data, offset)[0] == guard)
            type_data[unit + 28] = 1
            r.traits[6 * guard + 4] = 1
            r.turn.levels[side] = 1
        traits_address = 16 * dos.ds + dos.word(dos.location("bestProductionFor") + 0xFA)
        dos.cpu.mem_write(traits_address, bytes(r.traits))
        dos.cpu.mem_write(0xD4000, bytes(type_data))
        index = p.y * 112 + p.x
        # The original ally routine consults the exact same installed unit table.
        types = (U8 * len(type_data)).from_buffer_copy(type_data)
        rng, ai, combat, heroes = Random(1), Computer(), Combat(), HeroBattleRecords()
        ai.rng, ai.records = ct.pointer(rng), types
        ai.combat, r.turn.computer = ct.addressof(combat), ct.addressof(ai)
        combat.heroes = ct.pointer(heroes)
        heroes.name[4].value, heroes.active[4], heroes.advancement[4] = b"Ruin Hero", 1, 12
        dos.cpu.mem_write(dos.map_data + 0x223 + 4 * 20, bytes(heroes.name[4]))
        dos.cpu.mem_write(dos.map_data + 0x543, bytes(heroes.active))
        dos.cpu.mem_write(dos.map_data + 0x5E3, bytes(heroes.advancement))
        dos.cpu.mem_write(dos.map_data + 0x13E3, bytes(heroes.history))
        dos.cpu.mem_write(dos.map_data + 0x1163, bytes(combat.losses))
        dos.cpu.mem_write(rng_state, bytes(rng))
        r.rules.computer_turn = dos.computer_turn = computer
        r.rules.hidden_map = hidden
        site = Site(p, kind, rich, 0xFF)
        site_array = (Site * 1)(site)
        contents, guards = (U8 * 1)(9), (U8 * 1)(guard)
        r.world.sites, r.world.site_count = site_array, 1
        ruins = RuinState(contents, guards)
        r.turn.ruins = ct.addressof(ruins)
        ruins.guardian_strength[8] = 24 if expected == 5 else 3
        r.write_word(0x1007 + 16, ruins.guardian_strength[8])
        raw = struct.pack("<hh20s3BHH", p.x, p.y, b"Test Ruin", kind, contents[0], guard, rich, 0xFF)
        dos.cpu.mem_write(dos.map_data + 0x80F, b"\x01\x00" + raw)
        r.tiles[index] = 0x1209 | (0x4000 if case == 11 else 0)
        r.classes[9] = 11
        dos.cpu.mem_write(dos.tile_base + 2 * index, struct.pack("<H", r.tiles[index]))
        dos.cpu.mem_write(dos.class_base + 9, bytes((11,)))
        items = (Item * 22)()
        items[side].name, items[side].location, items[side].carrier = b"Standard", 3, 0
        items[8].name, items[8].location, items[8].power, items[8].amount = b"Sword", 3, 1, 2
        items[9].name, items[9].location = b"Treasure", 2
        r.turn.economy.items = items
        dos.cpu.mem_write(dos.map_data + 0xCE9, b"".join(map(item_bytes, items)))
        army_base = 16 * dos.pool_seg + dos.pool_off
        r.world.army_count, r.world.group_count, r.s.multiple = count, count, count > 1
        r.write_word(0x181, count)
        slots = bytearray(32)
        for i, army in enumerate(r.armies[:count]):
            army.position, army.owner, army.points = p, side, moves
            army.type, army.strength, army.experience = (28, strength, 4) if i == 0 else (3, 4, 0)
            army.flags = 64 if computer else 0
            dos.cpu.mem_write(army_base + 22 * i, army_bytes(army))
            r.s.armies[i] = ct.pointer(army)
            struct.pack_into("<HH", slots, 4 * i, dos.pool_off + 22 * i, dos.pool_seg)
        r.s.leader = ct.pointer(r.armies[0])
        r.turn.selected_hero = ct.addressof(r.armies[0])
        dos.cpu.mem_write(dos.leader, bytes(slots[:4]))
        dos.cpu.mem_write(hero_pointer, bytes(slots[:4]))
        dos.cpu.mem_write(dos.slots, bytes(slots))
        dos.cpu.mem_write(dos.multiple, struct.pack("<h", r.s.multiple))
        dos.cpu.mem_write(dos.groups, struct.pack("<h", count))
        r.write_word(0x124, hidden)
        reward = WORD()
        assert lib.w2c_selectedRuin(ct.byref(r.turn)) == (0 if expected else -1)
        try:
            if computer:
                dos.run("aiArrival", 0, 0, instruction_limit=2000000)
            else:
                dos.run("humanKey", ord("z"), 0, instruction_limit=2000000)
        except Exception:
            print(edition, case, list(trace), flush=True)
            raise
        resolve = lib.w2c_visitRuinAfterMarch if computer else lib.w2c_searchRuin
        result = resolve(ct.byref(r.turn), ct.byref(reward))
        assert result == expected, (edition, case, result)
        assert dos.cpu.mem_read(rng_state, 4) == bytes(rng), (edition, case, "RNG")
        assert dos.cpu.mem_read(dos.map_data + 0x811 + 24, 3) == bytes((site_array[0].type, contents[0], guards[0]))
        assert dos.cpu.mem_read(dos.map_data + 0xCE9, 29 * len(items)) == b"".join(map(item_bytes, items))
        assert dos.cpu.mem_read(dos.map_data + 0x543, 80) == bytes(heroes.active)
        assert dos.cpu.mem_read(dos.map_data + 0x5E3, 40) == bytes(heroes.advancement)
        assert dos.cpu.mem_read(dos.map_data + 0x1163, 640) == bytes(combat.losses)
        assert dos.cpu.mem_read(dos.map_data + 0x13E3, 344) == bytes(heroes.history)
        r.check((edition, case))
        if expected in (2, 3, 4):
            assert lib.w2c_searchRuin(ct.byref(r.turn), ct.byref(reward)) == 0
    print(edition, len(cases), "original ruin outcomes matched", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("library", "research", "scenario", "unit_types"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    lib = ct.CDLL(str(args.library.resolve()))
    lib.w2c_selectedRuin.argtypes, lib.w2c_selectedRuin.restype = [PT], WORD
    lib.w2c_searchRuin.argtypes, lib.w2c_searchRuin.restype = [PT, ct.POINTER(WORD)], ct.c_int
    lib.w2c_visitRuinAfterMarch.argtypes = [PT, ct.POINTER(WORD)]
    lib.w2c_visitRuinAfterMarch.restype = ct.c_int
    for edition, (directory, digest) in VERSIONS.items():
        binary = (args.research / "references/local-builds" / directory / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(binary).hexdigest() == digest
        compare(lib, binary, edition, args.research / "decompilation" / f"classic-{edition}", args.scenario,
                args.unit_types.read_bytes())
