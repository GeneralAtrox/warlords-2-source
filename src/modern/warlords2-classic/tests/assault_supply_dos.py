"""Compare the original supplier reviews for ongoing Classic assaults."""

import argparse
import ctypes as ct
import hashlib
import struct
from pathlib import Path

from combat_dos import CombatDOS
from compare_dos import VERSIONS
from computer_dos import Player, equal
from new_world_dos import check


class AssaultSupplyDOS(CombatDOS):
    def before_order(self, d, lib, r, s, w, rng):
        super().before_order(d, lib, r, s, w, rng, expected_cards=None)

    def compare_suppliers(self, _dos, lib, r, _startup, _world, rng):
        self.connect_combat(lib, r, rng)
        self.alias("supplierReview", "phase20", 0)
        for name in ("supplierReview", "armySlotForPlan", "canSupplyPlan"):
            self.load(name)

        side = 7
        r.rules.current_side = side
        r.rules.computer_turn = r.world.player_level = 1
        r.write_word(0x110, side)
        ai = self.AI_SEG * 16 + side * ct.sizeof(Player)
        self.cpu.mem_write(self.locked_ai, struct.pack("<HH", side * ct.sizeof(Player), self.AI_SEG))
        strategy = self.ai.player[side]
        assert r.n >= 20
        original_strategy = bytes(strategy)
        assert r.traits[6 * 19]
        for city in range(20):
            r.cities[city].owner = side
            row = 0x157D + 65 * city
            r.source[row + 21] = side
            q = r.queues[city]
            q.units[:] = (3, 19, 2, 255)
            q.time[:] = (1, 3, 1, 0)
            q.strength[:] = (3, 6, 4, 0)
            q.movement[:] = (12, 20 if city < 10 else 15, 16 if city % 2 else 12, 0)
            q.cost[:] = (30, 70, 20, 0)
            for i, field in enumerate(("units", "time", "strength", "movement", "cost")):
                r.source[row + 22 + i * 4:row + 26 + i * 4] = bytes(getattr(q, field))
            self.cpu.mem_write(self.map_data + row, bytes(r.source[row:row + 65]))

        cases = (
            ("no active plans", (), 0),
            ("one active plan", (0,), 0),
            ("two active plans", (0, 2), 0),
            ("three active plans", (0, 1, 2), 0),
            ("four active plans", (0, 1, 2, 3), 9),
            ("not enough flying suppliers", (0, 1, 2, 3), 3),
            ("alternate plan slots", (1, 3), 6),
        )
        for label, active, flying in cases:
            ct.memmove(ct.addressof(strategy), original_strategy, len(original_strategy))
            strategy.plan_count = 4
            strategy.settings[:2] = (1, 20)
            for city in range(r.n):
                strategy.role[city] = 5 + (3 if city % 3 == 0 else 1 if city % 3 == 1 else 0)
                strategy.flags[city] = 0xFD | (2 if city < flying else 0)
            for i, plan in enumerate(strategy.plans):
                plan.active = 2 if i in active else 0
                plan.target = 16 + i
                plan.minimum = 22
                plan.flags = 0x39
            for city in range(16, 20):
                strategy.role[city] = 7
            before = bytes(strategy)
            identity = self.version, label
            self.cpu.mem_write(ai, before)
            self.run("supplierReview", instruction_limit=8000000)
            lib.w2c_reviewAssaultSuppliers(ct.byref(r.turn))
            equal(identity, "player strategy", strategy, self.cpu.mem_read(ai, ct.sizeof(Player)))
            equal(identity, "random state", rng, self.cpu.mem_read(self.rng_state, 4))
            print(self.version, label, tuple(strategy.settings[0x3A // 2:0x42 // 2]), "matched", flush=True)

        # Isolate the strength floor of one city from the other production choices.
        queue = r.queues[0]
        for size, strength in ((4, 2), (5, 2), (8, 2), (8, 3), (9, 3), (11, 3), (12, 3)):
            ct.memmove(ct.addressof(strategy), original_strategy, len(original_strategy))
            strategy.plan_count = 0
            strategy.settings[1] = size
            strategy.role[:r.n] = [5] + [7] * (r.n - 1)
            for slot in range(3):
                queue.strength[slot] = strength - int(r.traits[6 * queue.units[slot] + 5] == 1)
            self.cpu.mem_write(self.map_data + 0x157D + 30, bytes(queue.strength))
            self.cpu.mem_write(ai, bytes(strategy))
            self.run("supplierReview", instruction_limit=8000000)
            lib.w2c_reviewAssaultSuppliers(ct.byref(r.turn))
            identity = self.version, "strength floor", size, strength
            equal(identity, "player strategy", strategy, self.cpu.mem_read(ai, ct.sizeof(Player)))
            print(*identity, strategy.settings[0x3A // 2], "matched", flush=True)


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
        d = AssaultSupplyDOS(binary, edition, args.research / "decompilation" / ("classic-" + edition), args.install)
        d.seed = 23
        check(d, lib, args.install / "SORCERY/SORCERY.SCN", types, d.seed, 0, d.before_order, d.compare_suppliers)
