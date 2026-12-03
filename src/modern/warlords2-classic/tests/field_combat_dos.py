"""Replay a human attack on five hostile armies using the original WC97 Round A save."""
import argparse
import ctypes as ct
import hashlib
import struct
import tempfile
from pathlib import Path

from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_SP
from compare_dos import Point, STACK, VERSIONS
from computer_dos import Computer, equal
from combat_dos import Battle
from gameplay_dos import CELLS, U8
from human_combat_dos import HumanDOS
from play_dos import load_parts, restore_save
from overlay_dos import load_overlay


def field_formations(d, lib, r, records):
    # The natural battle supplies the two real rosters. Vary only terrain and army abilities,
    # returning the original data before the player issues the attack.
    raw = bytes(records)
    terrain_id = r.tiles[78 * 112 + 101] & 255
    real_terrain = r.classes[terrain_id]
    offsets = {struct.unpack_from("<h", raw, i * 62)[0]: i * 62 for i in range(29)}
    base = 16*d.ds+d.word(d.location("resolve")+0x14)-0x254
    fleet = [8, 56, 88, 139, 144, 180]
    flags = [r.armies[i].flags for i in fleet]
    pool = d.pool_seg * 16 + d.pool_off
    for terrain in (0, 4, 5, 2, 3):
        r.classes[terrain_id] = terrain
        d.cpu.mem_write(d.class_base+terrain_id, bytes([terrain]))
        if terrain in (2, 3):
            for j, (i, original) in enumerate(zip(fleet, flags)):
                value = original | 0x1000 if (terrain == 2 or j % 2) else original
                r.armies[i].flags = value
                d.cpu.mem_write(pool + 22 * i + 12, struct.pack("<H", value))
        for attack_effect in range(5):
            for defend_effect in range(5):
                data = bytearray(raw)
                for kind, effect, modifier in ((18,attack_effect,1),(3,defend_effect,2),(1,0,0)):
                    offset = offsets[kind]
                    for index in range(4):
                        struct.pack_into("<h",data,offset+32+2*index,index-modifier)
                        struct.pack_into("<h",data,offset+40+2*index,index+modifier)
                    struct.pack_into("<hh",data,offset+50,-modifier,effect)
                records[:] = data
                d.cpu.mem_write(d.types,bytes(data))
                battle = Battle()
                assert lib.w2c_prepareLandBattle(ct.byref(r.turn),ct.byref(battle),-1)
                d.run("setup",101,78)
                assert (battle.attacker_count,battle.defender_count)==(1,5)
                for roster,count,offset in ((battle.attackers,1,0),(battle.defenders,5,8)):
                    for i in range(count):
                        assert d.cpu.mem_read(base+0x2ec+offset+i,1)[0]==roster[i].type
                        assert d.cpu.mem_read(base+0x33c+offset+i,1)[0]==roster[i].strength & 255, (
                            d.version,terrain,attack_effect,defend_effect,offset,i,roster[i].strength)
                        assert d.cpu.mem_read(base+0x29c+offset+i,1)[0] == roster[i].ship
    records[:] = raw
    r.classes[terrain_id] = real_terrain
    d.cpu.mem_write(d.types,raw)
    d.cpu.mem_write(d.class_base+terrain_id,bytes([real_terrain]))
    for i, value in zip(fleet, flags):
        r.armies[i].flags = value
        d.cpu.mem_write(pool + 22 * i + 12, struct.pack("<H", value))
    print(f"{d.version}: 125 field formations matched on land and water.", flush=True)


