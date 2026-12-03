"""Replay the tournament hero's field battle south of Garmisch-P in the DOS originals."""
import argparse
import ctypes as ct
import hashlib
import struct
import tempfile
from pathlib import Path
from unicorn import UC_HOOK_CODE

from compare_dos import Point, VERSIONS
from combat_dos import Battle
from field_combat_dos import check
from hero_inventory_dos import ITEM_SEG, KEYBOARD
from human_combat_dos import HumanDOS
from play_dos import load_parts


def prepare_battle(d):
    for name, caller, index in (("exp", "aftermath", 9), ("history", "aftermath", 6),
                                ("heroDrops", "aftermath", 7), ("vectors", "heroDrops", 2)):
        d.alias(name, caller, index)
        d.load(name)
    d.alias("medals", "humanAttack", 38)
    # Retain game_turn, both random rolls, army_add_strength and every state write.
    for i in range(4, len(d.edges_from("medals"))):
        d.omit("medals", i)
    table = 0xd7a if d.version == "1.11" else 0xce4
    assert struct.unpack("<10h", d.cpu.mem_read(d.ds * 16 + table, 20)) == (0,0,0,0,1,1,1,2,2,3)
    segment, ip = KEYBOARD[d.version]
    d.entries["keyboardStep"] = segment - 0x1000, ip
    d.alias("issueMove", "keyboardStep", 1)
    for i in (2,6,7,8,10,11,12,13):
        d.omit("issueMove", i)


def compare_hero_records(d, r, combat, label):
    heroes = combat.heroes.contents
    for offset, block in ((0x543,heroes.active),(0x5e3,heroes.advancement),(0x13e3,heroes.history)):
        assert bytes(block) == d.cpu.mem_read(d.map_data + offset, ct.sizeof(block)), (d.version,label,offset)
    for i, item in enumerate(r.items):
        record = struct.pack("<bbbhhh", item.power, item.amount, item.location, item.carrier, item.x, item.y)
        assert record == d.cpu.mem_read(d.map_data + 0xce9 + 29*i + 20,9), (d.version,label,i)


