"""Replay the original hidden-city planning pass and production review."""

import argparse
import ctypes as ct
import hashlib
import struct
from pathlib import Path

from combat_dos import CombatDOS
from compare_dos import VERSIONS
from computer_dos import Player, equal
from new_world_dos import check
from production_dos import army_bytes


class HiddenCityDOS(CombatDOS):
    def compare_phase(self, _dos, lib, r, _startup, world, rng):
        self.connect_combat(lib, r, rng)
        self.alias("updateHiddenPlans", "computerTurn", 43)
        self.alias("clearSeen", "updateHiddenPlans", 0)
        self.alias("checkSeenCity", "clearSeen", 0)
        for name in ("updateHiddenPlans", "clearSeen", "checkSeenCity"):
            self.load(name)

        side, home, target, alternate = 7, 0, 1, 3
        r.rules.current_side = side
        r.rules.computer_turn = r.world.player_level = 1
        r.write_word(0x110, side)
        ai = self.AI_SEG * 16 + side * ct.sizeof(Player)
        self.cpu.mem_write(self.locked_ai, struct.pack("<HH", side * ct.sizeof(Player), self.AI_SEG))
        self.cpu.mem_write(self.locked_ai - 4, struct.pack("<HH", 0, self.GRAPH))
        strategy = self.ai.player[side]
        original_strategy = bytes(strategy)
        target_position = r.cities[target].position
        army_pool = self.pool_seg * 16 + self.pool_off
        original_armies = b"".join(map(army_bytes, r.armies))

        # Each row supplies a visibility marker, the optional variation in the usual
        # city-role test, and the expected role before and after production review.
        cases = (
            ("newly seen", 32, 3, 3),
            ("road marker only", 31, 2, 2),
            ("outside sight", 32, 2, 2),
            ("enemy city", 32, 2, 2),
            ("reserved city", 32, 2, 2),
            ("other starting role", 32, 4, 4),
            ("visible map", 32, 2, 2),
            ("previously seen", 0, 3, 3),
            ("another eligible neighbour", 0, 3, 3),
            ("distant link excluded", 0, 2, 2),
            ("production review", 0, 3, 2),
        )
        for name, marker, expected, after in cases:
            ct.memmove(ct.addressof(strategy), original_strategy, len(original_strategy))
            for i in range(r.n):
                strategy.role[i] = 0
                strategy.flags[i] = 0x27
            strategy.role[home] = 3 if name == "production review" else 4 if name == "other starting role" else 2
            strategy.settings[0x46 // 2] = target if name == "reserved city" else -1
            if name == "previously seen":
                strategy.flags[target] &= ~1
            r.cities[target].owner = 0 if name == "enemy city" else 15
            city_row = 0x157D + 65 * target
            self.cpu.mem_write(self.map_data + city_row + 21, bytes((r.cities[target].owner,)))
            r.rules.hidden_map = name != "visible map"
            r.write_word(0x124, r.rules.hidden_map)
            ct.memset(ct.addressof(r.overlay), 0, ct.sizeof(r.overlay))
            x, y = target_position.x + 2, target_position.y + 2
            if name == "outside sight":
                x += 1
            r.overlay[y * 112 + x] = marker
            if name in ("another eligible neighbour", "distant link excluded"):
                strategy.flags[alternate] &= ~1
            if name == "another eligible neighbour":
                neighbours = (target, alternate, 255, 255, 255, 255)
                costs = (11, 21, 0, 0, 0, 0)
            elif name == "distant link excluded":
                neighbours = (target, 255, alternate, 255, 255, 255)
                costs = (11, 0, 21, 0, 0, 0)
            else:
                neighbours = (target, 255, 255, 255, 255, 255)
                costs = (11, 0, 0, 0, 0, 0)
            world.neighbours[home * 6:6 * (home + 1)] = neighbours
            world.cost[home * 6:6 * (home + 1)] = costs
            self.cpu.mem_write(self.GRAPH * 16 + home * 6, bytes(neighbours))
            self.cpu.mem_write(self.GRAPH * 16 + 600 + home * 6, bytes(costs))
            self.cpu.mem_write(self.visible, bytes(r.overlay))
            self.cpu.mem_write(ai, bytes(strategy))

            identity = self.version, name
            if r.rules.hidden_map:
                self.run("updateHiddenPlans", instruction_limit=2000000)
            lib.w2c_updateHiddenCityPlans(ct.byref(r.turn))
            equal(identity, "after discovery", strategy, self.cpu.mem_read(ai, ct.sizeof(Player)))
            assert strategy.role[home] == expected, (identity, strategy.role[home])
            seen = (name in ("newly seen", "enemy city", "reserved city", "other starting role", "previously seen"))
            assert strategy.flags[target] == (0x26 if seen else 0x27), identity

            if r.rules.hidden_map:
                self.run("reviewHiddenProduction", instruction_limit=2000000)
                lib.w2c_reviewHiddenProduction(ct.byref(r.turn))
                equal(identity, "after production review", strategy, self.cpu.mem_read(ai, ct.sizeof(Player)))
            assert strategy.role[home] == after, (identity, strategy.role[home])
            equal(identity, "visibility", r.overlay, self.cpu.mem_read(self.visible, ct.sizeof(r.overlay)))
            equal(identity, "armies", original_armies, self.cpu.mem_read(army_pool, len(original_armies)))
            equal(identity, "random state", rng, self.cpu.mem_read(self.rng_state, 4))
        print(self.version, len(cases), "original discovery and production-review cases matched", flush=True)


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
        d = HiddenCityDOS(binary, edition, args.research / "decompilation" / ("classic-" + edition), args.install)
        d.seed = 23
        check(d, lib, args.install / "TUTORIA/TUTORIA.SCN", types, d.seed, 0, d.before_order, d.compare_phase)