def check(d, lib, path, pool, saved, types, seed, group=False, encounter=None,
          initial_turns=((20,6),(21,0),(21,2)), naval=0):
    r, world, rng, random_address = restore_save(
        d.version, lib, d, d.binary, d.folder, path, pool, types, saved[86501:103973], seed)
    d.ai = Computer()
    ai = d.ai
    r.turn.computer = ct.addressof(ai)
    ai.rng, ai.grades = ct.pointer(rng), r.strength
    records = (U8 * len(types)).from_buffer_copy(types)
    d.cpu.mem_write(d.types, types)
    ai.records = records
    defence = (U8 * r.n)(*(r.source[0x157d + 65*i + 20] for i in range(r.n)))
    ai.defence = defence
    for side in range(8):
        ai.quest_active[side] = r.word(0x1103 + 12 * side)
    # These are the eight real player records read by the DOS loader after two embedded files.
    offset = 103973
    for _ in range(2):
        offset += 4 + struct.unpack_from("<I", saved, offset)[0]
    assert len(saved) - offset == ct.sizeof(ai.player) + 1200
    players = saved[offset:offset+ct.sizeof(ai.player)]
    ct.memmove(ct.addressof(ai.player), players, len(players))
    combat = d.connect_combat(lib, r, rng)
    d.prepare_human()
    d.alias("recordField", "humanAttack", 15)
    # The two near calls lock and release the defending player within the same overlay.
    load_overlay(d,d.binary,d.folder,"recordField",full_segment=True)
    restore_addresses = {"1.02":0x623c,"1.02a":0x61ff,"1.11":0x6470}
    d.entries["readSavedOpponents"] = restore_addresses[d.version]-0x1000,0xdff
    d.load("readSavedOpponents")
    d.cpu.mem_write(d.AI_SEG*16,bytes([0xa5])*len(players))
    d.cpu.mem_write(d.ready_ai+2,struct.pack("<HH",1,0))
    d.cpu.mem_write(d.locked_ai-0x28,struct.pack("<HH",0,d.GRAPH))
    lengths = []
    def read_block(cpu,pc,size,data):
        nonlocal offset
        fd,off,seg,n = struct.unpack("<4H",cpu.mem_read(STACK*16+cpu.reg_read(UC_X86_REG_SP),8))
        assert fd==7 and seg in (d.GRAPH,d.AI_SEG)
        lengths.append(n)
        cpu.mem_write(16*seg+off,saved[offset:offset+n])
        offset += n
        cpu.reg_write(UC_X86_REG_AX,n)
    for i in (1,4):
        d.omit("readSavedOpponents",i,read_block)
    d.run("readSavedOpponents",7)
    assert offset==len(saved) and lengths==[1068]*8+[1200]
    equal(d.version,"all original player reads",ai.player,d.cpu.mem_read(d.AI_SEG*16,len(players)))
    assert d.cpu.mem_read(d.GRAPH*16,1200)==saved[-1200:]

    def snapshot(label):
        identity = d.version, seed, label
        r.check(identity)
        equal(identity,"losses",combat.losses,d.cpu.mem_read(d.map_data+0x1163,640))
        equal(identity,"AI players",ai.player,d.cpu.mem_read(d.AI_SEG*16,len(players)))
        equal(identity,"random",rng,d.cpu.mem_read(random_address,4))
        equal(identity,"diplomacy",r.relations,d.cpu.mem_read(d.map_data+0x153b,64))
        equal(identity,"scores",r.turn.score,d.cpu.mem_read(d.map_data+0x10e3,16))
        equal(identity,"overlay",r.overlay,d.cpu.mem_read(d.visible,CELLS))
        equal(identity,"exploration",ct.string_at(world.explored,CELLS),d.cpu.mem_read(d.FOG*16+512,CELLS))
        equal(identity,"map center",world.viewport,d.cpu.mem_read(d.map_data+0x17d,4))
        assert (r.s.viewport.x,r.s.viewport.y) == (d.word(d.map_data+0x177),d.word(d.map_data+0x175))
    def end_turn(round_no, side):
        d.run("endTurn", instruction_limit=40000000)
        lib.w2c_endTurn(ct.byref(r.turn))
        assert r.turn.round == d.word(d.map_data+0x135) == round_no and r.rules.current_side == d.word(d.side) == side
        snapshot("turn " + str(side))
    for round_no, side in initial_turns:
        end_turn(round_no,side)
    if encounter:
        encounter(d,lib,r,world,combat,snapshot,end_turn)
        return
    unit = r.armies[8]
    assert (unit.owner,unit.position.x,unit.position.y) == (2,100,78)
    targets = [i for i,a in enumerate(r.armies) if (a.position.x,a.position.y,a.owner)==(101,78,4)]
    assert targets == [56,88,139,144,180]
    pointer = struct.pack("<HH", d.pool_off+22*8,d.pool_seg)
    if group:
        assert [r.armies[i].reserved for i in (8,10,35)] == [1,1,1]
        # The inferred keyboard prototype takes a direction word at BP+6. The game
        # passes addresses of both coordinates to the same recovered direction routine.
        keyboard = {"1.02":(0x1c8c,0x041f),"1.02a":(0x1c98,0x041b),"1.11":(0x1d78,0x0427)}
        seg, ip = keyboard[d.version]
        d.entries["keyboardStep"] = seg-0x1000,ip
        d.alias("issueMove","keyboardStep",1)
        for i in (2,6,7,8,10,11,12,13):
            d.omit("issueMove",i)
        d.run("selectHuman",d.pool_off+22*8,d.pool_seg,instruction_limit=12000000)
        lib.w2c_selectArmyGroup(ct.byref(r.turn),ct.byref(unit))
        def selection():
            indices = [((ct.addressof(a.contents)-ct.addressof(r.armies))//ct.sizeof(unit))
                       for a in r.s.armies if a]
            pointers = [struct.unpack("<HH",d.cpu.mem_read(d.slots+4*j,4)) for j in range(8)]
            assert indices == [(offset-d.pool_off)//22 for offset,seg in pointers if seg], (indices,pointers)
            assert r.world.group_count == d.word(d.groups)
            return indices
        assert set(selection())=={8,10,35}
        snapshot("selected existing group")
        d.run("keyboardStep",2,instruction_limit=24000000)
        assert lib.w2c_stepSelectedGroup(ct.byref(r.turn),2)==3
        selection()
        snapshot("keyboard field battle")
        assert (combat.attacker_losses,combat.defender_losses)=={1:(2,5),2:(3,2),42:(1,5)}[seed]
        assert all(r.armies[i].destination.x==-1 and r.armies[i].destination.y==-1
                   for i in (8,10,35) if r.armies[i].owner==2)
        if seed == 42:
            for j in range(14):
                d.run("selectHuman",d.pool_off+22*8,d.pool_seg,instruction_limit=12000000)
                lib.w2c_selectArmyGroup(ct.byref(r.turn),ct.byref(unit))
                assert set(selection())=={8,10}
                direction=6 if j%2==0 else 2
                d.run("keyboardStep",direction,instruction_limit=24000000)
                result=lib.w2c_stepSelectedGroup(ct.byref(r.turn),direction)
                snapshot("surviving group step "+str(j))
                if result==2:
                    assert not r.s.leader and not any(d.cpu.mem_read(d.leader,4))
                    assert r.armies[8].flags & r.armies[10].flags & 64
                    break
            else:
                raise AssertionError("The surviving group never ran out of movement")
    else:
        r.s.leader = ct.pointer(unit)
        for j in range(8):
            r.s.armies[j] = ct.pointer(unit) if j==0 else None
        d.cpu.mem_write(d.leader,pointer)
        d.cpu.mem_write(d.slots,pointer+bytes(28))
        d.run("stackMovementMode")
        lib.w2c_stackMovementMode(ct.byref(r.turn))
        assert d.run("moveStack",101,78,1,instruction_limit=20000000) == lib.w2c_moveStack(ct.byref(r.world),Point(101,78),1) == 3
        snapshot("contact")
        if naval:
            tile = 78 * 112 + 101
            shore = next(i for i, terrain in enumerate(r.classes) if terrain == 3)
            for i in (tile - 1, tile) if naval == 1 else (tile,):
                r.tiles[i] = (r.tiles[i] & 0xff00) | shore
                d.cpu.mem_write(d.tile_base + 2 * i, struct.pack("<H", r.tiles[i]))
            r.overlay[tile] |= 1
            d.cpu.mem_write(d.visible + tile, bytes([r.overlay[tile]]))
            for i in [8] + targets:
                if naval == 2 and i == 8:
                    r.armies[i].flags &= ~0x1000
                else:
                    r.armies[i].flags |= 0x1000
                offset = d.pool_seg * 16 + d.pool_off + i * 22 + 12
                d.cpu.mem_write(offset, struct.pack("<H", r.armies[i].flags))
            d.run("stackMovementMode", instruction_limit=10000000)
            lib.w2c_stackMovementMode(ct.byref(r.turn))
        elif seed == 42:
            field_formations(d,lib,r,records)
        d.run("humanAttack",101,78,instruction_limit=20000000)
        assert lib.w2c_attackHostileArmy(ct.byref(r.turn))
        snapshot("battle")
        assert (combat.army,combat.city,combat.capture_pending,d.menu_entries)==(8,-1,0,0)
        if not naval:
            assert combat.won == (seed==42)
            assert (combat.attacker_losses,combat.defender_losses)==((0,5) if combat.won else (1,2))
    end_turn(21,4)
    battle = {0: "field", 1: "naval", 2: "attack with embarkation"}[naval]
    print(f"{d.version} WC97 {battle} seed {seed}: {combat.attacker_losses} attackers and {combat.defender_losses} defenders lost; next human side 4 matched.", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("library","research","install","save"):
        parser.add_argument(name,type=Path)
    parser.add_argument("--edition",choices=VERSIONS,action="append")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--group", action="store_true", help="Test the original keyboard group order")
    mode.add_argument("--naval", action="store_true", help="Replay the original human attack on water")
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    lib = ct.CDLL(str(args.library.resolve()))
    saved = args.save.read_bytes()
    assert hashlib.sha256(saved).hexdigest() == "8bbbff56f905335108156dc85fa56318be0c9640462778d7315a59745fc72979"
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp)/"ROUND.SCN"
        pool = load_parts(saved,path)
        types = (args.install/"TERRAIN0/ARMYTYPE.DAT").read_bytes()
        for edition in args.edition or VERSIONS:
            folder,digest = VERSIONS[edition]
            binary = (args.research/"references/local-builds"/folder/"WARLORD2.EXE").read_bytes()
            assert hashlib.sha256(binary).hexdigest()==digest
            cases = ((42, 1), (42, 2)) if args.naval else ((seed, 0) for seed in ((1, 2, 42) if args.group else (1, 42)))
            for seed, naval in cases:
                d = HumanDOS(binary,edition,args.research/"decompilation"/("classic-"+edition),args.install)
                check(d,lib,path,pool,saved,types,seed,args.group,naval=naval)
