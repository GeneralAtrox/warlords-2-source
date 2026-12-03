"""Replay Classic battles on an occupied ruin and a position fortified during the turn."""
import argparse
import ctypes as ct
import hashlib
import itertools
import struct
import tempfile
from pathlib import Path

from unicorn import UC_HOOK_CODE
from compare_dos import Point, VERSIONS
from combat_dos import Battle
from field_combat_dos import check
from hero_combat_dos import compare_hero_records, prepare_battle
from human_combat_dos import HumanDOS
from play_dos import load_parts
from production_dos import army_bytes


def prepare_selection(d):
    prepare_battle(d)
    seg, _ = d.entries["fortifyStationaryArmies"]
    d.entries["defendSelected"] = seg, 0x3b1 if d.version=="1.11" else 0x3a6
    def near_call(parent,index,callee):
        # Late Ghidra labels wrap the program segment at three near calls.
        # PUSH CS; CALL rel16 in the actual executable gives the runtime target.
        site = d.site(parent,index)
        assert bytes(d.cpu.mem_read(site-1,2)) == bytes((0x0e,0xe8))
        offset = (site-seg*16+3+struct.unpack("<h",d.cpu.mem_read(site+1,2))[0]) & 0xffff
        d.entries[callee] = seg,offset
        d.load(callee)
    d.load("defendSelected")
    near_call("defendSelected",1,"nextArmy")
    near_call("nextArmy",2,"findNext")
    select_site = d.site("nextArmy",4)
    dest = (select_site-seg*16+3+struct.unpack("<h",d.cpu.mem_read(select_site+1,2))[0]) & 0xffff
    assert (seg,dest) == d.entries["selectHuman"]
    d.omit("defendSelected",0)
    for i in (0,1,3,5,6,7,8,9,11,12,13,14):
        d.omit("nextArmy",i)


