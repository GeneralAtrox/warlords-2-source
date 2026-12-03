"""Replay computer city assaults in the original Classic movement and battle code."""

import argparse
import ctypes as ct
import hashlib
import struct
from collections import deque
from pathlib import Path

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_CS, UC_X86_REG_IP, UC_X86_REG_SP

from combat_dos import CombatDOS
from compare_dos import Point, STACK, VERSIONS
from computer_dos import Player, equal
from army_movement_dos import Event
from new_world_dos import check
from overlay_dos import load_overlay
from production_dos import army_bytes


class CityAssaultDOS(CombatDOS):
    def assault(self, d, lib, r, startup, world, rng):
        combat = self.connect_combat(lib, r, rng)
        addresses = {
            "1.02": ("623c:1771", "5e97:0000"),
            "1.02a": ("61ff:1778", "5e5a:0000"),
            "1.11": ("6470:1778", "6073:0000"),
        }
        for name, address in zip(("retarget", "postCapture"), addresses[self.version]):
            seg, ip = (int(part, 16) for part in address.split(":"))
            self.entries[name] = seg - 0x1000, ip
            load_overlay(self, self.binary, self.folder, name, full_segment=True)
        if self.policy in ("sack", "raze"):
            late = self.version == "1.11"
            for name, parent, index in (
                ("valueSack", "postCapture", 1), ("aiSack", "postCapture", 2), ("aiRaze", "postCapture", 3),
                ("applySack", "aiSack", 5 if late else 4), ("makeRuins", "aiRaze", 5),
                ("postRaze", "aiRaze", 7), ("cityNeighbours", "aiRaze", 1),
            ):
                self.alias(name, parent, index)
                load_overlay(self, self.binary, self.folder, name, full_segment=True)
            for index in ((3, 4) if late else (2, 3)):
                self.omit("aiSack", index)
            for index in (3, 4, 7):
                self.omit("aiRaze", index)
        for index, name in ((32, "battleQuest"), (33, "computerQuest")):
            self.alias(name, "battle", index)
            load_overlay(self, self.binary, self.folder, name, full_segment=True)
        self.alias("recordBattle", "battle", 12)
        self.load("recordBattle")
        for name, ip in (("lockPlayer", 0x56C), ("unlockPlayer", 0x5B9)):
            self.entries[name] = self.entries["recordBattle"][0], ip
            self.load(name)
        if self.policy == "truce":
            self.alias("declareWar", "battle", 2)
            self.alias("warHistory", "declareWar", len(self.edges_from("declareWar")) - 1)
            self.load("warHistory")
        for index in (21, 22, 23):
            self.omit("aftermath", index)
        self.cpu.mem_write(self.locked_ai - 4, struct.pack("<HH", 0, self.GRAPH))

        side, former, city = 7, 0, 1
        if self.policy == "raze":
            world.neighbours[6 * city:6 * (city + 1)] = [255] * 6
            self.cpu.mem_write(self.GRAPH * 16 + 6 * city, bytes([255]) * 6)
        r.rules.current_side = side
        r.rules.hidden_map = self.fog
        r.rules.computer_turn = r.world.player_level = 1
        r.turn.round = 4
        divert = self.policy == "divert"
        r.turn.levels[former] = self.policy in ("occupy", "divert", "truce")
        for offset, value in ((0x110, side), (0x124, self.fog), (0x135, 4),
                              (0xD0 + former * 2, r.turn.levels[former]), (0x159, 0)):
            r.write_word(offset, value)
        relation = 0 if divert else 1 if self.policy == "truce" else 2
        r.relations[side * 8 + former] = r.relations[former * 8 + side] = relation
        if self.policy == "truce":
            world.diplomacy = 1
            r.write_word(0x11C, 1)
        self.cpu.mem_write(self.map_data + 0x153B, bytes(r.relations))

        target = r.cities[city].position
        r.cities[city].owner = former
        r.source[0x157d + city * 65 + 21] = former
        r.queues[city].remaining = 1
        r.queues[city].active = 0
        if self.policy in ("sack", "raze"):
            r.queues[city].units[:] = (3, 7, 5, 255) if self.policy == "sack" else (3, 2, 255, 255)
            r.source[0x157d + city * 65 + 22:0x157d + city * 65 + 26] = bytes(r.queues[city].units)
        r.update_city_image()
        self.cpu.mem_write(self.map_data + 0x157d + city * 65, bytes(r.source[0x157d + city * 65:0x157d + (city + 1) * 65]))

        attacker, defender = r.armies[5], r.armies[9]
        attacker.position, attacker.destination = Point(target.x - 1, target.y), target
        attacker.owner, attacker.type, attacker.orders, attacker.vector = side, 3, 1, 2 * city
        attacker.flags, attacker.points, attacker.strength = 1, 18, 9 if self.victory else 1
        defender.position, defender.destination = target, Point(-1, -1)
        defender.owner, defender.type, defender.orders, defender.vector = former, 3, 0, 0
        defender.flags, defender.points, defender.strength = 1, 0, 1 if self.victory else 9
        # Keep a single garrison and keep any original neutral garrison out of the footprint.
        for i, unit in enumerate(r.armies[:r.world.army_count]):
            if i not in (5, 9) and target.x <= unit.position.x <= target.x + 1 and target.y <= unit.position.y <= target.y + 1:
                lib.w2c_releaseArmy(ct.byref(unit))
        pool = self.pool_seg * 16 + self.pool_off
        self.cpu.mem_write(pool, b"".join(map(army_bytes, r.armies)))
        for y in range(target.y, target.y + 2):
            for x in range(target.x, target.x + 2):
                square = y * 112 + x
                r.tiles[square] = (r.tiles[square] & 0xe0ff) | (former << 8)
        r.tiles[target.y * 112 + target.x] |= 0x1000
        r.tiles[attacker.position.y * 112 + attacker.position.x] &= 0xe0ff
        r.tiles[attacker.position.y * 112 + attacker.position.x] |= side << 8 | 0x1000
        if divert:
            alternate = 2
            r.cities[alternate].position = Point(target.x - 4, target.y)
            r.cities[alternate].owner = side
            start = 0x157d + alternate * 65
            struct.pack_into("<hh", r.source, start, target.x - 4, target.y)
            r.source[start + 21] = side
            self.cpu.mem_write(self.map_data + start, bytes(r.source[start:start + 65]))
            lib.w2c_setCityTiles(ct.byref(r.world), r.cities[alternate].position, side)
            for y in range(target.y, target.y + 2):
                for x in range(target.x - 4, target.x - 2):
                    square = y * 112 + x
                    r.tiles[square] = (r.tiles[square] & 0xe0ff) | (side << 8)
        self.cpu.mem_write(self.tile_base, bytes(r.tiles))
        if self.fog:
            for y in range(target.y - 1, target.y + 1):
                for x in range(target.x - 2, target.x + 1):
                    r.overlay[y * 112 + x] |= 32
            self.cpu.mem_write(self.visible, bytes(r.overlay))
        def reveal(_, event, p):
            if event == 5:
                return lib.w2c_revealComputerSearchStep(ct.byref(r.turn), p)
            return 0xffffffff if event == 8 else 0
        r.world.event = Event(reveal)
        self.run("setTerrain", side, 1, instruction_limit=4000000)
        lib.w2c_setTerrain(ct.byref(r.sys), side, 1)
        pointer = struct.pack("<HH", self.pool_off + 5 * 22, self.pool_seg)
        self.cpu.mem_write(self.leader, pointer)
        self.cpu.mem_write(self.slots, pointer + bytes(28))
        r.s.leader = r.s.armies[0] = ct.pointer(attacker)
        for i in range(1, 8):
            r.s.armies[i] = None
        self.run("stackMovementMode")
        lib.w2c_stackMovementMode(ct.byref(r.turn))
        ai_base = self.AI_SEG * 16 + side * ct.sizeof(Player)
        self.ai.player[side].settings[0x42 // 2] = self.policy in ("sack", "raze")
        self.ai.player[side].settings[0x46 // 2] = -1
        self.ai.player[side].flags[:r.n] = [1] * r.n
        if divert:
            self.ai.player[side].flags[alternate] = 0
        self.cpu.mem_write(ai_base, bytes(self.ai.player[side]))
        label = self.version, self.fog, self.victory, self.policy
        real_battles = []

        def visited(cpu, *_):
            offset = 16 * STACK + cpu.reg_read(UC_X86_REG_SP)
            args = struct.unpack("<3h", cpu.mem_read(offset + 4, 6))
            if args[2] == 1:
                real_battles.append(args[:2])

        pc = self.location("battle")
        self.cpu.hook_add(UC_HOOK_CODE, visited, begin=pc, end=pc)
        trace = deque(maxlen=25)
        hook = self.cpu.hook_add(UC_HOOK_CODE, lambda cpu, pc, *_: trace.append((hex(cpu.reg_read(UC_X86_REG_CS) + 0x1000), hex(cpu.reg_read(UC_X86_REG_IP)))))
        try:
            expected = self.run("marchStack", target.x, target.y, 1, instruction_limit=40000000)
        except Exception:
            print(label, hex(self.cpu.reg_read(UC_X86_REG_CS) + 0x1000), hex(self.cpu.reg_read(UC_X86_REG_IP)), real_battles, list(trace))
            raise
        self.cpu.hook_del(hook)
        actual = lib.w2c_marchComputerStack(ct.byref(r.turn), target, 1)
        assert actual == expected and not self.ai.encounter, (label, actual, expected, self.ai.encounter)
        if divert:
            assert not real_battles and not combat.count
            assert attacker.vector >> 1 == alternate
        else:
            assert actual == 5 and real_battles == [(target.x, target.y)], (label, real_battles)
            assert bool(combat.won) == bool(self.victory), (label, combat.won)
            owner = 15 if self.policy == "raze" else side if self.victory else former
            assert r.cities[city].owner == owner, (label, r.cities[city].owner, tuple(r.queues[city].units), r.turn.score[side])
        for i in range(r.n):
            offset = 0x157d + i * 65
            r.source[offset + 20] = self.ai.defence[i]
            r.source[offset + 21] = r.cities[i].owner
            r.source[offset + 22:offset + 26] = bytes(r.queues[i].units)
            r.source[offset + 47] = world.region[i]
        r.check(label)
        original_history = bytearray(self.cpu.mem_read(self.map_data + 0x13E3, 43 * 8))
        if self.policy == "truce":
            # The original history writer copies through a null far string pointer
            # for this event. Compare its priority and faction fields, excluding the
            # unrelated bytes at that address. The port stores an empty name.
            text_start = 43 * side + 11
            text_end = original_history.index(0, text_start)
            original_history[text_start:text_end] = bytes(text_end - text_start)
        equal(label, "history", combat.heroes.contents.history, original_history)
        for name, value, address in (
            ("visibility", r.overlay, self.visible),
            ("random", rng, self.rng_state),
            ("casualties", combat.losses, self.map_data + 0x1163),
            ("strategy", self.ai.player, self.AI_SEG * 16),
            ("political score", r.turn.score, self.map_data + 0x10E3),
            ("diplomacy", r.relations, self.map_data + 0x153B),
        ):
            equal(label, name, value, self.cpu.mem_read(address, ct.sizeof(value)))
        print(label, "computer march, siege and aftermath matched", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("library", "research", "install"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--edition", choices=VERSIONS, action="append")
    parser.add_argument("--fog", type=int, choices=(0, 1), action="append")
    parser.add_argument("--victory", type=int, choices=(0, 1), action="append")
    parser.add_argument("--policy", choices=("occupy", "sack", "raze", "divert", "truce"), action="append")
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    lib = ct.CDLL(str(args.library.resolve()))
    types = (args.install / "TERRAIN0/ARMYTYPE.DAT").read_bytes()
    for edition in args.edition or VERSIONS:
        directory, digest = VERSIONS[edition]
        binary = (args.research / "references/local-builds" / directory / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(binary).hexdigest() == digest
        cases = [(fog, win, "occupy") for fog in (0, 1) for win in (0, 1)]
        cases += [(1, 1, "sack"), (1, 1, "raze"), (0, 1, "divert"), (0, 1, "truce")]
        for fog, win, policy in cases:
            if (args.fog and fog not in args.fog or args.victory and win not in args.victory or
                args.policy and policy not in args.policy):
                continue
            d = CityAssaultDOS(binary, edition, args.research / "decompilation" / ("classic-" + edition), args.install)
            d.fog, d.victory, d.policy = fog, win, policy
            check(d, lib, args.install / "TUTORIA/TUTORIA.SCN", types, 23, 0, d.before_order, d.assault)
