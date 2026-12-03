"""Continue through the original computer turn after capturing Dragonwood."""

import argparse
import ctypes as ct
import hashlib
import struct
from pathlib import Path

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_CS, UC_X86_REG_IP, UC_X86_REG_SP

from combat_dos import CombatDOS
from compare_dos import Point, STACK, VERSIONS
from computer_dos import equal
from new_world_dos import check
from overlay_dos import load_overlay
from production_dos import army_bytes


class PostCaptureDOS(CombatDOS):
    def continue_campaign(self, d, lib, r, _startup, world, rng):
        combat = self.connect_combat(lib, r, rng)
        # The two UI calls redraw the selected group and its route.
        self.omit("selectGroup", len(self.edges_from("selectGroup")) - 1)
        if self.version == "1.11":
            # The index stops two bytes before the original selection helper returns.
            self.load("refreshHero", 0x9F2)
        self.omit("markDone", 0)
        for index, name in ((32, "battleQuest"), (33, "computerQuest")):
            self.alias(name, "battle", index)
            load_overlay(self, self.binary, self.folder, name, full_segment=True)
        self.alias("reconsider", "phase23", 1)
        reconsidered = []
        destinations = []

        def observe(cpu, *_):
            off, seg = struct.unpack("<HH", cpu.mem_read(self.leader, 4))
            if seg == self.pool_seg:
                index = (off - self.pool_off) // 22
                army = bytes(cpu.mem_read(16 * seg + off, 22))
                reconsidered.append((index, army[15] >> 1))

        def observe_destination(cpu, *_):
            if reconsidered and reconsidered[-1] == (5, 1):
                record_address = 16 * self.pool_seg + self.pool_off + 5 * 22
                original = bytes(cpu.mem_read(record_address, 22))
                destinations.append(original[15] >> 1)

        call = self.site("phase23", 1)
        phase_return = call + (5 if self.cpu.mem_read(call, 1) == b"\x9a" else 3)
        self.cpu.hook_add(UC_HOOK_CODE, observe_destination, begin=phase_return, end=phase_return)
        recheck = self.location("reconsider")
        self.cpu.hook_add(UC_HOOK_CODE, observe, begin=recheck, end=recheck)
        battle_x, battle_y = 40, 55
        capture_round = 3 if self.version == "1.11" else 2
        campaign = self.version, self.seed
        pool = 16 * self.pool_seg + self.pool_off
        for round_no in range(1, capture_round + 2):
            identity = (*campaign, round_no)
            try:
                self.run("endTurn", instruction_limit=220000000)
            except Exception:
                cs = self.cpu.reg_read(UC_X86_REG_CS) + 0x1000
                ip = self.cpu.reg_read(UC_X86_REG_IP)
                stack = self.cpu.mem_read(STACK * 16 + self.cpu.reg_read(UC_X86_REG_SP), 24)
                print(identity, f"{cs:04x}:{ip:04x}", stack.hex(" "), reconsidered, flush=True)
                raise
            lib.w2c_endTurn(ct.byref(r.turn))
            assert not self.ai.encounter, (identity, self.ai.encounter)
            for i in range(r.n):
                offset = 0x157D + 65 * i
                r.source[offset + 21] = r.cities[i].owner
                r.source[offset + 47] = world.region[i]
            r.check(identity)
            for name, value, address in (
                ("computer strategy", self.ai.player, self.AI_SEG * 16),
                ("random state", rng, self.rng_state),
                ("casualties", combat.losses, self.map_data + 0x1163),
                ("diplomacy", r.relations, self.map_data + 0x153B),
                ("political score", r.turn.score, self.map_data + 0x10E3),
                ("viewport", world.viewport, self.map_data + 0x17D),
            ):
                equal(identity, name, value, self.cpu.mem_read(address, ct.sizeof(value)))
            assert r.turn.round == self.word(self.map_data + 0x135) == round_no + 1
            assert r.rules.current_side == self.word(self.side) == 0
            if round_no == capture_round:
                assert r.cities[1].owner == 7 and combat.won and combat.city == 1
                assert (combat.contact.x, combat.contact.y) == (battle_x, battle_y)
                army = r.armies[5]
                assert army.owner == 7
                # Model a second standing order to the target that has just fallen.
                army.flags = (army.flags & ~0x240) | 0x81
                army.orders = (army.orders & 0xf0) | 1
                army.vector = (army.vector & 1) | 2
                army.destination = Point(battle_x, battle_y)
                self.cpu.mem_write(pool + 5 * 22, army_bytes(army))
                assert (army.vector >> 1, army.orders & 15) == (1, 1)
        assert (5, 1) in reconsidered and destinations == [3], (campaign, reconsidered, destinations)
        print(f"{self.version}: {capture_round + 1} original turns matched through the Zekond order and human handoff.", flush=True)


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
        d = PostCaptureDOS(binary, edition, args.research / "decompilation" / ("classic-" + edition), args.install)
        d.seed = 23
        check(d, lib, args.install / "TUTORIA/TUTORIA.SCN", types, d.seed, 0, d.before_order, d.continue_campaign)
