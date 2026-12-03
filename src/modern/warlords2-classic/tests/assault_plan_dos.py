"""Compare creation of an assault plan and the rest of the original computer turn."""

import argparse
import ctypes as ct
import hashlib
import struct
from pathlib import Path

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_CS, UC_X86_REG_DX, UC_X86_REG_IP

from assault_party_dos import AssaultPartyDOS
from compare_dos import Point, VERSIONS
from computer_dos import Player, equal
from new_world_dos import check
from production_dos import army_bytes


class AssaultPlanDOS(AssaultPartyDOS):
    def open_planner(self, lib, r, rng):
        combat = self.open_assaults(lib, r, rng)
        self.alias("selectRally", "phase45", 2)
        self.alias("stronghold", "selectRally", 2)
        self.alias("plannerGraph", "stronghold", 0)
        self.load("plannerGraph")
        guard = {"1.02": 0x558D, "1.02a": 0x554D, "1.11": 0x571A}[self.version]
        self.entries["avoidHumanConflict"] = guard - 0x1000, 0xA6E
        self.load("avoidHumanConflict")
        # Let the original calculate the routes in a fixed 600-byte work buffer.
        def work_buffer(cpu, *_):
            cpu.reg_write(UC_X86_REG_AX, 0)
            cpu.reg_write(UC_X86_REG_DX, 0xC900)

        self.omit("selectRally", 0, work_buffer)
        self.omit("selectRally", 1, work_buffer)
        release = "selectRally"
        if self.version == "1.11":
            release = "plannerTail"
            self.entries[release] = self.entries["selectRally"][0], 0x271
        self.omit(release, len(self.edges_from(release)) - 1)
        return combat

    def compare_plans(self, _dos, lib, r, _startup, world, rng):
        self.open_planner(lib, r, rng)
        side, opponent, rival = 7, 0, 4
        ai_record = self.AI_SEG * 16 + side * ct.sizeof(Player)
        strategy = self.ai.player[side]
        initial = bytes(strategy)
        r.rules.current_side = side
        r.rules.computer_turn = r.world.player_level = 1
        r.write_word(0x110, side)
        r.turn.active[rival] = 1
        r.write_word(0x137 + 2*rival, 1)
        r.turn.levels[rival] = 1
        r.write_word(0xD0 + 2*rival, 1)
        world.advantage = world.diplomacy = 0
        r.write_word(0x116, 0)
        r.write_word(0x11C, 0)
        cases = (
            "disabled", "opening restraint", "connected objectives", "disconnected rally",
            "unseen stronghold", "reverse route", "reverse route blocked", "rally already supplying",
            "full plan list", "limited suppliers", "preferred declared opponent", "captured capital", "policy roll",
            "human advantage", "avoid human conflict",
        )
        for label in cases:
            identity = self.version, label
            ct.memmove(ct.addressof(strategy), initial, len(initial))
            strategy.settings[0] = int(label != "disabled")
            strategy.settings[1] = 3
            strategy.settings[0x26//2:0x38//2] = [0]*9
            strategy.plan_count = 1
            ages = strategy.distance
            ages[99] = int(label == "reverse route blocked")
            active = label in ("rally already supplying", "full plan list", "limited suppliers")
            for index in range(4):
                lib.w2c_clearAssaultPlan(ct.byref(r.turn), index)
            if active:
                plan = strategy.plans[0]
                plan.active, plan.opponent, plan.target, plan.minimum = 2, rival, 5, 8
                plan.donor[0] = 0
                strategy.plan_count = 1 if label == "full plan list" else 4
            owner = [side, opponent, side, opponent, rival, side]
            roles = [5, 8, 8, 8, 8, 5]
            if label == "rally already supplying":
                # A fourth city provides the third ordinary supplier while the new
                # rally is still assigned to the older plan.
                owner[4] = side
                owner[3] = rival
                roles[0] = 6
                roles[5] = 7
                strategy.plans[0].target = 2
                strategy.plans[0].opponent = rival
                roles[2], roles[4] = 5, 8
                roles[5] = 5
            if label == "limited suppliers":
                roles[2] = 7
            strategy.flags[:] = [0] * 100
            strategy.role[:r.n] = roles
            if label == "unseen stronghold":
                strategy.flags[1] = strategy.flags[3] = strategy.flags[4] = 1
            for city, value in enumerate(owner):
                r.cities[city].owner = value
                row = 0x157d + 65 * city
                self.cpu.mem_write(self.map_data + row + 21, bytes((value,)))
                world.region[city] = value
                self.cpu.mem_write(self.map_data + row + 47, bytes((value,)))
                vector = int(label == "rally already supplying" and city == 0)
                r.queues[city].vectoring = vector
                r.write_word(row + 49, vector)
            for player, city in ((side, 4 if label == "captured capital" else 0), (opponent, 1), (rival, 4)):
                position = r.cities[city].position
                r.turn.capitol[player] = position
                self.cpu.mem_write(self.map_data + 0x193 + 20 * player, bytes(position))
            advanced = label != "opening restraint" and label != "captured capital"
            r.turn.round = 9 if advanced else 1
            r.write_word(0x135, r.turn.round)
            strategy.opponents[:] = [0] * len(strategy.opponents)
            if label in ("preferred declared opponent", "human advantage", "avoid human conflict"):
                strategy.opponents[opponent] = 100
            if label == "policy roll":
                strategy.settings[0x26//2] = 1001
            r.relations[:] = [0]*len(r.relations)
            if label in ("preferred declared opponent", "human advantage", "avoid human conflict"):
                r.relations[side*8 + rival] = 8
            if label in ("human advantage", "avoid human conflict"):
                r.relations[rival*8 + opponent] = 2
            world.advantage, world.diplomacy = label == "human advantage", label == "avoid human conflict"
            r.write_word(0x116, world.advantage)
            r.write_word(0x11C, world.diplomacy)
            strategy.settings[0x38//2] = world.diplomacy
            self.ai.policy[opponent] = world.diplomacy
            self.cpu.mem_write(self.locked_ai+4+2*opponent, struct.pack("<H", world.diplomacy))
            self.cpu.mem_write(self.map_data + 0x153B, bytes(r.relations))
            links = {
                0: ((1, 8), (3, 22)),
                1: ((0, 8), (3, 15)),
                2: ((0, 6), (4, 2)),
                3: ((1, 15), (0, 22)),
                4: ((2, 2),),
                5: ((2, 8),),
            }
            if label not in ("preferred declared opponent", "human advantage", "avoid human conflict"):
                strategy.opponents[opponent] = 60
            if label in ("disconnected rally", "unseen stronghold"):
                links = {1: ((3, 15),), 3: ((1, 15),)}
            if label in ("reverse route", "reverse route blocked"):
                links = {1: ((0, 8), (3, 15)), 3: ((1, 15),)}
            world.neighbours[:] = [255]*600
            world.cost[:] = [0]*600
            for city, neighbours in links.items():
                for slot, (target, cost) in enumerate(neighbours):
                    world.neighbours[city*6 + slot] = target
                    world.cost[city*6 + slot] = cost
            self.cpu.mem_write(self.GRAPH*16, bytes(world.neighbours) + bytes(world.cost))
            self.cpu.mem_write(ai_record, bytes(strategy))
            lib.w2c_srand(ct.byref(rng), 23)
            self.cpu.mem_write(self.rng_state, bytes(rng))
            self.run("phase45", instruction_limit=12000000)
            lib.w2c_createAssaultPlan(ct.byref(r.turn))
            equal(identity, "strategy", strategy, self.cpu.mem_read(ai_record, len(initial)))
            equal(identity, "random state", rng, self.cpu.mem_read(self.rng_state, 4))
            equal(identity, "diplomacy", r.relations, self.cpu.mem_read(self.map_data + 0x153B, len(r.relations)))
            for city in range(r.n):
                assert r.queues[city].vectoring == self.word(self.map_data + 0x157d + 65*city + 49), identity
            plan = strategy.plans[int(label == "rally already supplying")]
            if label in ("connected objectives", "disconnected rally", "reverse route", "rally already supplying",
                         "preferred declared opponent", "captured capital", "policy roll"):
                assert plan.opponent == (rival if label in ("preferred declared opponent", "captured capital") else opponent), identity
                assert plan.active == 1 and plan.minimum == 8 and strategy.role[plan.target] == 7, identity
                if label in ("disconnected rally", "reverse route"):
                    assert plan.objective_cost[0] == 100, identity
                if label == "rally already supplying":
                    assert strategy.plans[0].donor[0] == -1 and r.queues[0].vectoring == 0, identity
                if label == "policy roll":
                    assert plan.flags == 1, identity
            elif label in ("disabled", "opening restraint", "unseen stronghold", "reverse route blocked",
                           "human advantage", "avoid human conflict"):
                assert plan.active == 0, (identity, plan.target)
            print(*identity, plan.target, list(plan.objectives), "matched", flush=True)

    def compare_turn(self, _dos, lib, r, startup, world, rng):
        combat = self.open_planner(lib, r, rng)
        self.omit("selectGroup", len(self.edges_from("selectGroup")) - 1)
        if self.version == "1.11":
            self.load("refreshHero", 0x9F2)
        side, enemy, captured = 7, 0, 1
        strategy = self.ai.player[side]
        strategy.plan_count = 1
        strategy.opponents[2 * 8 + enemy] = 30
        self.cpu.mem_write(self.AI_SEG*16 + side*ct.sizeof(Player), bytes(strategy))
        r.cities[captured].owner = side
        self.cpu.mem_write(self.map_data + 0x157d + captured*65 + 21, bytes((side,)))
        r.source[0x157d + captured*65 + 21] = side
        world.region[captured] = side
        self.cpu.mem_write(self.map_data + 0x157d + captured*65 + 47, bytes((side,)))
        # Skullcrag has a unit in production when it becomes an assault supplier.
        queue = r.queues[0]
        queue.time[0] = 2
        r.source[0x157d + 26] = queue.time[0]
        self.cpu.mem_write(self.map_data + 0x157d + 26, bytes((queue.time[0],)))
        queue.current, queue.remaining, queue.active = queue.units[0], 2, 1
        self.cpu.mem_write(self.map_data + 0x157d + 44, bytes((queue.current, queue.remaining)))
        self.cpu.mem_write(self.map_data + 0x157d + 48, b"\x01")
        position = r.cities[captured].position
        for army in r.armies[:r.world.army_count]:
            if army.owner != side and position.x <= army.position.x <= position.x + 1 and \
                    position.y <= army.position.y <= position.y + 1:
                lib.w2c_releaseArmy(ct.byref(army))
        enemy_city = next(i for i in range(r.n) if r.cities[i].owner == enemy)
        for city in (0, captured):
            base = r.cities[city].position
            existing = sum(a.owner == side and base.x <= a.position.x <= base.x+1 and
                           base.y <= a.position.y <= base.y+1 for a in r.armies[:r.world.army_count])
            for _ in range(max(0, 2-existing)):
                army = r.armies[r.world.army_count]
                r.world.army_count += 1
                army.owner, army.type, army.strength, army.flags = side, 3, 4, 1
                army.base_movement = army.points = 16
                army.home_city = city
                army.position, army.destination = Point(base.x+1, base.y), Point(-1, -1)
        r.write_word(0x181, r.world.army_count)
        # The two friendly cities lie on a single front against the opposing capital.
        world.neighbours[:] = [255]*600
        world.cost[:] = [0]*600
        for start, end, cost in ((0, captured, 12), (captured, 0, 12),
                                 (captured, enemy_city, 9), (enemy_city, captured, 9)):
            slot = next(i for i in range(6*start, 6*start+6) if world.neighbours[i] == 255)
            world.neighbours[slot], world.cost[slot] = end, cost
        self.cpu.mem_write(self.GRAPH*16, bytes(world.neighbours) + bytes(world.cost))
        self.cpu.mem_write(self.pool_seg*16 + self.pool_off, b"".join(map(army_bytes, r.armies)))
        lib.w2c_refreshMapOwners(ct.byref(r.world))
        self.cpu.mem_write(self.tile_base, bytes(r.tiles))
        plans_at_entry = []

        def snapshot_before(_, *_args):
            original = Player.from_buffer_copy(self.cpu.mem_read(self.AI_SEG*16 + side*ct.sizeof(Player), ct.sizeof(Player)))
            plans_at_entry.append((original.settings[0], list(original.role[:r.n]), original.plans[0].active))

        entry = self.location("phase45")
        self.cpu.hook_add(UC_HOOK_CODE, snapshot_before, begin=entry, end=entry)
        for phase in (1, 2):
            identity = self.version, "regular turn", phase
            try:
                self.run("endTurn", instruction_limit=240000000)
            except Exception:
                cs = self.cpu.reg_read(UC_X86_REG_CS) + 0x1000
                ip = self.cpu.reg_read(UC_X86_REG_IP)
                print(identity, f"{cs:04x}:{ip:04x}", plans_at_entry, flush=True)
                raise
            lib.w2c_endTurn(ct.byref(r.turn))
            assert not self.ai.encounter, identity
            for city in range(r.n):
                row = 0x157d + 65*city
                r.source[row+20] = startup.defence[city]
                r.source[row+21] = r.cities[city].owner
                r.source[row+22:row+26] = bytes(r.queues[city].units)
                r.source[row+47] = world.region[city]
            try:
                r.check(identity)
            except AssertionError:
                original = Player.from_buffer_copy(self.cpu.mem_read(self.AI_SEG*16 + side*ct.sizeof(Player),
                                                                     ct.sizeof(Player)))
                print(identity, plans_at_entry, "original", original.plans[0].active, original.plans[0].target,
                      "native", strategy.plans[0].active, strategy.plans[0].target, flush=True)
                raise
            for value, address, name in (
                (self.ai.player, self.AI_SEG*16, "strategies"),
                (rng, self.rng_state, "random state"),
                (combat.losses, self.map_data + 0x1163, "casualties"),
                (r.relations, self.map_data + 0x153B, "diplomacy"),
                (r.turn.score, self.map_data + 0x10E3, "political scores"),
                (world.viewport, self.map_data + 0x17D, "viewport"),
            ):
                equal(identity, name, value, self.cpu.mem_read(address, ct.sizeof(value)))
            assert r.rules.current_side == self.word(self.side) == 0
            assert r.turn.round == self.word(self.map_data + 0x135) == phase + 1
            plan = strategy.plans[0]
            assert plan.target == captured and plan.opponent == enemy, identity
            assert plan.active == phase and plan.donor[0] == 0, identity
            if phase == 1:
                delivery = r.queues[0].target
                assert r.queues[0].vectoring and (delivery.x, delivery.y) == (position.x, position.y), identity
            else:
                assert any(a.owner == side and a.position.x == -1 and a.home_city == 0 and
                           a.vector >> 1 == captured for a in r.armies[:r.world.army_count]), identity
            print(*identity, list(plans_at_entry), plan.active, plan.target, list(plan.donor), "matched", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("library", "research", "install"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--edition", choices=VERSIONS, action="append")
    parser.add_argument("--turn", action="store_true", help="compare the player's handoff and two full computer turns")
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    lib = ct.CDLL(str(args.library.resolve()))
    types = (args.install / "TERRAIN0/ARMYTYPE.DAT").read_bytes()
    for edition in args.edition or VERSIONS:
        directory, digest = VERSIONS[edition]
        binary = (args.research / "references/local-builds" / directory / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(binary).hexdigest() == digest
        d = AssaultPlanDOS(binary, edition, args.research / "decompilation" / ("classic-" + edition), args.install)
        d.seed = 23
        check(d, lib, args.install / "TUTORIA/TUTORIA.SCN", types, d.seed, 0, d.before_order,
              d.compare_turn if args.turn else d.compare_plans)
