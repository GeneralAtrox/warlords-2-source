"""Run the original computer expedition after a human army blocks the road to Dragonwood."""

import argparse
import ctypes as ct
import hashlib
import struct
from pathlib import Path

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_CS, UC_X86_REG_IP
from combat_dos import CombatDOS
from compare_dos import Point, STACK, VERSIONS
from computer_dos import equal
from new_world_dos import check
from overlay_dos import load_overlay
from production_dos import army_bytes
from gameplay_dos import CELLS
from turn_dos import Service


class ExpeditionDOS(CombatDOS):
    def naval_battles(self, lib, r, combat, rng, sorcery=False):
        attacker, defender = 7, 4 if sorcery else 0
        target = Point(59, 70) if sorcery else Point(41, 54)
        origin = Point(60, 71) if sorcery else Point(42, 54)
        index = target.y * 112 + target.x
        terrain_id = r.tiles[index] & 255
        pool = self.pool_seg * 16 + self.pool_off
        r.rules.current_side = attacker
        r.rules.computer_turn = r.world.player_level = 1
        r.write_word(0x110, attacker)
        r.world.army_count = 2
        r.write_word(0x181, 2)
        r.world.encounter = target
        lib.w2c_fightComputerFieldArmy.argtypes = [ct.POINTER(type(r.turn))]
        lib.w2c_fightComputerFieldArmy.restype = ct.c_int
        if sorcery:
            r.turn.active[defender] = r.turn.levels[defender] = 1
            r.write_word(0x137 + 2 * defender, 1)
            r.write_word(0xd0 + 2 * defender, 1)
        # The Sorcery case starts with the RNG word captured at the battle entry.
        cases = ((2, 0x1261, 2996044728),) if sorcery else ((2, 0x1000, 1), (3, 0x1000, 22), (3, 0, 23))
        for terrain, flags, seed in cases:
            r.classes[terrain_id] = terrain
            self.cpu.mem_write(self.class_base + terrain_id, bytes([terrain]))
            for i, army in enumerate(r.armies[:2]):
                army.position = origin if i == 0 else target
                army.owner = attacker if i == 0 else defender
                army.flags = flags if i == 0 else 0x1000
                army.type, army.points, army.base_movement, army.strength = (15, 10, 16, 8 if i == 0 else 2)
                army.orders = 0
                army.destination = target if i == 0 else Point(-1, -1)
            if sorcery:
                a, d = r.armies[:2]
                a.type, a.base_movement, a.points, a.strength, a.home_city = 24, 18, 11, 7, 19
                a.orders, a.vector, a.arrival, a.reserved = 4, 0, 13, 0
                d.points, d.strength, d.home_city, d.flags = 0, 1, 4, 0x261
                d.orders, d.vector, d.arrival, d.reserved = 4, 0, 0, 0
            lib.w2c_refreshMapOwners(ct.byref(r.world))
            self.cpu.mem_write(self.tile_base, bytes(r.tiles))
            self.cpu.mem_write(pool, b"".join(map(army_bytes, r.armies[:2])))
            r.s.leader = r.s.armies[0] = ct.pointer(r.armies[0])
            r.s.multiple = 0
            for i in range(1, 8):
                r.s.armies[i] = None
            pointer = struct.pack("<HH", self.pool_off, self.pool_seg)
            self.cpu.mem_write(self.leader, pointer)
            self.cpu.mem_write(self.slots, pointer + bytes(28))
            self.cpu.mem_write(self.multiple, bytes(2))
            self.cpu.mem_write(self.groups, b"\x01\x00")
            self.cpu.mem_write(self.locked_ai, struct.pack("<HH", attacker * ct.sizeof(self.ai.player[0]), self.AI_SEG))
            self.run("stackMovementMode", instruction_limit=10000000)
            lib.w2c_stackMovementMode(ct.byref(r.turn))
            if sorcery:
                rng.state = seed
            else:
                lib.w2c_srand(ct.byref(rng), seed)
            self.cpu.mem_write(self.rng_state, bytes(rng))
            original = self.run("fieldHandler", target.x, target.y, instruction_limit=8000000)
            actual = lib.w2c_fightComputerFieldArmy(ct.byref(r.turn))
            label = (self.version, "Sorcery naval encounter", (target.x, target.y)) if sorcery else (
                self.version, "naval field battle", terrain, flags, seed)
            assert original == actual, (label, original, actual)
            if sorcery:
                assert (combat.won, combat.attacker_losses, combat.defender_losses) == (1, 0, 1)
            equal(label, "army pool", b"".join(map(army_bytes, r.armies[:2])), self.cpu.mem_read(pool, 44))
            equal(label, "tiles", r.tiles, self.cpu.mem_read(self.tile_base, 2 * CELLS))
            equal(label, "losses", combat.losses, self.cpu.mem_read(self.map_data + 0x1163, 640))
            equal(label, "player records", self.ai.player,
                  self.cpu.mem_read(self.AI_SEG * 16, ct.sizeof(self.ai.player)))
            equal(label, "RNG", rng, self.cpu.mem_read(self.rng_state, 4))
            print(*label, "matched", flush=True)

    def after_opening(self, d, lib, r, startup, world, rng):
        combat = self.connect_combat(lib, r, rng)
        self.alias("fieldHandler", "marchStack", len(self.edges_from("marchStack")) - 3)
        # The movement wrapper and its field handler are resident.
        self.alias("recordField", "battle", 12)
        self.load("recordField")
        for name, ip in (("lockFieldPlayer", 0x56C), ("unlockFieldPlayer", 0x5B9)):
            self.entries[name] = self.entries["recordField"][0], ip
            self.load(name)
        self.cpu.mem_write(
            self.locked_ai, struct.pack("<HH", 7 * ct.sizeof(self.ai.player[0]), self.AI_SEG)
        )
        self.cpu.mem_write(self.locked_ai - 4, struct.pack("<HH", 0, self.GRAPH))
        self.omit("fieldHandler", 0)
        for n in ("battleQuest", "computerQuest"):
            self.alias(n, "battle", 32 if n == "battleQuest" else 33)
            self.load(n)
        # The inactive-quest return lives beyond the first disassembled range in 1.11.
        load_overlay(self, self.binary, self.folder, "battleQuest", full_segment=True)
        entries, reports, original_results = [], [], []

        def enter(cpu, address, size, _):
            sp = STACK * 16 + cpu.reg_read(UC_X86_REG_SP)
            entries.append(struct.unpack("<3h", cpu.mem_read(sp + 4, 6)))

        pc = self.location("battle")
        self.cpu.hook_add(UC_HOOK_CODE, enter, begin=pc, end=pc)

        def snapshot_original(cpu, address, size, _):
            original_results.append(
                (
                    bytes(cpu.mem_read(self.pool_seg * 16 + self.pool_off, 22000)),
                    bytes(cpu.mem_read(self.tile_base, 2 * CELLS)),
                    bytes(cpu.mem_read(self.map_data + 0x1163, 640)),
                    bytes(cpu.mem_read(self.AI_SEG * 16, ct.sizeof(self.ai.player))),
                    bytes(cpu.mem_read(self.rng_state, 4)),
                )
            )

        after = self.site("battle", 32)
        self.cpu.hook_add(UC_HOOK_CODE, snapshot_original, begin=after, end=after)

        def report(turn, event, arg):
            if event == 40:
                index = len(reports)
                reports.append((combat.contact.x, combat.contact.y, combat.won))
                state = (b"".join(map(army_bytes, r.armies)), r.tiles, combat.losses, self.ai.player, rng)
                for name, actual, original in zip(
                    ("armies", "tiles", "casualties", "players", "RNG"), state, original_results[index]
                ):
                    comparisons.append((index, name, bytes(actual), original))
            if event in (15, 25, 36):
                return lib.w2c_dice(ct.byref(rng), 1, arg, {15: -1, 25: -2, 36: 0}[event])
            return 0

        comparisons = []
        r.turn.service = Service(report)
        for phase in range(4 if self.version == "1.11" else 3):
            unit = r.armies[3]
            r.s.leader = ct.pointer(unit)
            for j in range(8):
                r.s.armies[j] = ct.pointer(unit) if j == 0 else None
            pointer = struct.pack("<HH", self.pool_off + 3 * 22, self.pool_seg)
            self.cpu.mem_write(self.leader, pointer)
            self.cpu.mem_write(self.slots, pointer + bytes(28))
            self.run("stackMovementMode", instruction_limit=10000000)
            lib.w2c_stackMovementMode(ct.byref(r.turn))
            actual = lib.w2c_moveStack(ct.byref(r.world), Point(41, 54), 1)
            assert self.run("moveStack", 41, 54, 1, instruction_limit=20000000) == actual
            r.check((self.version, self.seed, phase, "human movement"))
            try:
                self.run("endTurn", instruction_limit=220000000)
            except Exception:
                print(
                    "Original position",
                    hex(self.cpu.reg_read(UC_X86_REG_CS) + 0x1000),
                    hex(self.cpu.reg_read(UC_X86_REG_IP)),
                    entries,
                    flush=True,
                )
                raise
            lib.w2c_endTurn(ct.byref(r.turn))
            for index, name, native, original in comparisons:
                equal((self.version, self.seed, phase, index), name, native, original)
            comparisons.clear()
            for i in range(r.n):
                r.source[0x157D + 65 * i + 21] = r.cities[i].owner
                r.source[0x157D + 65 * i + 47] = world.region[i]
            identity = self.version, self.seed, phase, "handoff"
            r.check(identity)
            for name, value, address in (
                ("personality records", self.ai.player, self.AI_SEG * 16),
                ("random", rng, self.rng_state),
                ("casualties", combat.losses, self.map_data + 0x1163),
                ("diplomacy", r.relations, self.map_data + 0x153B),
                ("scores", r.turn.score, self.map_data + 0x10E3),
                ("view", world.viewport, self.map_data + 0x17D),
            ):
                equal(identity, name, value, self.cpu.mem_read(address, ct.sizeof(value)))
            assert (
                r.turn.round == self.word(self.map_data + 0x135) == phase + 2
                and r.rules.current_side == self.word(self.side) == 0
            )
        assert len(original_results) == len(reports)
        won = self.seed == 1
        assert entries == ([(41, 54, 1), (40, 55, 1)] if won else [(41, 54, 1)]), entries
        assert reports == ([(41, 54, 1), (40, 55, 1)] if won else [(41, 54, 0)]), reports
        assert r.cities[1].owner == (7 if won else 15)
        print(
            f"{self.version} seed {self.seed}: field {'victory and same-order capture of Dragonwood' if won else 'defeat'}, army pool, casualties, city ownership and human round {r.turn.round} matched.",
            flush=True,
        )
        r.turn.service = Service(lambda *_: 0)
        if self.seed == 1:
            self.naval_battles(lib, r, combat, rng)
            if self.version == "1.11":
                self.naval_battles(lib, r, combat, rng, sorcery=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("library", "research", "install"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--edition", choices=VERSIONS, action="append")
    parser.add_argument("--seed", type=int, choices=(1, 22), action="append")
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    lib = ct.CDLL(str(args.library.resolve()))
    for edition in args.edition or VERSIONS:
        folder, digest = VERSIONS[edition]
        binary = (args.research / "references/local-builds" / folder / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(binary).hexdigest() == digest
        for seed in args.seed or (1, 22):
            d = ExpeditionDOS(
                binary, edition, args.research / "decompilation" / ("classic-" + edition), args.install
            )
            d.seed = seed
            check(
                d,
                lib,
                args.install / "TUTORIA/TUTORIA.SCN",
                (args.install / "TERRAIN0/ARMYTYPE.DAT").read_bytes(),
                seed,
                0,
                d.before_order,
                d.after_opening,
            )
