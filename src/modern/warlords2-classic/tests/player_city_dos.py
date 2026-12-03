"""Execute human sieges of Sydney and Garmisch-P in all three Classic DOS releases."""
import argparse
import ctypes as ct
import hashlib
import struct
import tempfile
from pathlib import Path

from compare_dos import VERSIONS
from field_combat_dos import check
from hero_combat_dos import compare_hero_records, prepare_battle
from human_combat_dos import CHOICES, HumanDOS
from play_dos import load_parts
from production_dos import army_bytes


def compare_city_state(d, r, world, combat, snapshot, label):
    for i in range(r.n):
        row = 0x157d + 65*i
        r.source[row+20] = d.ai.defence[i]
        r.source[row+21] = r.cities[i].owner
        r.source[row+22:row+26] = bytes(r.queues[i].units)
        r.source[row+47] = world.region[i]
    snapshot(label)
    compare_hero_records(d,r,combat,label)


def siege(d, lib, r, world, combat, snapshot, end_turn):
    prepare_battle(d)
    def select(index):
        d.run("selectHuman",d.pool_off+22*index,d.pool_seg,instruction_limit=15000000)
        lib.w2c_selectArmyGroup(ct.byref(r.turn),ct.byref(r.armies[index]))
        assert r.world.group_count == d.word(d.groups)
    def compare(label):
        compare_city_state(d, r, world, combat, snapshot, label)
    # The positive-loot path formats a dialog. Leave the historical balance
    # transfer, the city takeover and all three ownership scans executable.
    for i in (21,22,23):
        d.omit("aftermath",i)
    if d.city == 30:
        select(5)
        d.run("keyboardStep",6,instruction_limit=24000000)
        assert lib.w2c_stepSelectedGroup(ct.byref(r.turn),6) == 0
    end_turn(21,4)
    if d.funds:
        r.turn.gold[2] = 4000
        r.turn.gold[4] = 29999
        for side in (2,4):
            r.write_word(0x185+20*side,r.turn.gold[side])
        arriving = [i for i,army in enumerate(r.armies[:r.world.army_count])
                    if army.position.x < 0 and army.owner == 255][:2]
        assert len(arriving) == 2
        for i,owner in zip(arriving,(2,4)):
            army = r.armies[i]
            army.owner, army.type, army.orders, army.vector, army.arrival = owner,3,1,2*d.city,4
            d.cpu.mem_write(16*d.pool_seg+d.pool_off+22*i,army_bytes(army))
        donor = next(i for i,c in enumerate(r.cities[:r.n]) if c.owner == 2 and i != d.city)
        queue = r.queues[donor]
        queue.vectoring,queue.target = 1,r.cities[d.city].position
        d.cpu.mem_write(d.map_data+0x157d+65*donor+49,struct.pack("<hhh",1,queue.target.x,queue.target.y))
    before = tuple(r.turn.gold)
    owned = r.turn.cities_owned[2]
    select(25 if d.city == 30 else 56)
    direction = 0 if d.city == 30 else 6
    if d.action == "treaty":
        world.diplomacy = 1
        r.write_word(0x11c,1)
        r.relations[4*8+2] = 1
        d.cpu.mem_write(d.map_data+0x153b+4*8+2,bytes([1]))
    compare("city contact")
    d.run("keyboardStep",direction,instruction_limit=35000000)
    assert lib.w2c_stepSelectedGroup(ct.byref(r.turn),direction) == 5
    compare("after the siege")
    if d.action == "treaty":
        assert not combat.count and not d.menu_entries and tuple(r.turn.gold) == before
    else:
        won = d.action != "defeat"
        assert bool(combat.won) == won
        assert bool(combat.capture_pending) == bool(d.menu_entries) == won
        if won:
            assert r.cities[d.city].owner == 4 and r.turn.cities_owned[2] == owned-1
            loot = max(0,before[2]//max(1,owned)//2)
            credited = before[4] + loot
            if d.version == "1.11":
                credited = min(30000,credited)
            assert (r.turn.gold[4],r.turn.gold[2]) == (credited,before[2]-2*loot)
            if d.funds:
                assert r.armies[arriving[0]].owner == 255 and r.armies[arriving[1]].owner == 4
                assert (queue.vectoring,queue.current,queue.remaining,queue.target.x,queue.target.y) == (0,-1,0,0,0)
            assert d.run("valuePillage",d.city) == lib.w2c_cityPillageValue(ct.byref(r.turn),d.city)
            assert d.run("valueSack",d.city) == lib.w2c_citySackValue(ct.byref(r.turn),d.city)
            d.run(d.action,instruction_limit=14000000)
            assert lib.w2c_finishConquest(ct.byref(r.turn),d.city,CHOICES.index(d.action))
            compare("after "+d.action)
        else:
            assert combat.attacker_losses == 5 and r.cities[d.city].owner == 2 and tuple(r.turn.gold) == before
    end_turn(21,6)
    compare("human side 6 handoff")
    print(f"{d.version}, city {d.city}, seed {d.seed}, {d.action}{' with treasury' if d.funds else ''}: "
          f"army, city, treasury, strategy and next player matched.",flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("library","research","install","save"):
        parser.add_argument(name,type=Path)
    parser.add_argument("--edition",choices=VERSIONS,action="append")
    args=parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    saved=args.save.read_bytes()
    assert hashlib.sha256(saved).hexdigest() == "8bbbff56f905335108156dc85fa56318be0c9640462778d7315a59745fc72979"
    lib=ct.CDLL(str(args.library.resolve()))
    types=(args.install/"TERRAIN0/ARMYTYPE.DAT").read_bytes()
    with tempfile.TemporaryDirectory() as temp:
        path=Path(temp)/"ROUND.SCN"
        pool=load_parts(saved,path)
        for v in args.edition or VERSIONS:
            directory,digest=VERSIONS[v]
            binary=(args.research/"references/local-builds"/directory/"WARLORD2.EXE").read_bytes()
            assert hashlib.sha256(binary).hexdigest()==digest
            cases=[(12,17,choice,False) for choice in CHOICES]
            cases += [(12,1,"defeat",False),(30,1,"pillage",False),(12,17,"occupy",True),(12,17,"treaty",False)]
            for city,seed,action,funds in cases:
                d=HumanDOS(binary,v,args.research/"decompilation"/("classic-"+v),args.install)
                d.city,d.seed,d.action,d.funds=city,seed,action,funds
                check(d,lib,path,pool,saved,types,seed,encounter=siege)
