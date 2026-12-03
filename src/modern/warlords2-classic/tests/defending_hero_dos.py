"""Compare both human turns of a seven-army counterattack on the WC97 hero."""
import argparse
import ctypes as ct
import hashlib
import struct
import tempfile
from pathlib import Path

from compare_dos import Point, VERSIONS, WORD
from field_combat_dos import check
from hero_combat_dos import compare_hero_records, prepare_battle
from human_combat_dos import HumanDOS
from play_dos import load_parts


def city_vectors(d, lib, r, target):
    segment = 0x9800
    original = bytes(d.cpu.mem_read(16 * segment, 204))
    d.cpu.mem_write(16 * segment, bytes([0xa5])*204)
    d.run("vectors", target & 0xffff, 0,segment,202,segment)
    count = d.word(16 * segment + 202)
    buffer = (WORD * 100)(*([-23131]*100))
    assert lib.w2c_citiesVectoringTo(ct.byref(r.turn),target,buffer) == count
    assert bytes(buffer) == d.cpu.mem_read(16 * segment,200), (d.version,target)
    d.cpu.mem_write(16 * segment, original)
    return list(buffer[:count])


def replay(d, lib, r, world, combat, snapshot, end_turn):
    del world
    prepare_battle(d)
    def compare(label):
        snapshot(label)
        compare_hero_records(d,r,combat,label)
    hero = r.armies[5]
    ptr = d.pool_off + 22*5, d.pool_seg
    d.run("selectHuman",*ptr,instruction_limit=12000000)
    lib.w2c_selectArmyGroup(ct.byref(r.turn),ct.byref(hero))
    if d.party:
        d.run("keyboardStep",6,instruction_limit=25000000)
        assert lib.w2c_stepSelectedGroup(ct.byref(r.turn),6) == 0
    else:
        r.s.leader = ct.pointer(hero)
        for i in range(8):
            r.s.armies[i] = ct.pointer(hero) if i == 0 else None
        pair = struct.pack("<HH", *ptr)
        d.cpu.mem_write(d.leader,pair)
        d.cpu.mem_write(d.slots,pair + bytes(28))
        d.run("stackMovementMode")
        lib.w2c_stackMovementMode(ct.byref(r.turn))
        assert d.run("moveStack",90,86,1,instruction_limit=24000000) == 0
        assert lib.w2c_moveStack(ct.byref(r.world),Point(90,86),1) == 0
    compare("hero west of city")
    end_turn(21,4)
    original_experience = combat.heroes.contents.advancement[1]
    active = [j for j,c in enumerate(r.cities[:r.n]) if c.owner == 4]
    assert len(active) >= 3
    if d.vectors:
        # Add two allied city orders to the standard and one to an actual city,
        # after the normal side startup. The other three cases keep the stock save.
        for j,city in enumerate(active[:3]):
            q = r.queues[city]
            q.vectoring = 1
            q.target = Point(-2,-2) if j < 2 else r.cities[active[0]].position
            d.cpu.mem_write(d.map_data+0x157d+65*city+49,struct.pack("<hhh",1,q.target.x,q.target.y))
    sources = city_vectors(d,lib,r,-2)
    assert sources == city_vectors(d,lib,r,100) == city_vectors(d,lib,r,107)
    if d.vectors:
        assert set(active[:2]).issubset(sources)
        assert active[2] in city_vectors(d,lib,r,active[0])
    for i in range(r.n):
        city_vectors(d,lib,r,i)
    lead = r.armies[25]
    d.run("selectHuman",d.pool_off+22*25,d.pool_seg,instruction_limit=15000000)
    lib.w2c_selectArmyGroup(ct.byref(r.turn),ct.byref(lead))
    assert r.world.group_count == d.word(d.groups) == 7
    compare("side 4 selects its garrison")
    if d.prior_hero:
        # A previous eight-army battle can leave its last attacker's type
        # outside the seven slots that this formation overwrites.
        base = d.ds * 16 + d.word(d.location("resolve") + 0x14) - 0x254
        combat.roster_types[7] = 28
        d.cpu.mem_write(base + 0x2ec + 7, bytes([28]))
    d.run("keyboardStep",7,instruction_limit=30000000)
    assert lib.w2c_stepSelectedGroup(ct.byref(r.turn),7) == 3
    compare("after the counterattack")
    assert (combat.attacker_losses,combat.defender_losses) == d.losses
    if combat.won:
        assert combat.heroes.contents.active[1] == 0
        assert city_vectors(d,lib,r,-2) == []
        if d.vectors:
            assert all((r.queues[i].vectoring,r.queues[i].target.x,r.queues[i].target.y) == (0,-1,-1)
                       for i in active[:2])
            assert active[2] in city_vectors(d,lib,r,active[0])
    else:
        # The DOS defender loop indexes the attacker's type array at this ordinal.
        expected = original_experience + (4 if d.prior_hero else 0)
        assert combat.heroes.contents.active[1] and combat.heroes.contents.advancement[1] == expected
    end_turn(21,6)
    compare("side 6 handoff")
    print(f"{d.version}, seed {d.seed}, {'party' if d.party else 'solo'}, "
          f"{'controlled vectors' if d.vectors else 'prior hero' if d.prior_hero else 'stock'}: "
          f"{d.losses} losses, side 6 matched.",flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("library","research","install","save"):
        parser.add_argument(name,type=Path)
    parser.add_argument("--edition",choices=VERSIONS,action="append")
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    saved = args.save.read_bytes()
    assert hashlib.sha256(saved).hexdigest() == "8bbbff56f905335108156dc85fa56318be0c9640462778d7315a59745fc72979"
    lib = ct.CDLL(str(args.library.resolve()))
    types = (args.install/"TERRAIN0/ARMYTYPE.DAT").read_bytes()
    with tempfile.TemporaryDirectory() as temp:
        path = Path(temp)/"ROUND.SCN"
        pool = load_parts(saved,path)
        for v in args.edition or VERSIONS:
            directory,digest = VERSIONS[v]
            binary = (args.research/"references/local-builds"/directory/"WARLORD2.EXE").read_bytes()
            assert hashlib.sha256(binary).hexdigest() == digest
            for party,seed,vectors,prior,losses in ((True,1,False,False,(7,3)),(False,1,False,False,(7,0)),
                                                    (False,2,False,False,(3,1)),(False,2,True,False,(3,1)),
                                                    (True,1,False,True,(7,3))):
                d = HumanDOS(binary,v,args.research/"decompilation"/("classic-"+v),args.install)
                d.party,d.seed,d.vectors,d.prior_hero,d.losses = party,seed,vectors,prior,losses
                check(d,lib,path,pool,saved,types,seed,encounter=replay)
