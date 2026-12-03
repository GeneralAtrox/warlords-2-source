"""Execute the original Classic neutral battle and the following human turn."""

import argparse
import ctypes as ct
import hashlib
import struct
from pathlib import Path

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_SP
from compare_dos import Point, STACK, VERSIONS, WORD
from computer_dos import ComputerDOS, Player, equal
from army_orders_dos import ArmyPtr
from production_dos import army_bytes
from new_world_dos import check
from overlay_dos import load_overlay
from play_dos import configure_end
from random_dos import Random
from search_dos import City
from turn_dos import Service


class HeroBattleRecords(ct.Structure):
    _fields_ = [("name", (ct.c_char * 20) * 40), ("active", WORD * 40),
                ("advancement", ct.c_uint8 * 40), ("history", (ct.c_uint8 * 43) * 8)]


class Combat(ct.Structure):
    _fields_ = [("cities", ct.POINTER(City)), ("limit", WORD), ("alternate", WORD), ("cost", WORD),
                ("losses", WORD * 320), ("count", ct.c_uint), ("army", WORD), ("city", WORD),
                ("won", WORD), ("attacker_losses", WORD), ("defender_losses", WORD), ("contact", Point),
                ("capture_pending", WORD), ("allow_raze", WORD), ("heroes", ct.POINTER(HeroBattleRecords)),
                ("roster_types", ct.c_uint8 * 40)]


class Fighter(ct.Structure):
    _fields_ = [("index", WORD)] + [(n, ct.c_int8) for n in ("type", "grade", "strength", "wounds", "alive", "ship")]


class Battle(ct.Structure):
    _fields_ = [("attackers", Fighter * 8), ("defenders", Fighter * 32),
                ("attacker_count", WORD), ("defender_count", WORD), ("death_count", WORD),
                ("empty", WORD), ("order", ct.c_uint8 * 40)]


