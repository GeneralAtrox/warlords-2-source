"""Compare the original assault controller with existing Classic war plans."""

import argparse
import ctypes as ct
import hashlib
import struct
from pathlib import Path

from unicorn.x86_const import UC_X86_REG_CS, UC_X86_REG_IP

from combat_dos import CombatDOS
from compare_dos import Point, VERSIONS
from computer_dos import Player, equal
from new_world_dos import check
from overlay_dos import load_overlay
from production_dos import army_bytes


class AssaultPartyDOS(CombatDOS):
    def open_assaults(self, lib, r, rng):
        combat = self.connect_combat(lib, r, rng)
        self.alias("assaultParty", "phase20", 1)
        self.alias("assaultRevalidate", "assaultParty", 2)
        self.alias("assaultNeighbour", "assaultRevalidate", 0)
        self.alias("assaultAttack", "assaultParty", 8)
        self.alias("assaultRoster", "assaultAttack", 0)
        self.alias("marchAssault", "assaultAttack", 4)
        late = self.version == "1.11"
        self.alias("pillageAssault", "marchAssault", 9 if late else 8)
        self.alias("sackAssault", "marchAssault", 8 if late else 7)
        self.alias("razeAssault", "marchAssault", 7 if late else 6)
        self.alias("lootValue", "pillageAssault", 0)
        self.alias("makeRuins", "razeAssault", 5)
        self.load("assaultNeighbour")
        self.load("makeRuins")
        load_overlay(self, self.binary, self.folder, "assaultRoster", full_segment=True)
        load_overlay(self, self.binary, self.folder, "lootValue", full_segment=True)
        for name, indices in (("pillageAssault", (2, 3) if late else (1, 2)),
                              ("sackAssault", (3, 4) if late else (2, 3)),
                              ("razeAssault", (3, 4, 7))):
            for i in indices:
                self.omit(name, i)
        for index, name in ((32, "battleQuest"), (33, "computerQuest")):
            self.alias(name, "battle", index)
            load_overlay(self, self.binary, self.folder, name, full_segment=True)
        self.omit("markDone", 0)
        self.omit("marchStack", len(self.edges_from("marchStack")) - 1)
        return combat

    def compare_phase(self, _dos, lib, r, _startup, world, rng):
        combat = self.open_assaults(lib, r, rng)
        pool = self.pool_seg * 16 + self.pool_off
        ai = self.AI_SEG * 16 + 7 * ct.sizeof(Player)
        image, tiles, overlay = bytes(r.armies), bytes(r.tiles), bytes(r.overlay)
        city_image = bytes(self.cpu.mem_read(self.map_data + 0x157d, 65*r.n))
        queues = bytes(r.queues)
        gold, score = r.turn.gold[7], bytes(r.turn.score)
        side, other, enemy = 7, 2, 3
        home, near, alternate, other_home = 0, 1, 3, 2
        p = self.ai.player[side]
        original = bytes(p)
        r.rules.current_side = side
        r.rules.computer_turn = r.world.player_level = 1
        r.world.army_count = max(12, r.world.army_count)
        r.write_word(0x110, side)
        r.write_word(0x159, 0)
        r.write_word(0x181, r.world.army_count)
        self.ai.quest_active[side] = 0

        for label in ("no objectives", "lost capital", "unused rally", "shared rally",
                      "march from rally", "continue march", "field detour", "reinforcements",
                      "capture", "capture from dispatcher", "defended capture", "pillage capture",
                      "sack capture", "raze after capture"):
            identity = self.version, label
            capture = "capture" in label
            continuing = label in ("continue march", "field detour")
            ct.memmove(ct.addressof(p), original, len(original))
            ct.memmove(ct.addressof(r.armies), image, len(image))
            ct.memmove(ct.addressof(r.tiles), tiles, len(tiles))
            ct.memmove(ct.addressof(r.overlay), overlay, len(overlay))
            ct.memmove(ct.addressof(r.queues), queues, len(queues))
            self.cpu.mem_write(self.map_data + 0x157d, city_image)
            r.turn.gold[side] = gold
            r.write_word(0x185 + 20 * side, gold)
            ct.memmove(ct.addressof(r.turn.score), score, len(score))
            self.cpu.mem_write(self.map_data + 0x10e3, score)
            for army in r.armies[:r.world.army_count]:
                lib.w2c_releaseArmy(ct.byref(army))
            spare = r.armies[7]
            spare.owner, spare.type, spare.position, spare.reserved = side, 3, Point(5, 5), 1
            for city in range(r.n):
                owner = side if city in (home, alternate) else enemy
                if city == other_home and label == "lost capital":
                    owner = other
                r.cities[city].owner = owner
                self.cpu.mem_write(self.map_data + 0x157d + city * 65 + 21, bytes((owner,)))
            capital = r.cities[other_home if label == "lost capital" else home].position
            r.turn.capitol[side] = capital
            self.cpu.mem_write(self.map_data + 0x193 + side * 20, bytes(capital))
            p.flags[:] = [0] * 100
            p.role[:] = [8] * 100
            p.role[home] = 7
            p.settings[0], p.settings[0x20 // 2], p.settings[0x46 // 2] = 1, 1, -1
            p.settings[0x42 // 2] = 0
            p.plan_count = 2 if label in ("lost capital", "shared rally") else 1
            for i in range(2):
                lib.w2c_clearAssaultPlan(ct.byref(r.turn), i)
                plan = p.plans[i]
                plan.active, plan.opponent, plan.target = i + 1, enemy, home
                plan.minimum = 8
            if p.plan_count == 1:
                p.plans[1].active = 0
            if label == "shared rally":
                p.plans[1].target = home
            if label == "no objectives":
                p.plans[0].objectives[0] = alternate
                p.plans[0].donor[0] = alternate
            if label in ("pillage capture", "sack capture"):
                p.plans[0].flags = 4 if label == "pillage capture" else 2
                self.ai.personality[side] = 0
                r.write_word(0xc0 + 2*side, 0)
                off = 0x157d + 65*near + 22
                r.queues[near].units[:] = (3, 2, 1, -1)
                r.queues[near].cost[:] = (4, 12, 20, 0)
                self.cpu.mem_write(self.map_data + off, bytes(r.queues[near].units))
                self.cpu.mem_write(self.map_data + off + 16, bytes(r.queues[near].cost))
            elif label == "raze after capture":
                p.plans[0].flags = 1
                p.plans[0].objectives[0], p.plans[0].objective_cost[0] = other_home, 99
                r.queues[near].units[:] = (3, -1, -1, -1)
                self.cpu.mem_write(self.map_data + 0x157d + 65*near + 22, bytes(r.queues[near].units))
                r.write_word(0x114, 1)
                combat.allow_raze = 1
            if continuing:
                p.plans[0].party_leader[3] = 5
            if label == "reinforcements":
                p.plans[0].staging_city[5] = alternate
                p.distance[alternate] = 9

            world.neighbours[:] = [255] * 600
            world.cost[:] = [0] * 600
            if label != "no objectives":
                world.neighbours[home * 6:home * 6 + 2] = (near, alternate)
                world.neighbours[near * 6:near * 6 + 2] = (home, alternate)
                world.cost[home * 6:home * 6 + 2] = (10, 16)
                world.cost[near * 6:near * 6 + 2] = (10, 12)
            if label == "shared rally":
                world.neighbours[alternate * 6] = near
                world.cost[alternate * 6] = 12
            if capture or continuing or label in ("march from rally", "reinforcements"):
                origin = r.cities[alternate if label == "reinforcements" else home].position
                target = r.cities[near].position
                for i in (5, 6, 8, 9, 10, 11):
                    army = r.armies[i]
                    army.owner, army.type, army.base_movement, army.strength = side, 3, 16, 9
                    army.points, army.flags = (48 if capture else 8), 1
                    army.orders, army.vector, army.reserved = 0, 0, 0
                    army.position, army.destination = Point(origin.x + 1, origin.y), Point(-1, -1)
                    if continuing:
                        army.position = Point(target.x - 4, target.y)
                        army.orders, army.vector = 0x11, near << 1
                        army.reserved = 1
                if label == "field detour":
                    start = r.armies[5].position
                    field = Point(start.x, start.y + 1)
                    r.tiles[field.y * 112 + field.x] = r.tiles[start.y * 112 + start.x]
                    r.overlay[field.y * 112 + field.x] |= 0x20
                    for i in (0, 1, 2):
                        army = r.armies[i]
                        army.owner, army.type, army.strength = enemy, 1, 4
                        army.position = field
                if label == "defended capture":
                    army = r.armies[0]
                    army.owner, army.type, army.strength = enemy, 1, 2
                    army.position = target
            self.cpu.mem_write(self.GRAPH * 16, bytes(world.neighbours) + bytes(world.cost))
            self.cpu.mem_write(ai, bytes(p))
            lib.w2c_refreshMapOwners(ct.byref(r.world))
            self.cpu.mem_write(self.tile_base, bytes(r.tiles))
            self.cpu.mem_write(self.visible, bytes(r.overlay))
            self.cpu.mem_write(pool, b"".join(map(army_bytes, r.armies)))
            self.run("setTerrain", side, 1, instruction_limit=4000000)
            lib.w2c_setTerrain(ct.byref(r.sys), side, 1)
            lib.w2c_srand(ct.byref(rng), 23)
            self.cpu.mem_write(self.rng_state, bytes(rng))

            try:
                if label == "capture from dispatcher":
                    self.run("phase20", instruction_limit=30000000)
                else:
                    actual = self.run("assaultParty", 0, instruction_limit=30000000)
            except Exception:
                cs = self.cpu.reg_read(UC_X86_REG_CS) + 0x1000
                ip = self.cpu.reg_read(UC_X86_REG_IP)
                print(identity, f"{cs:04x}:{ip:04x}", flush=True)
                raise
            if label == "capture from dispatcher":
                lib.w2c_prepareComputerAssaults(ct.byref(r.turn))
            else:
                expected = lib.w2c_runAssaultParty(ct.byref(r.turn), 0)
                assert actual == expected, (identity, actual, expected)
            equal(identity, "strategy", p, self.cpu.mem_read(ai, len(original)))
            equal(identity, "random state", rng, self.cpu.mem_read(self.rng_state, 4))
            native = b"".join(map(army_bytes, r.armies))
            original_armies = bytes(self.cpu.mem_read(pool, len(native)))
            for i in range(r.world.army_count):
                equal((identity, i), "army", native[22*i:22*i+22], original_armies[22*i:22*i+22])
            equal(identity, "tiles", r.tiles, self.cpu.mem_read(self.tile_base, ct.sizeof(r.tiles)))
            for i in range(r.n):
                assert r.cities[i].owner == self.cpu.mem_read(self.map_data + 0x157d + 65*i + 21, 1)[0]
            if label == "raze after capture":
                assert r.cities[near].owner == 15, identity
            elif capture:
                assert r.cities[near].owner == side, identity
            if label in ("pillage capture", "sack capture"):
                remaining = (3, 2, -1, -1) if label == "pillage capture" else (3, -1, -1, -1)
                assert tuple(r.queues[near].units) == remaining, identity
                equal(identity, "production slots", r.queues[near].units,
                      self.cpu.mem_read(self.map_data + 0x157d + near*65 + 22, 4))
            assert r.turn.gold[side] == self.word(self.map_data + 0x185 + 20*side), identity
            equal(identity, "diplomacy scores", r.turn.score, self.cpu.mem_read(self.map_data + 0x10e3, 16))
            if label in ("field detour", "defended capture"):
                assert r.armies[0].owner == 255, identity
            if label == "reinforcements":
                sent = [i for i in (5, 6, 8, 9, 10, 11) if r.armies[i].vector >> 1 == home and r.armies[i].orders & 15 == 1]
                assert len(sent) == 4, (identity, p.reserve[alternate], p.plans[0].target,
                                         [army_bytes(r.armies[i]).hex() for i in (5, 6, 8, 9, 10, 11)])
            equal(identity, "casualties", combat.losses, self.cpu.mem_read(self.map_data + 0x1163, 640))
            print(*identity, "matched", flush=True)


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
        d = AssaultPartyDOS(binary, edition, args.research / "decompilation" / ("classic-" + edition), args.install)
        d.seed = 23
        check(d, lib, args.install / "TUTORIA/TUTORIA.SCN", types, d.seed, 0, d.before_order, d.compare_phase)
