"""Compare the original Classic search phase for armies with outstanding scouting orders."""

import argparse
import ctypes as ct
import hashlib
from pathlib import Path
from collections import deque
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_SP
import struct

from army_movement_dos import Event, Site
from combat_dos import Combat, HeroBattleRecords
from compare_dos import Cache, Move, Point, STACK, VERSIONS, WORD
from computer_dos import Computer, ComputerDOS
from gameplay_dos import CELLS, U8
from new_world_dos import NewWorld
from overlay_dos import load_overlay
from production_dos import Round, army_bytes
from random_dos import Random, prepare
from turn_dos import Item, PT


PHASE = {"1.02": "5ad0:0284", "1.02a": "5a90:0291", "1.11": "5c85:0284"}
ESTIMATE = {"1.02": "623c:15c5", "1.02a": "61ff:15cc", "1.11": "6470:15cc"}
ARBITRATION = {"1.02": "6087:1348", "1.02a": "604a:1348", "1.11": "628c:15d8"}


def restore_scout_temple(dos, worker):
    dos.alias("scoutSite", worker, 2)
    dos.alias("visitScoutSite", "scoutSite", 6)
    dos.alias("scoutHeroSite", "scoutSite", 5)
    dos.alias("scoutBlessing", "visitScoutSite", 1)
    dos.alias("scoutBlessingExperience", "scoutBlessing", 4)
    dos.alias("scoutSiteAt", "scoutSite", 0)
    dos.alias("scoutTempleMask", "scoutSite", 1)
    dos.alias("scoutTempleIndex", "scoutTempleMask", 0)
    for name in ("scoutSite", "scoutSiteAt", "scoutTempleMask", "scoutTempleIndex", "scoutBlessing",
                 "scoutBlessingExperience"):
        dos.load(name)
    dos.load("scoutHeroSite", 0x182F if dos.version == "1.02a" else None)
    dos.load("visitScoutSite", 0x1AB)
    for index in (5, 6, 7, 8, 10, 11):
        dos.omit("scoutBlessing", index)