def replay(d, lib, r, world, combat, snapshot, end_turn):
    prepare_selection(d)
    def state(label):
        snapshot(label)
        compare_hero_records(d,r,combat,label)
    def selection(label):
        reset = d.location("resetArmyOrderFlags")
        assert d.cpu.mem_read(reset+102,1) == bytes((0xa3,))
        memory = 16*d.ds + d.word(reset+103)
        assert (d.ai.last_army.x,d.ai.last_army.y) == struct.unpack("<hh",d.cpu.mem_read(memory,4))
        for i,pointer in enumerate([r.s.leader]+list(r.s.armies)):
            actual = d.cpu.mem_read(d.leader if not i else d.slots+4*(i-1),4)
            if pointer:
                index = (ct.addressof(pointer.contents)-ct.addressof(r.armies))//ct.sizeof(r.armies[0])
                assert actual == struct.pack("<HH",d.pool_off+22*index,d.pool_seg)
            else:
                assert actual == bytes(4)
        state(label)
    def move(index, x, y, expected):
        unit = r.armies[index]
        r.s.leader = ct.pointer(unit)
        for i in range(8):
            r.s.armies[i] = ct.pointer(unit) if i == 0 else None
        pointer = struct.pack("<HH",d.pool_off+22*index,d.pool_seg)
        d.cpu.mem_write(d.leader,pointer)
        d.cpu.mem_write(d.slots,pointer+bytes(28))
        d.run("stackMovementMode")
        lib.w2c_stackMovementMode(ct.byref(r.turn))
        assert d.run("moveStack",x,y,1,instruction_limit=25000000) == expected
        assert lib.w2c_moveStack(ct.byref(r.world),Point(x,y),1) == expected
        state(f"army {index} near {x},{y}")
    if d.case == "terrain":
        # Vary local terrain, road, active flag, restored movement and side, using
        # distinct cells so one army cannot fortify a second army's test square.
        cases = list(itertools.product(range(12),(0,8,32),(0,1),(-1,0,1),(2,4)))
        for i in range(12):
            r.classes[i] = i
        r.world.army_count = len(cases)
        r.write_word(0x181,len(cases))
        expected = []
        pool = bytearray()
        for i,(terrain,road,active,extra,side) in enumerate(cases):
            tile = 5*112+i
            a = r.armies[i]
            a.owner,a.flags,a.base_movement,a.points = side,active,12,12+extra
            a.position = Point(tile%112,tile//112)
            r.tiles[tile] = 0x1000 | (side<<8) | terrain
            r.overlay[tile] = road
            expect = side==2 and not active and extra>=0 and (terrain in (1,4,5,7,8,9) or bool(road&31))
            expected.append(bool(expect))
            pool.extend(army_bytes(a))
        d.cpu.mem_write(d.pool_seg*16+d.pool_off,bytes(pool))
        d.cpu.mem_write(d.class_base,bytes(r.classes))
        d.cpu.mem_write(d.tile_base,bytes(r.tiles))
        d.cpu.mem_write(d.visible,bytes(r.overlay))
        d.run("fortifyStationaryArmies",instruction_limit=16000000)
        lib.w2c_fortifyStationaryArmies(ct.byref(r.turn))
        assert bytes(r.tiles) == d.cpu.mem_read(d.tile_base,ct.sizeof(r.tiles))
        assert [bool(r.tiles[5*112+i]&0x2000) for i in range(len(cases))] == expected
        assert d.cpu.mem_read(d.pool_seg*16+d.pool_off,len(pool)) == bytes(pool)
        print(f"{d.version}: {len(cases)} original terrain/road/order/movement/owner fortification cases matched.",flush=True)
        return
    if d.case in ("tutorial-site","tutorial-city"):
        # Two controlled tutorial-context cases. Keep the army, equipment and map
        # from the save; reactivate Roger and enable the tutorial messages.
        x,y = (88,81) if d.case == "tutorial-site" else (104,94)
        move(5,x,y,0)
        r.armies[5].flags |= 1
        d.cpu.mem_write(16*d.pool_seg+d.pool_off+22*5,army_bytes(r.armies[5]))
        r.turn.tutorial = 1
        r.write_word(0x12e,1)
        r.turn.tutorial_flags = 0
        d.cpu.mem_write(d.map_data+0x134,bytes(1))
        for _ in range(2):
            assert d.run("nextArmy",instruction_limit=14000000) == lib.w2c_selectNextArmy(ct.byref(r.turn)) == 1
            assert r.turn.tutorial_flags == d.cpu.mem_read(d.map_data+0x134,1)[0] == (0x88 if x==88 else 0x18)
            selection("tutorial selected the hero")
        print(f"{d.version}, {d.case}: first and repeated selection matched.",flush=True)
        return
    if d.case == "next":
        # The unmodified save contains enough active armies to exercise equal-distance
        # ties, selecting from the same square last and clearing the exhausted pass.
        # Side 2's thirteen stationed armies are all already defending.
        assert d.run("nextArmy") == lib.w2c_selectNextArmy(ct.byref(r.turn)) == 1
        assert not r.s.leader
        selection("stock side 2 has no active army")
        end_turn(21,4)
        own = [i for i,a in enumerate(r.armies[:r.world.army_count]) if a.owner == 4 and a.position.x>=0]
        wrapped = False
        for order in range(2*len(own)):
            before = sum(bool(r.armies[i].flags & 0x200) for i in own)
            assert d.run("nextArmy",instruction_limit=10000000) == 1
            assert lib.w2c_selectNextArmy(ct.byref(r.turn))
            selection("next available army")
            after = sum(bool(r.armies[i].flags & 0x200) for i in own)
            if after < before:
                wrapped = True
                break
        assert wrapped
        # Explicit capacity boundary: put all current units on defend orders. Leave
        # their reserve/visited fields intact to check what a no-candidate call writes.
        for i in own:
            r.armies[i].flags &= ~1
            d.cpu.mem_write(16*d.pool_seg+d.pool_off+22*i,army_bytes(r.armies[i]))
        assert d.run("nextArmy") == lib.w2c_selectNextArmy(ct.byref(r.turn)) == 1
        assert not r.s.leader
        selection("no available unit")
        assert not d.run("defendSelected") and not lib.w2c_defendSelectedArmies(ct.byref(r.turn))
        print(f"{d.version}: {order+1} next-army orders crossed the reset and empty selection matched.",flush=True)
        return
    if d.case == "site":
        x,y = 88,81
        move(5,x,y,0)
        end_turn(21,4)
        move(125,x,y,3)
        handoff = (21,6)
    else:
        x,y = 91,87
        end_turn(21,4)
        d.run("selectHuman", d.pool_off+22*25, d.pool_seg, instruction_limit=14000000)
        lib.w2c_selectArmyGroup(ct.byref(r.turn),ct.byref(r.armies[25]))
        assert r.world.group_count == d.word(d.groups) == 7
        assert d.run("defendSelected", instruction_limit=22000000) == 1
        assert lib.w2c_defendSelectedArmies(ct.byref(r.turn))
        selection("defend order and automatically select next army")
        assert all(not r.armies[i].flags & 1 for i in (25,45,74,114,125,159,175))
        for round_no,side in ((21,6),(22,0),(22,2),(22,4),(22,6),(23,0),(23,2)):
            end_turn(round_no,side)
        move(5,x,y,3)
        handoff = (23,4)
    tile = y*112+x
    before = r.tiles[tile]
    site = d.case == "site"
    assert before == (0x520c if site else 0x3440)
    formation = Battle()
    assert lib.w2c_prepareLandBattle(ct.byref(r.turn),ct.byref(formation),-1)
    portable_strengths = tuple(tuple(roster[i].strength for i in range(count)) for roster,count in
                               ((formation.attackers,formation.attacker_count),(formation.defenders,formation.defender_count)))
    formations = []
    base = 16*d.ds+d.word(d.location("resolve")+0x14)-0x254
    def read_roster(cpu,pc,size,data):
        counts = tuple(cpu.mem_read(base+0x364,2))
        formations.append(tuple(tuple(cpu.mem_read(base+0x33c+offset,count))
                                for count,offset in zip(counts,(0,8))))
    address = d.location("resolve")
    d.cpu.hook_add(UC_HOOK_CODE,read_roster,begin=address,end=address)
    d.run("humanAttack",x,y,instruction_limit=34000000)
    assert lib.w2c_attackHostileArmy(ct.byref(r.turn))
    state("battle result")
    assert formations == [portable_strengths] == ([((7,),(15,))] if site else [((15,),(6,6,6,6,8,8,8))])
    losses = {(True,1):(0,1,0), (True,24):(1,0,1), (False,1):(1,0,7), (False,2):(0,1,4)}
    assert (combat.won,combat.attacker_losses,combat.defender_losses) == losses[site,d.seed]
    if site and combat.won:
        assert all((r.items[i].location,r.items[i].x,r.items[i].y) == (1,88,81)
                   for i in (2,4,6,8,9,17,18,19,21))
    if not site:
        assert bool(r.tiles[tile] & 0x2000) != bool(combat.won)
    print(f"{d.version}, {d.case}, seed {d.seed}: original rosters, losses and terrain flags matched.",flush=True)
    end_turn(*handoff)
    state("next player")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("library","research","install","save"):
        parser.add_argument(arg,type=Path)
    parser.add_argument("--edition",choices=VERSIONS,action="append")
    parser.add_argument("--case",choices=("next","site","fort","tutorial-site","tutorial-city","terrain"),action="append")
    args=parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    saved=args.save.read_bytes()
    assert hashlib.sha256(saved).hexdigest()=="8bbbff56f905335108156dc85fa56318be0c9640462778d7315a59745fc72979"
    lib=ct.CDLL(str(args.library.resolve()))
    types=(args.install/"TERRAIN0/ARMYTYPE.DAT").read_bytes()
    with tempfile.TemporaryDirectory() as tmp:
        path=Path(tmp)/"ROUND.SCN"
        pool=load_parts(saved,path)
        for v in args.edition or VERSIONS:
            folder,digest=VERSIONS[v]
            binary=(args.research/"references/local-builds"/folder/"WARLORD2.EXE").read_bytes()
            assert hashlib.sha256(binary).hexdigest()==digest
            for case,seed in (("terrain",1),("next",1),("site",1),("site",24),("fort",1),("fort",2),
                              ("tutorial-site",1),("tutorial-city",1)):
                if args.case and case not in args.case:
                    continue
                d=HumanDOS(binary,v,args.research/"decompilation"/("classic-"+v),args.install)
                d.case,d.seed=case,seed
                check(d,lib,path,pool,saved,types,seed,encounter=replay)
