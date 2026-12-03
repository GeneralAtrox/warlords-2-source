"""Compare consecutive turns in a shipped Classic scenario with one human side."""

import argparse
import ctypes as ct
import hashlib
import struct
from pathlib import Path

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_CS, UC_X86_REG_IP

from army_movement_dos import Event
from assault_plan_dos import AssaultPlanDOS
from compare_dos import Point, VERSIONS, WORD
from computer_dos import Player, equal
from gameplay_dos import CELLS, U8
from new_world_dos import check
from production_dos import army_bytes
from scout_turn_dos import restore_scout_temple
from turn_dos import PT


class CampaignDOS(AssaultPlanDOS):
    def before_order(self, d, lib, r, s, w, rng):
        super().before_order(d, lib, r, s, w, rng, expected_cards=None)

    def compare_garrison_scouts(self, lib, r, rng, fliers, active_scouts, sent, movement):
        identity = self.version, fliers, active_scouts, movement
        side = 7
        r.rules.current_side = side
        r.rules.computer_turn = r.world.player_level = 1
        r.rules.hidden_map = 1
        r.turn.round = 17
        ai_record = self.AI_SEG * 16 + side * ct.sizeof(Player)
        self.cpu.mem_write(self.locked_ai, struct.pack("<HH", side * ct.sizeof(Player), self.AI_SEG))
        for offset, value in ((0x110, side), (0x124, 1), (0x135, 17), (0x181, 5)):
            r.write_word(offset, value)
        r.world.army_count = 5
        ai = self.ai.player[side]
        city = next(i for i,c in enumerate(r.cities) if c.owner == side)
        point = r.cities[city].position
        ai.role[city], ai.garrison[city], ai.settings[0x24 // 2] = 11, 0, active_scouts
        self.cpu.mem_write(ai_record, bytes(ai))
        for idx in range(29):
            r.traits[6*idx] = int(idx == 5)
        self.cpu.mem_write(self.traits, bytes(r.traits))
        r.world.flight = (U8 * 29)(*r.traits[::6])
        for idx, army in enumerate(r.armies[:5]):
            army.position = point
            army.owner, army.type = side, (5 if idx < fliers else 4)
            army.base_movement, army.strength, army.points = 12, idx + 1, movement
            army.flags, army.orders, army.vector, army.arrival = 0x201, 0x80, 0, 255
        lib.w2c_refreshMapOwners(ct.byref(r.world))
        pool = self.pool_seg*16 + self.pool_off
        self.cpu.mem_write(pool, b"".join(map(army_bytes, r.armies[:5])))
        self.cpu.mem_write(self.tile_base, bytes(r.tiles))
        self.cpu.mem_write(self.rng_state, bytes(rng))
        lib.w2c_positionCityGarrison.argtypes = [PT, ct.c_int, ct.c_int]
        lib.w2c_positionCityGarrison.restype = ct.c_int
        expected = self.run("positionGarrison", city, 1, instruction_limit=250000000)
        assert expected == lib.w2c_positionCityGarrison(ct.byref(r.turn), city, 1)
        equal(identity, "garrison armies", b"".join(map(army_bytes, r.armies[:5])), self.cpu.mem_read(pool, 5*22))
        equal(identity, "garrison tiles", r.tiles, self.cpu.mem_read(self.tile_base, ct.sizeof(r.tiles)))
        equal(identity, "strategy", ai, self.cpu.mem_read(ai_record, ct.sizeof(Player)))
        equal(identity, "random state", rng, self.cpu.mem_read(self.rng_state, 4))
        assert ai.settings[0x24 // 2] == active_scouts + sent
        print(*identity, sent, "scouts dispatched", flush=True)

    def compare_campaign(self, _dos, lib, r, startup, world, rng):
        combat = self.open_planner(lib, r, rng)
        # The comparison keeps the original file-backed army table resident.
        for index, name in enumerate(("armiesLock", "armiesUnlock")):
            self.alias(name, "armyPrice", index)
            self.load(name)
            pc = self.location(name)
            self.cpu.mem_write(pc, b"\xcb")
            self.cpu.ctl_remove_cache(pc, pc + 1)
        self.omit("selectGroup", len(self.edges_from("selectGroup")) - 1)
        # The movement comparison normally substitutes this call along with redraws.
        # Campaign scouts and city captures need the actual explored tiles.
        self.alias("revealStep", "placeStackAtStep", 8)
        self.load("revealStep")
        lib.w2c_revealComputerSearchStep.argtypes = [PT, Point]
        lib.w2c_revealComputerSearchStep.restype = WORD

        def reveal(_, event, position):
            if event == 5 and r.rules.computer_turn:
                return lib.w2c_revealComputerSearchStep(ct.byref(r.turn), position)
            return 0xFFFFFFFF if event == 8 else 0

        r.world.event = Event(reveal)
        r.world.flight = (U8 * 29)(*r.traits[::6])
        # The original selection helper shares an epilogue after a gap.
        # Load it through the far return so selection cannot run into the next overlay.
        self.load("refreshHero", 0x9F2 if self.version == "1.11" else 0x9E7)
        # The scout selector also consults the display fog mask.
        self.alias("displayFogMask", "selectGroup", 8)
        self.load("displayFogMask")
        restore_scout_temple(self, "send_ruin_scout")
        if self.garrison_scouts:
            for fliers, active_scouts, sent, movement in ((4, 1, 3, 0), (4, 5, 0, 0), (2, 1, 2, 0), (4, 1, 3, 12)):
                self.compare_garrison_scouts(lib, r, rng, fliers, active_scouts, sent, movement)
            return
        neutral_origin, neutral_target = {
            "1.02": (0x40C0, 0x7C6),
            "1.02a": (0x40F2, 0x7C6),
            "1.11": (0x45F0, 0x7C8),
        }[self.version]
        reached = []
        def on_computer(cpu, *_):
            side = self.word(self.side)
            cpu.mem_write(self.locked_ai, struct.pack("<HH", side * ct.sizeof(Player), self.AI_SEG))
            reached.append(side)

        entry = self.location("computerTurn")
        self.cpu.hook_add(UC_HOOK_CODE, on_computer, begin=entry, end=entry)
        expected_sides = [i for i in r.turn.order if i and r.turn.active[i]]
        assert r.rules.current_side == 0 and expected_sides
        for _ in range(self.rounds):
            identity = self.version, self.scenario, r.turn.round
            reached.clear()
            try:
                self.run("endTurn", instruction_limit=1500000000)
            except Exception:
                cs = self.cpu.reg_read(UC_X86_REG_CS) + 0x1000
                ip = self.cpu.reg_read(UC_X86_REG_IP)
                print(identity, f"{cs:04x}:{ip:04x}", reached, flush=True)
                raise
            lib.w2c_endTurn(ct.byref(r.turn))
            assert not self.ai.encounter, (identity, self.ai.attacker, self.ai.target.x, self.ai.target.y)
            assert reached == expected_sides and r.rules.current_side == self.word(self.side) == 0
            for city in range(r.n):
                row = 0x157d + 65*city
                r.source[row+20] = startup.defence[city]
                r.source[row+21] = r.cities[city].owner
                r.source[row+47] = world.region[city]
                for j, field in enumerate(("units", "time", "strength", "movement", "cost")):
                    r.source[row+22+4*j:row+26+4*j] = bytes(getattr(r.queues[city], field))
            try:
                r.check(identity)
            except AssertionError:
                pool = self.pool_seg*16 + self.pool_off
                differences = []
                for i, army in enumerate(r.armies[:r.world.army_count]):
                    native = army_bytes(army)
                    original = self.cpu.mem_read(pool + 22*i, 22)
                    if native != original:
                        differences.append((i, native.hex(), original.hex()))
                if differences:
                    print("Army differences", differences[:12], flush=True)
                raise
            for value, address, label in (
                (self.ai.player, self.AI_SEG*16, "computer records"),
                (rng, self.rng_state, "random state"),
                (combat.losses, self.map_data + 0x1163, "casualties"),
                (r.relations, self.map_data + 0x153B, "diplomacy"),
                (r.turn.score, self.map_data + 0x10E3, "political scores"),
                (world.viewport, self.map_data + 0x17D, "viewport"),
                (r.overlay, self.visible, "visibility"),
            ):
                equal(identity, label, value, self.cpu.mem_read(address, ct.sizeof(value)))
            equal(identity, "all sides' exploration", ct.string_at(world.explored, CELLS),
                  self.cpu.mem_read(16 * self.FOG + 512, CELLS))
            for expected, address in ((self.ai.last_neutral_origin, neutral_origin),
                                      (self.ai.last_neutral_target, neutral_target)):
                assert expected == struct.unpack("<h", self.cpu.mem_read(16 * self.ds + address, 2))[0], (
                    identity, "last neutral expedition", expected)
            assert r.turn.round == self.word(self.map_data + 0x135) == identity[2] + 1
            print(*identity, reached, "matched", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("library", "research", "install"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--edition", choices=VERSIONS, action="append")
    parser.add_argument("--scenario", default="SORCERY")
    parser.add_argument("--rounds", type=int, default=2)
    parser.add_argument("--garrison-scouts", action="store_true", help="compare the flying-scout dispatch from a garrison")
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    lib = ct.CDLL(str(args.library.resolve()))
    types = (args.install / "TERRAIN0/ARMYTYPE.DAT").read_bytes()
    for edition in args.edition or VERSIONS:
        directory, digest = VERSIONS[edition]
        binary = (args.research / "references/local-builds" / directory / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(binary).hexdigest() == digest
        d = CampaignDOS(binary, edition, args.research / "decompilation" / ("classic-" + edition), args.install)
        d.garrison_scouts = args.garrison_scouts
        d.seed, d.scenario, d.rounds = 23, args.scenario, args.rounds
        scenario = args.install / args.scenario / (args.scenario + ".SCN")
        check(d, lib, scenario, types, d.seed, 2, d.before_order, d.compare_campaign)
