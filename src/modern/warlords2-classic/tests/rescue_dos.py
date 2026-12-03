"""Compare both original Classic rescue phases and the resulting army march."""

import argparse
import ctypes as ct
import hashlib
import struct
from pathlib import Path

from unicorn.x86_const import UC_X86_REG_CS, UC_X86_REG_IP, UC_X86_REG_SP

from combat_dos import CombatDOS
from compare_dos import Point, STACK, VERSIONS
from computer_dos import Player, equal
from new_world_dos import check
from overlay_dos import load_overlay
from production_dos import army_bytes


class RescueDOS(CombatDOS):
    def compare_rescue(self, d, lib, r, _startup, world, rng):
        combat = self.connect_combat(lib, r, rng)
        self.alias("rescue", "computerTurn", 26)
        self.alias("lateRescue", "computerTurn", 54)
        self.alias("sendHome", "rescue", 0)
        for name, index in (("nearestCity", 0), ("disbandUnit", 1), ("collectParty", 2),
                            ("collectSelection", 3), ("chooseRefuge", 7), ("disbandParty", 10)):
            self.alias(name, "sendHome", index)
            self.load(name)
        self.alias("collectStats", "collectParty", 0)
        assert self.entries["collectStats"] == self.entries["collectSelection"]
        self.omit("disbandUnit", 2)
        self.omit("disbandParty", 1)
        self.omit("markDone", 0)
        self.omit("marchStack", len(self.edges_from("marchStack")) - 1)
        if self.version == "1.11":
            self.load("refreshHero", 0x9F2)
        pool = self.pool_seg * 16 + self.pool_off
        army_image = bytes(r.armies)
        pool_size = 22 * len(r.armies)
        map_image = bytes(r.tiles)
        side, home = 7, 0
        home_point = r.cities[home].position
        from_point = Point(home_point.x + 2, home_point.y)
        from_index = from_point.y * 112 + from_point.x
        assert r.cities[home].owner == side and r.classes[r.tiles[from_index] & 255] != 10
        count, soldiers = r.world.army_count, (5, 9)
        assert max(soldiers) < count
        ai_address = self.AI_SEG * 16 + side * ct.sizeof(Player)
        r.rules.current_side = side
        r.rules.computer_turn = r.world.player_level = 1
        r.write_word(0x110, side)
        r.write_word(0x159, 0)
        self.cpu.mem_write(self.locked_ai, struct.pack("<HH", side * ct.sizeof(Player), self.AI_SEG))

        assert r.turn.levels[side] == 1 and not combat.count

        for case in ("weak", "return", "no refuge", "ruined order", "ruined boosted", "late", "late extra"):
            ct.memmove(ct.addressof(r.tiles), map_image, len(map_image))
            ct.memmove(ct.addressof(r.armies), army_image, len(army_image))
            a = r.armies[soldiers[0]]
            b = r.armies[soldiers[1]]
            intercepted = soldiers if case in ("return", "no refuge") else soldiers[:1]
            for index in intercepted:
                unit = r.armies[index]
                unit.position, unit.destination = from_point, Point(-1, -1)
                unit.type, unit.owner = 3, side
                unit.base_movement = unit.points = 12
                unit.flags, unit.orders, unit.vector, unit.reserved = 1, 0, 0, 0
                unit.strength = 5 if case in ("return", "no refuge", "late", "late extra") else 2
            if case == "return":
                b.strength = 6
                # Keep group one occupied to make the old allocator's unspecified first slot irrelevant.
                spare = r.armies[6]
                spare.owner, spare.type, spare.position, spare.reserved = side, 3, home_point, 1
            if case.startswith("ruined"):
                city = r.cities[1].position
                off = city.y * 112 + city.x
                r.tiles[off] = (r.tiles[off] & 0xFF00) | (r.tiles[from_index] & 255)
                a.orders, a.vector = 0x71, 2
                if case == "ruined boosted":
                    a.points = 14
            if case.startswith("late"):
                a.flags, a.orders, a.points = 0xA1, 5, 14 if case == "late" else 16
                a.destination = Point(50, 50)
            self.ai.player[side].settings[0x46 // 2] = -1
            self.ai.player[side].flags[:r.n] = [i != home or case == "no refuge" for i in range(r.n)]
            self.ai.player[side].role[home] = 7
            self.cpu.mem_write(ai_address, bytes(self.ai.player[side]))
            lib.w2c_refreshMapOwners(ct.byref(r.world))
            self.cpu.mem_write(self.tile_base, bytes(r.tiles))
            self.cpu.mem_write(pool, b"".join(map(army_bytes, r.armies)))
            self.run("setTerrain", side, 1, instruction_limit=4000000)
            lib.w2c_setTerrain(ct.byref(r.sys), side, 1)
            label = self.version, case
            try:
                self.run("lateRescue" if case.startswith("late") else "rescue", instruction_limit=22000000)
            except Exception:
                cs = self.cpu.reg_read(UC_X86_REG_CS) + 0x1000
                ip = self.cpu.reg_read(UC_X86_REG_IP)
                stack = self.cpu.mem_read(STACK * 16 + self.cpu.reg_read(UC_X86_REG_SP), 24)
                print(label, f"{cs:04x}:{ip:04x}", stack.hex(" "), flush=True)
                raise
            phase = lib.w2c_reviewStrandedArmies if case.startswith("late") else lib.w2c_rescueStrandedArmies
            phase(ct.byref(r.turn))
            expected = self.cpu.mem_read(pool, pool_size)
            actual = b"".join(map(army_bytes, r.armies))
            assert actual == expected, (label, [(i // 22, i % 22, a, b) for i, (a, b) in enumerate(zip(actual, expected))
                                                if a != b][:12])
            equal(label, "map", r.tiles, self.cpu.mem_read(self.tile_base, ct.sizeof(r.tiles)))
            equal(label, "strategy", self.ai.player[side], self.cpu.mem_read(ai_address, ct.sizeof(Player)))
            equal(label, "random state", rng, self.cpu.mem_read(self.rng_state, 4))
            assert not self.ai.encounter, label
            if case == "return":
                assert a.owner == b.owner == side and a.reserved == b.reserved == 2
                assert (a.position.x, a.position.y) != (from_point.x, from_point.y), label
            elif case == "no refuge":
                assert a.owner == b.owner == 255, label
            elif case in ("weak", "ruined boosted") or (case == "ruined order" and self.version != "1.02"):
                assert a.owner == 255, label
            elif case == "ruined order":
                assert (a.owner, a.orders, a.vector) == (side, 0x71, 2), label
            elif case == "late extra" and self.version == "1.02":
                assert a.owner == side and a.orders == 5 and a.flags == 0xA1, label
            else:
                assert a.owner == side and a.orders & 15 == 1 and not a.flags & 0xA0, label
            print(self.version, case, "original rescue state matched", flush=True)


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
        d = RescueDOS(binary, edition, args.research / "decompilation" / ("classic-" + edition), args.install)
        d.seed = 23
        check(d, lib, args.install / "TUTORIA/TUTORIA.SCN", types, d.seed, 0, d.before_order, d.compare_rescue)