class CombatDOS(ComputerDOS):
    def formations(self, lib, r, startup, combat):
        self.alias("battleTerrain", "setup", 0)
        target = Point(40,55)
        tile = target.y*112 + target.x
        for terrain in range(12):
            for flag in (0,0x2000):
                original = r.tiles[tile]
                saved_class = r.classes[1]
                r.classes[1] = terrain
                self.cpu.mem_write(self.map_data+0x711, bytes([terrain]))
                r.tiles[tile] = (original & 0xdf00) | flag | 1
                self.cpu.mem_write(self.tile_base+2*tile, struct.pack("<H", r.tiles[tile]))
                assert self.run("battleTerrain",target.x,target.y) == lib.w2c_combatTerrainClass(ct.byref(r.sys),target)
                r.tiles[tile] = original
                self.cpu.mem_write(self.tile_base+2*tile, struct.pack("<H", original))
                r.classes[1] = saved_class
                self.cpu.mem_write(self.map_data+0x711, bytes([saved_class]))
        # Build an ordered attacking stack and place the neutral defenders on different city squares.
        # Both sides receive the same raw unit table and army records, including tied march grades.
        self.cpu.mem_write(self.side, struct.pack("<h",7))
        r.rules.current_side, r.world.encounter = 7, target
        r.rules.hidden_map = 0
        r.cities[1].owner = 15
        r.world.army_count = 6
        r.write_word(0x181,6)
        self.ai.quest_active[7] = 0
        r.write_word(0x112,combat.limit)
        for i in range(6):
            army = r.armies[i]
            army.position = Point(40,54) if i < 3 else Point(39+i%2,55+i%2)
            army.type, army.owner, army.strength, army.flags = (i+1, 7 if i < 3 else 15, 5+i, 0)
            self.cpu.mem_write(self.pool_seg*16+self.pool_off+22*i, army_bytes(army))
        r.s.leader = ct.pointer(r.armies[0])
        self.cpu.mem_write(self.leader, struct.pack("<HH", self.pool_off, self.pool_seg))
        self.cpu.mem_write(self.map_data+0x157d+65+21, bytes([15]))
        types = (ct.c_uint8 * (29*62)).from_address(ct.addressof(startup.types.contents))
        data = bytearray(types)
        for i in range(6):
            off = next(j*62 for j in range(29) if struct.unpack_from("<h",data,j*62)[0] == i+1)
            for field, value in ((32,i%3),(40,i%2),(50,-(i%2)),(52,0)):
                struct.pack_into("<h",data,off+field,value)
        first = next(j*62 for j in range(29) if struct.unpack_from("<h",data,j*62)[0] == 1)
        fourth = next(j*62 for j in range(29) if struct.unpack_from("<h",data,j*62)[0] == 4)
        for active in (0,1,3):
            placements = (0,3,6) if self.version=="1.11" else (0,1,2)
            for attack_effect in range(5):
                for defend_effect in range(5):
                    struct.pack_into("<h",data,first+52,attack_effect)
                    struct.pack_into("<h",data,fourth+52,defend_effect)
                    types[:] = data
                    self.cpu.mem_write(self.types,bytes(data))
                    self.cpu.mem_write(self.groups,struct.pack("<h",active))
                    self.cpu.mem_write(self.multiple,struct.pack("<h",int(active>1 and self.version!="1.11")))
                    r.s.multiple = active>1 and self.version!="1.11"
                    for j in range(8):
                        r.s.armies[j] = ArmyPtr()
                    self.cpu.mem_write(self.slots, bytes(32))
                    for j in range(active):
                        r.s.armies[placements[j]] = ct.pointer(r.armies[j])
                        self.cpu.mem_write(self.slots+4*placements[j],struct.pack("<HH",self.pool_off+22*j,self.pool_seg))
                    b = Battle()
                    assert lib.w2c_prepareCityBattle(ct.byref(r.turn),ct.byref(b),1)
                    self.run("setup",target.x,target.y)
                    base = 16*self.ds+self.word(self.location("resolve")+0x14)-0x254
                    assert list(self.cpu.mem_read(base+0x364,2)) == [b.attacker_count,b.defender_count]
                    for fighters,count,off in ((b.attackers,b.attacker_count,0),(b.defenders,b.defender_count,8)):
                        for k in range(count):
                            f = fighters[k]
                            assert self.cpu.mem_read(base+0x2ec+off+k,1)[0] == f.type
                            assert self.cpu.mem_read(base+0x33c+off+k,1)[0] == f.strength & 255, (
                                self.version,active,attack_effect,defend_effect,off,k,f.strength,self.cpu.mem_read(base+0x33c+off+k,1)[0])
        print(f"{self.version}: 75 regular city formations and 24 combat terrain cases matched.",flush=True)

    def duels(self, lib, r):
        # The first store in the original resolver clears its death counter. Its DS displacement
        # anchors this edition's battle arrays, which moved between releases.
        entry = self.location("resolve")
        assert self.cpu.mem_read(entry+0x13, 1) == b"\xa2"
        base = 16*self.ds + self.word(entry+0x14) - 0x254
        cases = (([], []), ([0], []), ([], [-1]), ([1], [1]), ([1], [7]), ([15], [1]),
                 ([2,5,1,6], [4,1,1,6,3]), ([15]*8, [6]*32), ([1,6], [3,5,2]))
        count = 0
        for seed in (1, 22, 23, 65535):
            for alternate in (0,1):
                for k, (offence, defence) in enumerate(cases):
                    b = Battle()
                    protected = k == len(cases)-1
                    b.attacker_count, b.defender_count = len(offence), len(defence)
                    for roster, strengths, alive, types, wounds, strength in (
                        (b.attackers, offence, 0x2c4, 0x2ec, 0x314, 0x33c),
                        (b.defenders, defence, 0x2cc, 0x2f4, 0x31c, 0x344)):
                        for i, value in enumerate(strengths):
                            fighter = roster[i]
                            fighter.alive, fighter.wounds, fighter.strength = 1, int(i%3 != 2), value
                            fighter.type = 28 if protected and i == 0 else 1
                            for field, data in ((alive, fighter.alive), (types, fighter.type),
                                                (wounds, fighter.wounds), (strength, fighter.strength)):
                                self.cpu.mem_write(base+field+i, bytes([data & 255]))
                    self.cpu.mem_write(base+0x364, bytes([len(offence), len(defence)]))
                    self.cpu.mem_write(base+0x29a, bytes([0,15]))
                    r.write_word(0x126, alternate)
                    r.write_word(0x12e, protected)
                    r.write_word(0xd0, 0)
                    self.run("srand", seed)
                    rng = Random()
                    lib.w2c_srand(ct.byref(rng), seed)
                    expected = self.run("resolve", instruction_limit=8000000)
                    assert lib.w2c_resolveBattle(ct.byref(b), ct.byref(rng), alternate, protected) == expected
                    assert b.empty == self.word(base+0x252)
                    assert b.death_count == self.cpu.mem_read(base+0x254, 1)[0]
                    assert bytes(b.order[:b.death_count]) == self.cpu.mem_read(base+0x255, b.death_count)
                    for roster, n, alive, wounds in ((b.attackers,len(offence),0x2c4,0x314),
                                                      (b.defenders,len(defence),0x2cc,0x31c)):
                        for i in range(n):
                            assert roster[i].alive == self.cpu.mem_read(base+alive+i,1)[0]
                            assert roster[i].wounds & 255 == self.cpu.mem_read(base+wounds+i,1)[0]
                    equal((self.version, seed, alternate, k), "duel random state", rng, self.cpu.mem_read(self.rng_state,4))
                    count += 1
        print(f"{self.version}: {count} combat resolutions matched the originals, including 8 versus 32 and tutorial hero protection.", flush=True)

    def connect_combat(self, lib, r, rng):
        configure_end(self, self.binary, self.folder)
        self.restore_strategy()
        self.cpu.hook_del(self.battle_hook)
        self.alias("battle", "estimate", 0)
        self.alias("setup", "battle", 0)
        self.alias("resolve", "battle", 1)
        self.alias("aftermath", "battle", 18)
        for name in ("battle", "setup"):
            load_overlay(self, self.binary, self.folder, name, full_segment=True)
        # Sound, animations, debug text, notifications and redraws. Preserve the original combat,
        # loss accounting, city ownership, remaining orders and subsequent side dispatch.
        for i in (3,5,6,7,8,9,10,13,14,15,16,17,19,20,21,22,23,24,25,26,27,28,29):
            self.omit("battle", i)
        self.cpu.mem_write(self.locked_ai, struct.pack("<HH", 7 * ct.sizeof(Player), self.AI_SEG))
        self.cpu.mem_write(self.locked_ai - 4, struct.pack("<HH", 0, self.GRAPH))
        self.reply = lambda job: 1 if job in (2, 5) else 0xffffffff if job == 8 else 0
        combat = Combat()
        heroes = HeroBattleRecords()
        lib.w2c_readHeroBattleRecords(ct.byref(heroes), bytes(r.source))
        combat.heroes = ct.pointer(heroes)
        combat.cities, combat.limit, combat.alternate = r.cities, r.word(0x112), r.word(0x126)
        combat.allow_raze = self.version != "1.11" or r.word(0x114)
        combat.losses[:] = struct.unpack_from("<320h", r.source, 0x1163)
        self.ai.combat = ct.addressof(combat)
        def service(_, event, arg):
            if event in (15, 25, 36):
                return lib.w2c_dice(ct.byref(rng), 1, arg, {15:-1, 25:-2, 36:0}[event])
            return 0
        r.turn.service = Service(service)
        return combat

    def after_opening(self, d, lib, r, startup, world, rng):
        combat = self.connect_combat(lib, r, rng)
        entered = []
        def battle_enter(cpu, address, size, _):
            args = STACK * 16 + cpu.reg_read(UC_X86_REG_SP) + 4
            entered.append(struct.unpack("<3h", cpu.mem_read(args, 6)))
        pc = self.location("battle")
        self.cpu.hook_add(UC_HOOK_CODE, battle_enter, begin=pc, end=pc)
        attack_round = 3 if self.version == "1.11" else 2
        for round_no in range(1, attack_round + 1):
            self.run("endTurn", instruction_limit=220000000)
            lib.w2c_endTurn(ct.byref(r.turn))
            for i in range(r.n):
                r.source[0x157d + 65*i + 21] = r.cities[i].owner
                r.source[0x157d + 65*i + 47] = world.region[i]
            identity = self.version, self.seed, round_no
            r.check(identity)
            equal(identity, "player records", self.ai.player, self.cpu.mem_read(self.AI_SEG * 16, ct.sizeof(self.ai.player)))
            equal(identity, "random", rng, self.cpu.mem_read(self.rng_state, 4))
            equal(identity, "loss statistics", combat.losses, self.cpu.mem_read(self.map_data + 0x1163, 640))
            equal(identity, "diplomacy", r.relations, self.cpu.mem_read(self.map_data + 0x153b, 64))
            assert r.rules.current_side == self.word(self.map_data + 0x110) == 0
            assert r.turn.round == self.word(self.map_data + 0x135) == round_no + 1
        assert entered == [(40,55,1)] and (combat.army, combat.city, combat.count) == (5,1,1)
        won = self.seed == 23
        assert (combat.won, combat.attacker_losses, combat.defender_losses) == (won, int(not won), int(won))
        assert r.cities[1].owner == (7 if won else 15)
        print(f"{self.version} seed {self.seed}: Dragonwood {'captured' if won else 'defended'}; "
              f"human round {r.turn.round}, army pool, cities, map, loss statistics and random state matched.", flush=True)
        if self.seed == 22:
            self.formations(lib, r, startup, combat)
            self.duels(lib, r)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for n in ("library", "research", "install"):
        parser.add_argument(n, type=Path)
    parser.add_argument("--edition", choices=VERSIONS, action="append")
    parser.add_argument("--seed", type=int, choices=(22,23), action="append")
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    lib = ct.CDLL(str(args.library.resolve()))
    for edition in args.edition or VERSIONS:
        folder, digest = VERSIONS[edition]
        binary = (args.research / "references/local-builds" / folder / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(binary).hexdigest() == digest
        for seed in args.seed or (22, 23):
            d = CombatDOS(binary, edition, args.research / "decompilation" / ("classic-" + edition), args.install)
            d.seed = seed
            check(d, lib, args.install / "TUTORIA/TUTORIA.SCN", (args.install / "TERRAIN0/ARMYTYPE.DAT").read_bytes(),
                  seed, 0, d.before_order, d.after_opening)
