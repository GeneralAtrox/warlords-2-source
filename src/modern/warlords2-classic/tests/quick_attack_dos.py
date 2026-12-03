"""Compare the original automatic attacks sent by computer garrisons."""

import argparse
import ctypes as ct
import hashlib
import struct
from pathlib import Path

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_CS, UC_X86_REG_IP, UC_X86_REG_SP

from combat_dos import CombatDOS
from compare_dos import Point, STACK, VERSIONS
from computer_dos import Player, equal
from new_world_dos import check
from overlay_dos import load_overlay
from production_dos import army_bytes


class QuickAttackDOS(CombatDOS):
    def compare_phase(self, _dos, lib, r, _startup, world, rng):
        combat = self.connect_combat(lib, r, rng)
        self.alias("quickPhase", "computerTurn", 41)
        self.alias("quickAttack", "quickPhase", 0)
        self.alias("quickRoster", "quickAttack", 0)
        self.alias("selectRoster", "quickRoster", 0)
        self.alias("neighbours", "quickAttack", 1)
        for name in ("quickRoster", "selectRoster", "neighbours"):
            self.load(name)
        for index, name in ((32, "battleQuest"), (33, "computerQuest")):
            self.alias(name, "battle", index)
            load_overlay(self, self.binary, self.folder, name, full_segment=True)
        self.omit("markDone", 0)
        self.omit("marchStack", len(self.edges_from("marchStack")) - 1)
        if self.version == "1.11":
            self.load("refreshHero", 0x9F2)
        roles_offset = 0x9A4 if self.version == "1.11" else 0x932
        assert struct.unpack("<7h", self.cpu.mem_read(self.ds * 16 + roles_offset, 14)) == (5, 8, 6, 4, 14, 7, -1)

        pool = self.pool_seg * 16 + self.pool_off
        army_image, map_image = bytes(r.armies), bytes(r.tiles)
        side, home, near, far = 7, 0, 1, 3
        home_point = r.cities[home].position
        attackers = (5, 9)
        count = r.world.army_count
        r.rules.current_side = side
        r.rules.computer_turn = r.world.player_level = 1
        r.write_word(0x110, side)
        r.write_word(0x159, 0)
        self.cpu.mem_write(self.locked_ai, struct.pack("<HH", side * ct.sizeof(Player), self.AI_SEG))
        self.cpu.mem_write(self.locked_ai - 4, struct.pack("<HH", 0, self.GRAPH))
        p = self.ai.player[side]
        records = []

        def order(cpu, *_):
            frame = STACK * 16 + cpu.reg_read(UC_X86_REG_SP)
            _, _, kind, city, flags = struct.unpack("<5h", cpu.mem_read(frame, 10))
            records.append((kind, city, flags))

        call = self.site("quickAttack", 3)
        self.cpu.hook_add(UC_HOOK_CODE, order, begin=call, end=call)
        gold, income, upkeep = r.turn.gold[side], r.turn.economy.income[side], r.turn.economy.upkeep[side]
        for label in ("short roster", "defend", "muster", "route length", "hidden target", "threat veto",
                      "low gold", "normal gold", "capture"):
            budget = label.endswith(" gold")
            r.turn.gold[side] = (39 if label == "low gold" else 40) if budget else gold
            r.turn.economy.income[side] = 0 if budget else income
            r.turn.economy.upkeep[side] = 10 if budget else upkeep
            r.write_word(0x185 + 20 * side, r.turn.gold[side])
            self.cpu.mem_write(self.income + 2 * side, struct.pack("<h", r.turn.economy.income[side]))
            self.cpu.mem_write(self.upkeep + 2 * side, struct.pack("<h", r.turn.economy.upkeep[side]))
            ct.memmove(ct.addressof(r.armies), army_image, len(army_image))
            ct.memmove(ct.addressof(r.tiles), map_image, len(map_image))
            p.settings[0x48 // 2] = label == "defend"
            p.settings[0x46 // 2] = -1
            p.settings[0x20 // 2] = 1
            p.garrison[:] = [0] * 100
            p.garrison[home] = 4
            p.role[home] = 7 if label == "muster" else 6 if label == "short roster" else 4
            p.flags[near] = 1 if label == "hidden target" else 0
            p.flags[far] = 0
            assert r.cities[near].owner == r.cities[far].owner == 15

            for i, unit in enumerate(r.armies[:count]):
                if any(c.position.x <= unit.position.x <= c.position.x + 1 and
                       c.position.y <= unit.position.y <= c.position.y + 1 for c in (r.cities[near], r.cities[far])):
                    lib.w2c_releaseArmy(ct.byref(unit))
            for i in attackers:
                a = r.armies[i]
                a.position, a.destination = Point(home_point.x + 1, home_point.y), Point(-1, -1)
                a.owner, a.type, a.points, a.base_movement = side, 3, 32 if label == "capture" else 8, 16
                a.strength = 1 if label == "threat veto" else 9
                a.orders, a.vector, a.reserved, a.flags = 0, 0, 0, 1
            spare = r.armies[6]
            spare.owner, spare.type, spare.position, spare.reserved = side, 3, home_point, 1
            if label == "threat veto":
                for i in (0, 1, 2, 3):
                    unit = r.armies[i]
                    unit.owner, unit.type, unit.position, unit.strength = 15, 3, r.cities[near].position, 9
                costs = (8, 35, 0, 0, 0, 0)
            else:
                costs = (10, 45, 0, 0, 0, 0)
            ids = (near, far, 255, 255, 255, 255)
            if budget:
                defender = r.armies[0]
                defender.owner, defender.type, defender.position, defender.strength = 15, 3, r.cities[near].position, 8
                for i in attackers:
                    r.armies[i].strength = 5
                p.settings[0x20 // 2] = 4
            if label == "capture" or budget:
                ids = (near, 255, 255, 255, 255, 255)
            world.neighbours[home * 6:(home + 1) * 6] = ids
            world.cost[home * 6:(home + 1) * 6] = costs
            self.cpu.mem_write(self.GRAPH * 16 + home * 6, bytes(ids))
            self.cpu.mem_write(self.GRAPH * 16 + 600 + home * 6, bytes(costs))
            self.cpu.mem_write(self.AI_SEG * 16 + side * ct.sizeof(Player), bytes(p))
            lib.w2c_refreshMapOwners(ct.byref(r.world))
            self.cpu.mem_write(self.tile_base, bytes(r.tiles))
            self.cpu.mem_write(pool, b"".join(map(army_bytes, r.armies)))
            self.run("setTerrain", side, 1, instruction_limit=4000000)
            lib.w2c_setTerrain(ct.byref(r.sys), side, 1)

            if budget:
                r.s.leader = ct.pointer(r.armies[attackers[1]])
                r.s.armies[:] = (r.s.leader, ct.pointer(r.armies[attackers[0]]), None, None, None, None, None, None)
                r.s.multiple = 1
                for seed in range(1, 256):
                    lib.w2c_srand(ct.byref(rng), seed)
                    if lib.w2c_estimateComputerCityAttack(ct.byref(r.turn), near) == 75:
                        break
                else:
                    raise AssertionError("Could not find a 75-percent estimate for the budget fixture")
                lib.w2c_srand(ct.byref(rng), seed)
                self.cpu.mem_write(self.rng_state, bytes(rng))
            records.clear()
            try:
                self.run("quickPhase", instruction_limit=25000000)
            except Exception:
                cs = self.cpu.reg_read(UC_X86_REG_CS) + 0x1000
                ip = self.cpu.reg_read(UC_X86_REG_IP)
                stack = self.cpu.mem_read(STACK * 16 + self.cpu.reg_read(UC_X86_REG_SP), 24)
                print(self.version, label, records, f"{cs:04x}:{ip:04x}", stack.hex(" "), flush=True)
                raise
            lib.w2c_quickCityAttacks(ct.byref(r.turn))
            label_expected = {"route length": near, "hidden target": far, "low gold": near, "capture": near}
            expected_order = [(1, label_expected[label], 0)] if label in label_expected else []
            assert records == expected_order, (self.version, label, records, expected_order)
            identity = self.version, label
            actual = b"".join(map(army_bytes, r.armies))
            expected = self.cpu.mem_read(pool, len(actual))
            assert actual == expected, (identity, [(i // 22, i % 22, a, b) for i, (a, b) in enumerate(zip(actual, expected))
                                                   if a != b][:12])
            equal(identity, "map", r.tiles, self.cpu.mem_read(self.tile_base, ct.sizeof(r.tiles)))
            equal(identity, "RNG", rng, self.cpu.mem_read(self.rng_state, 4))
            equal(identity, "strategy", p, self.cpu.mem_read(self.AI_SEG * 16 + side * ct.sizeof(Player), ct.sizeof(Player)))
            equal(identity, "casualties", combat.losses, self.cpu.mem_read(self.map_data + 0x1163, 640))
            assert not self.ai.encounter, identity
            if label == "capture":
                assert combat.won and r.cities[near].owner == side
                for i in range(r.n):
                    row = 0x157D + 65 * i
                    r.source[row + 21] = r.cities[i].owner
                    r.source[row + 47] = world.region[i]
                r.check(identity)
            print(self.version, label, "original garrison attack state matched", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("library", "research", "install"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--edition", choices=VERSIONS, action="append")
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    lib = ct.CDLL(str(args.library.resolve()))
    types = (args.install / "TERRAIN0/ARMYTYPE.DAT").read_bytes()
    for edition in args.edition or VERSIONS:
        directory, digest = VERSIONS[edition]
        binary = (args.research / "references/local-builds" / directory / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(binary).hexdigest() == digest
        d = QuickAttackDOS(binary, edition, args.research / "decompilation" / ("classic-" + edition), args.install)
        d.seed = 23
        check(d, lib, args.install / "TUTORIA/TUTORIA.SCN", types, d.seed, 0, d.before_order, d.compare_phase)