def replay(d, lib, r, world, combat, snapshot, end_turn):
    del world
    prepare_battle(d)
    hero = r.armies[5]
    enemy = [i for i, a in enumerate(r.armies) if (a.position.x,a.position.y,a.owner) == (91,87,4)]
    assert enemy == [25,45,74,114,125,159,175]
    assert (hero.type, hero.experience, hero.position.x, hero.position.y) == (28,1,91,86)
    carried = [i for i, item in enumerate(r.items) if item.location == 3 and item.carrier == 5]
    assert carried == [2,4,6,8,9,17,18,19,21]
    address = d.pool_off + 22 * 5, d.pool_seg
    if not d.solo and d.seed == 42:
        # Verify the two scalar helpers on copies of the record fields and
        # restore the tournament values before the player gives any order.
        raw = d.pool_seg * 16 + address[0] + 8
        strength = hero.strength
        d.alias("addStrength", "medals", 3)
        for value, delta in ((8,1),(9,1),(15,-2),(-2,1),(127,1),(-128,-1)):
            hero.strength = value
            d.cpu.mem_write(raw, struct.pack("b",value))
            d.run("addStrength", *address, delta & 0xffff)
            lib.w2c_addArmyStrength(ct.byref(hero), ct.c_int8(delta))
            assert (hero.strength & 255) == d.cpu.mem_read(raw,1)[0]
        hero.strength = strength
        d.cpu.mem_write(raw, struct.pack("b",strength))
        records = combat.heroes.contents
        original = records.advancement[1]
        for rank in range(4):
            for experience, gain in ((0,-1),(0,0),(14,1),(29,2),(59,1),(59,7),(60,1)):
                records.advancement[1] = (experience << 2) | rank
                d.cpu.mem_write(d.map_data+0x5e4,bytes([records.advancement[1]]))
                d.run("exp", *address, gain & 0xffff)
                lib.w2c_addHeroExperience(ct.byref(records),ct.byref(hero),ct.c_int16(gain))
                assert records.advancement[1] == d.cpu.mem_read(d.map_data+0x5e4,1)[0]
        records.advancement[1] = original
        d.cpu.mem_write(d.map_data+0x5e4,bytes([original]))
    d.run("selectHuman", *address, instruction_limit=20000000)
    lib.w2c_selectArmyGroup(ct.byref(r.turn), ct.byref(hero))
    assert d.word(d.groups) == r.world.group_count == 8
    def compare(label):
        snapshot(label)
        compare_hero_records(d, r, combat, label)
    compare("hero at Garmisch-P")
    if d.disarm:
        seg, _, ip, _ = ITEM_SEG[d.version]
        d.entries["drop"] = seg - 0x1000, ip
        d.load("drop")
        for i in (2,4,6,8,18,19):
            d.run("drop",*address,i)
            assert lib.w2c_dropHeroItem(ct.byref(r.turn),5,i)
            carried.remove(i)
        compare("six items left in Garmisch-P")
    if d.solo:
        # The single portrait leaves the other seven units in the city.
        for i in range(8):
            r.s.armies[i] = ct.pointer(hero) if i == 0 else None
        r.s.leader = ct.pointer(hero)
        pair = struct.pack("<HH", *address)
        d.cpu.mem_write(d.slots, pair + bytes(28))
        d.cpu.mem_write(d.leader, pair)
        d.run("stackMovementMode")
        lib.w2c_stackMovementMode(ct.byref(r.turn))
        assert d.run("moveStack",91,87,1,instruction_limit=20000000) == 3
        assert lib.w2c_moveStack(ct.byref(r.world),Point(91,87),1) == 3
        compare("solo contact")
    # Capture the untouched original lists and strengths at the resolver entry.
    previous = Point(r.world.encounter.x, r.world.encounter.y)
    r.world.encounter = Point(91,87)
    formation = Battle()
    assert lib.w2c_prepareLandBattle(ct.byref(r.turn),ct.byref(formation),-1)
    r.world.encounter = previous
    base = 16*d.ds + d.word(d.location("resolve")+0x14) - 0x254
    entries = []
    def check_rosters(cpu, pc, size, context):
        entries.append(pc)
        for offset, fighters, count in ((0,formation.attackers,formation.attacker_count),
                                        (8,formation.defenders,formation.defender_count)):
            assert count == cpu.mem_read(base + 0x364 + int(offset != 0),1)[0]
            for i in range(count):
                f = fighters[i]
                index = (d.word(base + 0x366 + 4*(offset+i)) - d.pool_off) // 22
                assert (f.index,f.type,f.strength) == (index,cpu.mem_read(base+0x2ec+offset+i,1)[0],
                                                       cpu.mem_read(base+0x33c+offset+i,1)[0])
    pc = d.location("resolve")
    d.cpu.hook_add(UC_HOOK_CODE,check_rosters,begin=pc,end=pc)
    if d.solo:
        d.run("humanAttack",91,87,instruction_limit=28000000)
        assert lib.w2c_attackHostileArmy(ct.byref(r.turn))
    else:
        d.run("keyboardStep",4,instruction_limit=28000000)
        assert lib.w2c_stepSelectedGroup(ct.byref(r.turn),4) == 3
    assert len(entries) == 1
    compare("battle result")
    if combat.won:
        assert combat.heroes.contents.advancement[1] == 154
        assert all(r.items[i].location == 3 and r.items[i].carrier == 5 for i in carried)
    else:
        assert combat.heroes.contents.active[1] == 0
        assert all((r.items[i].location,r.items[i].carrier,r.items[i].x,r.items[i].y) == (1,0,91,87) for i in carried)
    assert (combat.attacker_losses,combat.defender_losses) == d.losses
    if not d.solo and d.seed == 4:
        assert r.armies[26].experience == 1
    end_turn(21,4)
    compare("round 21 handoff")
    print(f"{d.version}, {'solo' if d.solo else 'party'}, seed {d.seed}: {d.losses} losses and next human turn matched.", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("library", "research", "install", "save"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--edition", choices=VERSIONS, action="append")
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    saved = args.save.read_bytes()
    assert hashlib.sha256(saved).hexdigest() == "8bbbff56f905335108156dc85fa56318be0c9640462778d7315a59745fc72979"
    lib = ct.CDLL(str(args.library.resolve()))
    types = (args.install / "TERRAIN0/ARMYTYPE.DAT").read_bytes()
    with tempfile.TemporaryDirectory() as temp:
        path = Path(temp) / "ROUND.SCN"
        pool = load_parts(saved,path)
        for version in args.edition or VERSIONS:
            directory, digest = VERSIONS[version]
            binary = (args.research / "references/local-builds" / directory / "WARLORD2.EXE").read_bytes()
            assert hashlib.sha256(binary).hexdigest() == digest
            for solo, seed, disarm, losses in ((False,42,False,(1,7)),(False,4,False,(4,7)),
                                               (True,1,False,(0,7)),(True,2,False,(1,4)),
                                               (True,1,True,(1,2))):
                d = HumanDOS(binary,version,args.research / "decompilation" / ("classic-"+version),args.install)
                d.solo, d.seed, d.disarm, d.losses = solo, seed, disarm, losses
                check(d,lib,path,pool,saved,types,seed,encounter=replay)
