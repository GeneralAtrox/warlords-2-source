"""Exercise temple entry, confirmation, and unit blessings in the original Classic games."""

import argparse
import csv
import ctypes as ct
import hashlib
from pathlib import Path
import struct

from unicorn import UC_HOOK_CODE

from army_movement_dos import Site
from army_orders_dos import ArmyPtr
from combat_dos import Combat, HeroBattleRecords
from compare_dos import Point, VERSIONS, WORD
from computer_dos import Computer
from overlay_dos import load_overlay
from production_dos import Round, army_bytes
from turn_dos import PT, TurnDOS


ENTRIES = {
    "1.02": (0x6536, 0x08A1, 0x4976),
    "1.02a": (0x64F9, 0x08A1, 0x4934),
    "1.11": (0x6773, 0x0908, 0x4AD2),
}


def compare(lib, binary, edition, analysis, scenario):
    dos = TurnDOS(binary, edition, analysis)
    search, bless, dialog = ENTRIES[edition]
    for name, segment, ip, end in (("siteSearch", search, 0, 0x1AB), ("bless", search, bless, None),
                                   ("confirm", dialog, 0x132, None)):
        dos.entries[name] = segment - 0x1000, ip
        load_overlay(dos, binary, analysis, name, end_ip=end)

    with (analysis / "calls.tsv").open() as f:
        edges = list(csv.DictReader(f, delimiter="\t"))

    def call_sites(segment, ip):
        return [16 * (segment - 0x1000) + int(edge["call_site"][5:], 16)
                for edge in edges if edge["caller"] == f"{segment:04x}:{ip:04x}"]

    search_pc = dos.location("siteSearch")
    bless_pc = dos.location("bless")
    bless_calls = call_sites(search, bless)
    # Keep the actual strength and experience helpers and return the normal human-side query.
    assert len(bless_calls) == 12
    exp_call = [edge for edge in edges if edge["caller"] == f"{search:04x}:{bless:04x}"][4]
    exp_seg, exp_ip = (int(value, 16) for value in exp_call["callee"].split(":"))
    dos.entries["blessingExperience"] = exp_seg - 0x1000, exp_ip
    load_overlay(dos, binary, analysis, "blessingExperience")
    current_player = dos.far_target(bless_calls[9])
    assert current_player == dos.far_target(search_pc + 0x183) == dos.computer
    dos.computer_turn = 0

    visits = []
    def record(_, address, *_args):
        visits.append(address)

    # Replace modal rendering with a trace, preserving the later confirmation callback.
    show_dialog = search_pc + 0x18F
    for pc in (show_dialog, bless_pc):
        dos.cpu.hook_add(UC_HOOK_CODE, record, begin=pc, end=pc)
    for pc in [show_dialog, *bless_calls[5:9], *bless_calls[10:], *call_sites(dialog, 0x132)[2:]]:
        assert dos.cpu.mem_read(pc, 1) == b"\x9a"
        dos.cpu.mem_write(pc, b"\x90" * 5)

    selection_hero = dos.ds * 16 + dos.word(search_pc + 0x9E)
    assert dos.cpu.mem_read(search_pc + 0x9B, 3) == b"\x66\x83\x3e"
    assert dos.ds * 16 + dos.word(search_pc + 0x0B) == dos.leader
    cases = (
        (0, False, False, 9, 11, True, 1),  # Single army can enter without a hero.
        (0, True, True, 9, 11, True, 2),   # Hero receives experience and capped strength.
        (2, True, True, 9, 11, True, 2),   # The third selected army has this temple's flag.
        (3, True, True, 9, 11, True, 3),   # The ruin between temples does not take a flag.
        (5, True, True, 9, 11, True, 3),   # Fourth temple uses bit 0x10.
        (6, True, True, 9, 11, True, 0),   # No fifth blessing flag.
        (0, True, True, 1, 11, True, 2),   # One movement point remains sufficient.
        (0, True, True, 0, 11, False, 0),  # Exhausted army cannot enter.
        (0, True, True, 9, 7, False, 0),   # Temple record on ordinary terrain.
        (1, False, False, 9, 11, False, 0), # Ordinary ruin without a hero.
        (7, False, False, 9, 11, False, 0), # Site terrain without a corresponding record.
        (0, True, True, 9, 11, False, 0),  # Explored/fortified flag blocks a hero's entry.
        (0, False, False, 9, 11, True, 1), # The ordinary army bypasses that flag.
    )
    for number, (site, hero, group, points, terrain, allowed, expected) in enumerate(cases):
        r = Round(dos, scenario, "shipped")
        combat, heroes, ai = Combat(), HeroBattleRecords(), Computer()
        combat.heroes = ct.pointer(heroes)
        ai.combat, r.turn.computer = ct.addressof(combat), ct.addressof(ai)
        heroes.advancement[4] = (59 << 2) | 2
        dos.cpu.mem_write(dos.map_data + 0x5E3, bytes(heroes.advancement))
        sites = (Site * 7)()
        raw_sites = bytearray(31 * len(sites))
        for i, item in enumerate(sites):
            item.position, item.type = Point(30 + i, 24), 2 if i in (1, 4) else 1
            struct.pack_into("<2h20xB", raw_sites, 31 * i, item.position.x, item.position.y, item.type)
        r.world.sites, r.world.site_count = sites, len(sites)
        dos.cpu.mem_write(dos.map_data + 0x80F, struct.pack("<h", len(sites)) + raw_sites)

        tile = (30 + site, 24)
        index = tile[1] * 112 + tile[0]
        r.tiles[index] = 9 | (0x4000 if number >= len(cases) - 2 else 0)
        r.classes[9] = terrain
        dos.cpu.mem_write(dos.tile_base + 2 * index, struct.pack("<H", r.tiles[index]))
        dos.cpu.mem_write(dos.class_base + 9, bytes((terrain,)))
        army_base = 16 * dos.pool_seg + dos.pool_off
        for i in range(3):
            army = r.armies[i]
            army.position, army.type, army.owner = Point(*tile), 28 if hero and i == 0 else 3, 2
            army.points, army.strength, army.experience = points, 9 if i == 0 else 4, 4
            army.flags = (4 if site == 2 else 2) if i == 2 else 0
            dos.cpu.mem_write(army_base + 22 * i, army_bytes(army))
        r.world.army_count = 3
        r.write_word(0x181, 3)
        r.s.leader = ct.pointer(r.armies[0])
        r.s.multiple = group
        slots = bytearray(32)
        for slot, i in ((0, 0), (3, 1), (7, 2)):
            r.s.armies[slot] = ct.pointer(r.armies[i])
            struct.pack_into("<HH", slots, slot * 4, dos.pool_off + 22 * i, dos.pool_seg)
        r.turn.selected_hero = ct.addressof(r.armies[0]) if hero else None
        dos.cpu.mem_write(dos.leader, bytes(slots[:4]))
        dos.cpu.mem_write(selection_hero, bytes(slots[:4]) if hero else bytes(4))
        dos.cpu.mem_write(dos.slots, bytes(slots))
        dos.cpu.mem_write(dos.multiple, struct.pack("<h", group))

        assert lib.w2c_selectedTemple(ct.byref(r.turn)) == (site if allowed else -1), (edition, number)
        for attempt in range(2):
            visits.clear()
            dos.run("siteSearch")
            assert visits == ([show_dialog if hero else bless_pc] if allowed else []), (edition, number, visits)
            if allowed and hero:
                dos.run("confirm")
                assert visits[-1] == bless_pc
            if allowed:
                assert lib.w2c_blessArmiesAtTemple(ct.byref(r.turn), site) == (expected if attempt == 0 else 0), (edition, number)
            r.check((edition, number, attempt))
            assert dos.cpu.mem_read(dos.map_data + 0x5E3, 40) == bytes(heroes.advancement)
    print(edition, len(cases) * 2, "original temple entries and blessings matched")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for argument in ("library", "research", "scenario"):
        parser.add_argument(argument, type=Path)
    args = parser.parse_args()
    lib = ct.CDLL(str(args.library.resolve()))
    lib.w2c_selectedTemple.argtypes, lib.w2c_selectedTemple.restype = [PT], WORD
    lib.w2c_blessArmiesAtTemple.argtypes, lib.w2c_blessArmiesAtTemple.restype = [PT, WORD], WORD
    for edition, (directory, digest) in VERSIONS.items():
        binary = (args.research / "references/local-builds" / directory / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(binary).hexdigest() == digest
        compare(lib, binary, edition, args.research / "decompilation" / f"classic-{edition}", args.scenario)