def compare(lib, binary, edition, analysis, install):
    dos = ComputerDOS(binary, edition, analysis, install)
    seg, offset = (int(part, 16) for part in PHASE[edition].split(":"))
    dos.entries["searchPhase"] = seg - 0x1000, offset
    dos.alias("scout", "searchPhase", 0)
    dos.alias("selectScout", "scout", 0)
    dos.alias("worker", "scout", 1)
    dos.alias("scanScout", "worker", 0)
    dos.alias("moveScout", "worker", 3)
    dos.alias("hiddenCities", "worker", 4)
    dos.alias("cityScout", "scanScout", 2)
    dos.alias("siteScout", "scanScout", 3)
    dos.alias("selectForMove", "moveScout", 0)
    dos.alias("revealScout", "placeStackAtStep", 8)
    dos.alias("pickupScout", "marchComputerStack", 0)
    for name in ("searchPhase", "scout", "selectScout", "worker", "scanScout", "moveScout", "hiddenCities",
                 "cityScout", "siteScout", "selectForMove", "revealScout", "pickupScout", "visibleNearArmy", "heroFlightItems"):
        dos.load(name)
    restore_scout_temple(dos, "worker")
    # Remove presentation after the original selection and march, while keeping state and RNG paths.
    for idx in range(4, len(dos.edges_from("selectForMove"))):
        dos.omit("selectForMove", idx)
    march_calls = len(dos.edges_from("marchComputerStack"))
    dos.alias("markScoutMoved", "marchComputerStack", march_calls - 2)
    dos.load("markScoutMoved")
    dos.omit("markScoutMoved", 0)
    dos.omit("marchComputerStack", march_calls - 1)
    rng_state = prepare(dos, binary, analysis)
    scenario = install / "ERYTHEA/ERYTHEA.SCN"
    side = 2
    trace = deque(maxlen=20)
    dos.cpu.hook_add(UC_HOOK_CODE, lambda _, pc, *_args: trace.append(hex(pc)))
    for case in range(10):
        r = Round(dos, scenario, "shipped")
        ai, rng = Computer(), Random(77 + case)
        ai.rng, r.turn.computer = ct.pointer(rng), ct.addressof(ai)
        r.rules.hidden_map = r.rules.computer_turn = r.turn.levels[side] = r.world.player_level = 1
        r.rules.edition = {"1.02": 0, "1.02a": 2, "1.11": 1}[edition]
        world_map = NewWorld()
        overlay = (U8 * CELLS)()
        world_map.overlay, r.turn.world_map = overlay, ct.addressof(world_map)
        r.rules.visibility = overlay
        r.turn.economy.items = (Item * 22)()
        dos.cpu.mem_write(dos.map_data + 0xCE9, bytes(29 * 22))
        flight = (U8 * 29)()
        flight[19] = r.traits[6 * 19] = 1
        flight[28] = r.traits[6 * 28] = 0
        r.world.flight = flight
        r.rules.city_count = 1
        r.write_word(0x157B, 1)
        r.cities[0].position, r.cities[0].owner = Point(24, 30), side
        dos.cpu.mem_write(dos.map_data + 0x157D, struct.pack("<hh17xB", 24, 30, side))
        ai.player[side].role[0] = 7 if case % 2 == 0 else 4
        r.turn.round = 4
        r.classes[7], r.classes[9] = 7, 11
        r.tiles[:] = (0x0F07,) * CELLS
        count = 12 if case < 2 else 1
        r.world.army_count = count
        r.write_word(0x181, count)
        r.write_word(0x124, 1)
        r.write_word(0x135, r.turn.round)
        r.write_word(0xD0 + side * 2, 1)
        r.write_word(0x80F, 0)
        for i, army in enumerate(r.armies[:count]):
            army.type, army.owner = (28 if i == 11 else 19), side
            army.position = Point(30, 30) if case >= 2 else Point(30 + i, 30)
            army.destination = Point(-1, -1)
            army.flags, army.points, army.base_movement = 0x21, (1 if case < 2 else 5 + case), 16
            army.orders, army.vector, army.arrival, army.reserved = 4, 1, 0, 0
            army.home_city, army.experience, army.strength = 0, 0, 5 if i > 2 else 3
            r.tiles[army.position.y * 112 + army.position.x] = 0x1207
            overlay[army.position.y * 112 + army.position.x] = 32
        if case >= 4:
            x = 33 if case in (5, 9) else 32
            r.world.sites = (Site * 1)(Site(Point(x, 30), 1))
            r.world.site_count = 1
            r.armies[0].points = 2 if case in (5, 6, 9) else 3
            if case == 6:
                r.armies[0].flags |= 2
            r.tiles[30 * 112 + x] = 0x0F09
            overlay[30 * 112 + x] = 32
            dos.cpu.mem_write(dos.map_data + 0x80F, struct.pack("<hhh20xB", 1, x, 30, 1))
        if case in (7, 8):
            combat, heroes = Combat(), HeroBattleRecords()
            combat.heroes, ai.combat = ct.pointer(heroes), ct.addressof(combat)
            r.armies[0].type = 28
            ai.player[side].role[0] = 4
            r.write_word(0x11E, 0)
            dos.cpu.mem_write(dos.map_data + 0x5E3, bytes(heroes.advancement))
            if case == 8:
                r.tiles[30 * 112 + x] |= 0x4000
        r.strength[side * 29 + 19], r.strength[side * 29 + 28] = 5, 9
        landscape, weights = (U8 * CELLS)(*([17] * CELLS)), (WORD * CELLS)()
        if case == 9:
            flight[19] = r.traits[6 * 19] = 0
            r.classes[8] = 3
            r.tiles[30 * 112 + 32] = 0x0F08
            landscape[:] = bytes(CELLS)
            for column in range(30, 34):
                landscape[column * 156 + 30] = 17
            landscape[32 * 156 + 30] = 25
        costs, cache, move = (WORD * 12)(*([1] * 12)), Cache(), Move()
        r.sys.cache, r.sys.terrain, r.sys.weights, r.sys.map.cost = ct.pointer(cache), landscape, weights, costs
        r.sys.ready = 1
        dos.memory(cache, move, 1, None, landscape, weights)
        r.write_word(0x157B, 1)
        r.write_word(0x124, 1)
        dos.cpu.mem_write(dos.locked_ai, struct.pack("<HH", 0, dos.AI_SEG))
        dos.cpu.mem_write(dos.AI_SEG * 16, bytes(ai.player[side]))
        dos.cpu.mem_write(dos.visible, bytes(overlay))
        dos.cpu.mem_write(dos.cost_base, bytes(costs))
        dos.cpu.mem_write(dos.class_base, bytes(r.classes))
        dos.cpu.mem_write(dos.tile_base, bytes(r.tiles))
        dos.cpu.mem_write(dos.map_data + 0x60B, bytes(r.strength))
        dos.cpu.mem_write(dos.map_data + 0x153B, bytes(64))
        relations = (U8 * 80)()
        r.world.relations, r.turn.diplomacy = relations, relations
        dos.cpu.mem_write(rng_state, bytes(rng))
        pool = 16 * dos.pool_seg + dos.pool_off
        dos.cpu.mem_write(pool, b"".join(map(army_bytes, r.armies)))
        traits_address = 16 * dos.ds + dos.word(dos.location("bestProductionFor") + 0xFA)
        dos.cpu.mem_write(traits_address, bytes(r.traits))
        dos.frames, dos.calls, dos.headings, dos.port_calls, dos.scans, dos.prepares = [], [], [], 0, 0, 0
        dos.computer_turn = 1
        dos.reply = lambda job: 1 if job == 2 else 0xFFFFFFFF if job == 8 else 0

        def reveal(_, event, p):
            if event == 5:
                return lib.w2c_revealComputerSearchStep(ct.byref(r.turn), p)
            return 0xFFFFFFFF if event == 8 else 0

        r.world.event = Event(reveal)
        for phase in range(2 if case in (2, 3) else 1):
            if phase:
                r.turn.round += 1
                r.write_word(0x135, r.turn.round)
                dos.run("resetMovement")
                lib.w2c_resetMovement(ct.byref(r.turn))
                dos.run("resetArmyOrderFlags")
                lib.w2c_resetArmyOrderFlags(ct.byref(r.turn))
            label = edition, case, phase
            try:
                dos.run("searchPhase", instruction_limit=3000000)
            except Exception:
                print(label, list(trace), flush=True)
                raise
            lib.w2c_resumeComputerScouts(ct.byref(r.turn))
            actual = b"".join(map(army_bytes, r.armies))
            expected = dos.cpu.mem_read(pool, len(actual))
            assert actual == expected, (label, [(i // 22, i % 22, a, b)
                    for i, (a, b) in enumerate(zip(actual, expected)) if a != b][:16])
            assert dos.cpu.mem_read(dos.AI_SEG * 16 + 0x22, 4) == struct.pack(
                "<hh", *ai.player[side].settings[0x22 // 2:0x26 // 2]), (label, "scout counts")
            assert dos.cpu.mem_read(dos.visible, CELLS) == bytes(overlay), (label, "visibility")
            assert dos.cpu.mem_read(dos.tile_base, 2 * CELLS) == bytes(r.tiles), (label, "map")
            assert dos.cpu.mem_read(rng_state, 4) == bytes(rng), (label, "RNG")
            if case in (7, 8):
                assert dos.cpu.mem_read(dos.map_data + 0x5E3, len(heroes.advancement)) == bytes(heroes.advancement)
            if case == 9:
                army = r.armies[0]
                assert army.flags & 0x1002 == 0x1002 and army.strength == 3, (
                    label, army.position.x, army.position.y, hex(army.flags), army.points, army.strength)
    print(edition, "twelve original scouting phases matched, including ordinary and hero temple visits", flush=True)
    compare_assaults(lib, dos, scenario, install, rng_state)


def compare_assaults(lib, dos, scenario, install, rng_state):
    seg, offset = (int(part, 16) for part in ESTIMATE[dos.version].split(":"))
    dos.entries["estimateAttack"] = seg - 0x1000, offset
    dos.alias("simulateAttack", "estimateAttack", 0)
    dos.alias("battleFormation", "simulateAttack", 0)
    for name in ("simulateAttack", "battleFormation"):
        load_overlay(dos, dos.binary, dos.folder, name, full_segment=True)
    load_overlay(dos, dos.binary, dos.folder, "selectScout", full_segment=True)
    dos.load("estimateAttack")
    seg, offset = (int(part, 16) for part in ARBITRATION[dos.version].split(":"))
    dos.entries["heroEnemyCity"] = seg - 0x1000, offset
    dos.alias("collectHero", "heroEnemyCity", 0)
    dos.alias("populateHero", "collectHero", 0)
    dos.alias("scoutAssault", "worker", 1)
    dos.alias("assaultAllowed", "scoutAssault", 1)
    for name in ("heroEnemyCity", "collectHero", "populateHero", "scoutAssault", "assaultAllowed"):
        dos.load(name)
    for index in (4, 5):
        dos.omit("heroEnemyCity", index)
    issued = []

    def visit_city(cpu, _pc, _size, _context):
        sp = 16 * STACK + cpu.reg_read(UC_X86_REG_SP)
        issued.append(struct.unpack("<3h", cpu.mem_read(sp, 6)))

    dos.omit("scoutAssault", len(dos.edges_from("scoutAssault")) - 1, visit_city)
    types = (U8 * (29 * 62)).from_buffer_copy((install / "TERRAIN0/ARMYTYPE.DAT").read_bytes())
    dos.cpu.mem_write(dos.types, bytes(types))
    side, opponent = 2, 3
    for case in range(8):
        r = Round(dos, scenario, "shipped")
        ai = Computer()
        rng = Random(221 + case)
        combat, heroes = Combat(), HeroBattleRecords()
        combat.cities, combat.heroes, combat.limit = r.cities, ct.pointer(heroes), 3
        defence, visible, relations = (U8 * 100)(), (U8 * CELLS)(), (U8 * 80)()
        ai.rng, ai.records, ai.defence = ct.pointer(rng), types, defence
        ai.combat, r.turn.computer = ct.addressof(combat), ct.addressof(ai)
        r.turn.diplomacy, r.rules.visibility = relations, visible
        r.turn.economy.items = (Item * 22)()
        r.rules.edition = {"1.02": 0, "1.02a": 2, "1.11": 1}[dos.version]
        r.rules.hidden_map, r.rules.computer_turn = 1, 1
        r.turn.levels[side] = r.turn.levels[opponent] = 1
        r.turn.active[side] = r.turn.active[opponent] = 1
        relations[side * 8 + opponent] = 2
        r.turn.round = 4 + case
        combat.alternate = case % 2
        ai.player[side].settings[0x20 // 2] = (0, 1, 3, 7)[case % 4]
        ai.player[side].settings[0x46 // 2] = -1
        r.rules.city_count, r.world.army_count = 1, 2
        p = Point(32, 30)
        defence[0] = case % 3
        r.cities[0].position, r.cities[0].owner = p, opponent
        r.classes[7], r.classes[10] = 7, 10
        r.tiles[:] = (0x0F07,) * CELLS
        r.tiles[30 * 112 + 31] = 0x1207
        for y in (p.y, p.y + 1):
            for x in (p.x, p.x + 1):
                r.tiles[y * 112 + x] = 0x030A
                visible[y * 112 + x] = 32
        r.tiles[p.y * 112 + p.x] |= 0x1000
        for i, army in enumerate(r.armies[:2]):
            army.position, army.type = Point(31 + i, 30), 1 + i
            army.owner, army.strength = ((side, 2 + case), (opponent, 9 - case))[i]
            army.points, army.base_movement, army.flags = 12, 14, 1
            r.strength[army.owner * 29 + army.type] = 3 + i
        r.s.leader = r.s.armies[0] = ct.pointer(r.armies[0])
        r.world.group_count = 1
        for offset, value in ((0x112, 3), (0x124, 1), (0x126, combat.alternate), (0x12E, 0), (0x135, r.turn.round),
                              (0x137 + side * 2, 1), (0x137 + opponent * 2, 1), (0x157B, 1), (0x181, 2),
                              (0xD0 + side * 2, 1), (0xD0 + opponent * 2, 1)):
            r.write_word(offset, value)
        dos.cpu.mem_write(dos.map_data + 0x157D, struct.pack("<hh16xBB", p.x, p.y, defence[0], opponent))
        dos.cpu.mem_write(dos.map_data + 0xCE9, bytes(29 * 22))
        dos.cpu.mem_write(dos.map_data + 0x153B, bytes(relations[:64]))
        dos.cpu.mem_write(dos.map_data + 0x60B, bytes(r.strength))
        dos.cpu.mem_write(dos.class_base, bytes(r.classes))
        dos.cpu.mem_write(dos.tile_base, bytes(r.tiles))
        dos.cpu.mem_write(dos.visible, bytes(visible))
        dos.cpu.mem_write(dos.locked_ai, struct.pack("<HH", 0, dos.AI_SEG))
        dos.cpu.mem_write(dos.AI_SEG * 16, bytes(ai.player[side]))
        dos.cpu.mem_write(dos.leader, struct.pack("<HH", dos.pool_off, dos.pool_seg))
        dos.cpu.mem_write(dos.slots, struct.pack("<HH28x", dos.pool_off, dos.pool_seg))
        dos.cpu.mem_write(dos.groups, b"\x01\x00")
        dos.cpu.mem_write(dos.multiple, bytes(2))
        dos.cpu.mem_write(rng_state, bytes(rng))
        pool = 16 * dos.pool_seg + dos.pool_off
        initial = b"".join(map(army_bytes, r.armies))
        dos.cpu.mem_write(pool, initial)
        original = dos.run("estimateAttack", p.x, p.y, instruction_limit=3000000)
        actual = lib.w2c_estimateComputerCityAttack(ct.byref(r.turn), 0)
        assert original == actual, (dos.version, case, original, actual)
        assert dos.cpu.mem_read(rng_state, 4) == bytes(rng), (dos.version, case, "estimate RNG")
        assert b"".join(map(army_bytes, r.armies)) == dos.cpu.mem_read(pool, len(initial)) == initial
        scratch = 0xD5000
        dos.cpu.mem_write(scratch, struct.pack("<32h", 0, *([-1] * 31)))
        dos.run("heroEnemyCity", 0, 0, 0xD500, instruction_limit=3000000)
        expected = struct.unpack("<hh", dos.cpu.mem_read(scratch + 0x38, 4))
        city, limit = WORD(), WORD()
        lib.w2c_findHeroEnemyCity(ct.byref(r.turn), 0, ct.byref(city), ct.byref(limit))
        assert expected == (city.value, limit.value), (dos.version, case, expected, city.value, limit.value)
        assert dos.cpu.mem_read(rng_state, 4) == bytes(rng), (dos.version, case, "hero target RNG")
        issued.clear()
        original = dos.run("scoutAssault", 0, p.x, p.y, instruction_limit=3000000)
        actual = lib.w2c_findScoutAssault(ct.byref(r.turn), 0, p)
        assert bool(original) == (actual == 0), (dos.version, case, original, actual)
        assert dos.cpu.mem_read(rng_state, 4) == bytes(rng), (dos.version, case, "scout target RNG")
        if original:
            assert issued == [(p.x, p.y, 0)], (dos.version, case, issued)
        else:
            assert army_bytes(r.armies[0]) == dos.cpu.mem_read(pool, 22), (dos.version, case, "scout order after declining")
    print(dos.version, "eight combat estimates, hero decisions and scout assault orders matched", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("library", "research", "install"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    lib = ct.CDLL(str(args.library.resolve()))
    lib.w2c_resetMovement.argtypes = [PT]
    lib.w2c_resetArmyOrderFlags.argtypes = [PT]
    lib.w2c_resumeComputerScouts.argtypes, lib.w2c_resumeComputerScouts.restype = [PT], None
    lib.w2c_revealComputerSearchStep.argtypes, lib.w2c_revealComputerSearchStep.restype = [PT, Point], WORD
    lib.w2c_estimateComputerCityAttack.argtypes = [PT, ct.c_int]
    lib.w2c_findHeroEnemyCity.argtypes = [PT, ct.c_int, ct.POINTER(WORD), ct.POINTER(WORD)]
    lib.w2c_findHeroEnemyCity.restype = None
    lib.w2c_findScoutAssault.argtypes = [PT, ct.c_int, Point]
    for edition, (directory, digest) in VERSIONS.items():
        binary = (args.research / "references/local-builds" / directory / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(binary).hexdigest() == digest
        compare(lib, binary, edition, args.research / "decompilation" / f"classic-{edition}", args.install)
