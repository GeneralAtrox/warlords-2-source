"""Compare Classic turn overlays, including an army order issued inside a human turn."""
import argparse
import csv
import ctypes as ct
import hashlib
from pathlib import Path
import struct

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_SP
from compare_dos import Cache, Move, Point, STACK, START, WORD, ptr, VERSIONS
from gameplay_dos import CELLS, U8, U16, System, TileMap, WEIGHTS, TERRAIN, configure_game
from army_orders_dos import Army, Selection, Notify
from army_movement_dos import MoveDOS, World, PW
from search_dos import City, Rules
from overlay_dos import load_overlay


class Turn(ct.Structure):
    pass


PT = ct.POINTER(Turn)
Service = ct.CFUNCTYPE(WORD, PT, ct.c_int, WORD)
Turn._fields_ = [
    ("world", PW), ("diplomacy", ct.POINTER(U8)), ("levels", WORD * 8), ("active", WORD * 8),
    ("order", WORD * 8), ("index", WORD), ("wrap", WORD), ("random_order", WORD), ("displayed", WORD),
    ("round", U16), ("game_over", WORD), ("stop", WORD), ("after_ai", WORD), ("force_ai", WORD),
    ("service", Service),
]


class TurnDOS(MoveDOS):
    def __init__(self, binary, version, folder):
        super().__init__(binary, version, folder)
        for name in ("turnLoop", "nextSide", "setTurnOrder", "refreshMapOwners", "flagPendingDiplomacy"):
            load_overlay(self, binary, folder, name)
        with (folder/"calls.tsv").open() as stream:
            edges = list(csv.DictReader(stream, delimiter="\t"))
        self.turn_hooks = {}
        for name, jobs in (
            ("turnLoop", (0,1,2,3,None,None,None,4,5,6,7,8,9,10,None,11,12)),
            ("nextSide", (None,13,14,-1,15,16,17)),
            ("setTurnOrder", (18,18)),
        ):
            seg, ip = self.entries[name]
            caller = f"{seg+0x1000:04x}:{ip:04x}"
            calls = [r for r in edges if r["caller"] == caller]
            assert len(calls) == len(jobs), (name,len(calls))
            for row, action in zip(calls,jobs):
                if action is None:
                    continue
                pc = seg*16+int(row["call_site"][5:],16)
                if self.cpu.mem_read(pc,1) == bytes((0x9a,)):
                    target = self.far_target(pc)
                else:
                    assert self.cpu.mem_read(pc-1,2) == bytes((0x0e,0xe8))
                    target = pc+3+struct.unpack("<h",self.cpu.mem_read(pc+1,2))[0]
                self.cpu.mem_write(target, bytes((0xcb,)))
                if action == -1:
                    continue  # Empty DOS routine between the victory check and production.
                if action == 12:
                    self.human = target
                self.turn_hooks[pc] = action
                self.cpu.hook_add(UC_HOOK_CODE,self.observe_turn,begin=pc,end=pc)
        base = self.location("turnLoop")
        self.displayed = self.ds*16+self.word(base+0xc3)
        self.after_ai = self.ds*16+self.word(base+0xea)

    def observe_turn(self, cpu, pc, size, data):
        event = self.turn_hooks[pc]
        args = 16*STACK+cpu.reg_read(UC_X86_REG_SP)
        value = self.word(args) if event in (3,5,7,9,12,17) else 0
        if event == 18:
            assert struct.unpack("<3h",cpu.mem_read(args,6)) == (1,8,-1)
            value = 8
            cpu.reg_write(UC_X86_REG_AX,self.rolls[self.roll_index%len(self.rolls)])
            self.roll_index += 1
        self.turn_events.append((event,value))

    def configure_human_command(self, play):
        if not play:
            self.cpu.mem_write(self.human,bytes((0xcb,)))
            self.cpu.ctl_remove_cache(self.human,self.human+5)
            return
        # The test supplies one input action instead of running the UI:
        # move the selected army to (14,10) in silent mode, then return to the turn loop.
        seg,ip = self.entries["moveStack"]
        cmd = bytes.fromhex("6a016a0a6a0e") + struct.pack("<BHH",0x9a,ip,seg) + bytes.fromhex("83c406cb")
        # The original overlay thunk is five bytes. Keep the test input in a separate bank.
        self.cpu.mem_write(0xd1000,cmd)
        self.cpu.mem_write(self.human,struct.pack("<BHH",0xea,0,0xd100))
        self.cpu.ctl_remove_cache(self.human,self.human+5)


def compare_turn(dos, lib, case):
    base = dos.map_data
    play = case == "army_order"
    def word(address,value):
        dos.cpu.mem_write(address,struct.pack("<H",value & 65535))
    turn,world,s,system,rules=Turn(),World(),Selection(),System(),Rules()
    cache,move=Cache(),Move()
    tiles,overlay=(U16*CELLS)(),(U8*CELLS)()
    for i in range(CELLS):
        tiles[i] = 7 | ((i%16)<<8) | (0x3000 if i%7==0 else 0) | (0x8000 if i%11==0 else 0)
    costs,classes=(WORD*12)(*([1]*12)),(U8*256)()
    classes[7],classes[10]=7,10
    city_records=[(22,14,3),(35,27,15)]
    cities=(City*2)()
    for j,(x,y,owner) in enumerate(city_records):
        cities[j]=City(Point(x,y),owner)
        dos.cpu.mem_write(base+0x157d+65*j,struct.pack("<hh",x,y))
        dos.cpu.mem_write(base+0x157d+65*j+21,bytes((owner,)))
        for xx in (x,x+1):
            for yy in (y,y+1): tiles[yy*112+xx]=10
    word(dos.city_count,2)
    armies=(Army*5)()
    army_inputs=[(10,10,2),(22,14,1),(22,14,3),(20,33,0),(0,-1,7)]
    raw=bytearray([0xab]*(22*len(armies)))
    for j,(x,y,owner) in enumerate(army_inputs):
        a=armies[j]
        a.position,a.destination,a.points,a.type,a.owner=Point(x,y),Point(-1,-1),8,4,owner
        struct.pack_into("<hhBB",raw,j*22,x,y,4,owner)
        raw[j*22+7]=8
        struct.pack_into("<H",raw,j*22+12,0)
        struct.pack_into("<hh",raw,j*22+18,-1,-1)
    word(base+0x181,len(armies))
    dos.cpu.mem_write(16*dos.pool_seg+dos.pool_off,bytes(raw))
    leader_pointer=struct.pack("<HH",dos.pool_off,dos.pool_seg)
    dos.cpu.mem_write(dos.leader,leader_pointer)
    dos.cpu.mem_write(dos.slots,leader_pointer+bytes(28))
    for addr,value in ((dos.groups,1),(dos.status,1),(dos.bonus,0),(dos.multiple,0),(dos.hidden,0),
                       (dos.city_flag,0),(dos.random,0),(dos.sea_change,0),(dos.count,0),(dos.cursor,0),(dos.affordable,0)):
        word(addr,value)
    dos.cpu.mem_write(dos.tile_base,bytes(tiles))
    dos.cpu.mem_write(dos.class_base,bytes(classes))
    dos.cpu.mem_write(dos.cost_base,bytes(costs))
    dos.cpu.mem_write(dos.visible,bytes(overlay))
    terrain,weights=(U8*CELLS)(*([171]*CELLS)),(WORD*CELLS)()
    dos.memory(cache,move,1,None,terrain,weights)
    diplomacy=(U8*80)(*[(i*7+3)&255 for i in range(80)])
    strength=(ct.c_int8*(9*29))();flight=(U8*29)()
    dos.cpu.mem_write(base+0x153b,bytes(diplomacy[:64]))
    dos.cpu.mem_write(base+0x60b,bytes(strength))
    for i in range(29): dos.cpu.mem_write(dos.fly_base+6*i,bytes(1))
    rules.edition=int(dos.version=="1.11")
    rules.current_side,rules.cities,rules.city_count,rules.visibility=2,cities,2,overlay
    system.map,system.cache,system.terrain,system.weights=TileMap(tiles,classes,costs),ct.pointer(cache),terrain,weights
    system.ready,system.search=1,ct.addressof(rules)
    s.system,s.leader,s.armies[0],s.status=ct.pointer(system),ct.pointer(armies[0]),ct.pointer(armies[0]),1
    s.notify=Notify(lambda *_:None)
    world.selection,world.armies,world.army_count,world.group_count=ct.pointer(s),armies,len(armies),1
    world.tiles,world.relations,world.strength,world.flight=tiles,diplomacy,strength,flight
    turn.world,turn.diplomacy=ct.pointer(world),diplomacy
    turn.order[:]=list(range(8))
    turn.active[2]=turn.active[5]=1
    if case in ("computer_then_human","round_wrap","shuffled_round","all_computers","stop_after_computer"):
        turn.levels[2]=1
    if case=="all_computers":
        turn.levels[5]=1
    if case in ("stop_after_computer","all_computers","shuffled_round","round_wrap"):
        turn.after_ai=1
    turn.wrap=int(case in ("round_wrap","shuffled_round"))
    turn.random_order=int(case=="shuffled_round")
    turn.index=8 if turn.wrap else 3
    turn.displayed,turn.round=-1,17
    turn.game_over=int(case in ("stopped","single_flag"))
    turn.stop=int(case=="stopped")
    for addr,value in [(dos.side,2),(dos.after_ai,turn.after_ai),(dos.displayed,-1),
                       (base+0x118,turn.wrap),(base+0x122,turn.random_order),
                       (base+0x173,turn.index),(base+0x135,17),
                       (base+0x15b,turn.game_over),(base+0x157,turn.stop)]:
        word(addr,value)
    for off,values in [(0xd0,turn.levels),(0x137,turn.active),(0x163,turn.order)]:
        dos.cpu.mem_write(base+off,bytes(values))
    dos.configure_human_command(play)
    dos.rolls=[1,3,6,4,0,7,2,5,1,4,3]
    dos.roll_index,dos.turn_events=0,[]
    dos.frames,dos.calls,dos.headings,dos.port_calls,dos.scans,dos.prepares,dos.computer_turn=[],[],[],0,0,0,0
    dos.reply=lambda job: 1 if job in (2,5) else 0xffffffff if job==8 else 0
    dos.cpu.mem_write(16*STACK+0xe000,bytes(0x1e00))
    dos.run("turnLoop",instruction_limit=20000000)
    observed,roll=[],[0]
    def service(_,event,arg):
        observed.append((event,arg))
        if event==18:
            i=roll[0];roll[0]+=1
            return dos.rolls[i%len(dos.rolls)]
        if event==12 and play:
            lib.w2c_moveStack(ct.byref(world),Point(14,10),1)
        return 0
    turn.service=Service(service)
    lib.w2c_turnLoop(ct.byref(turn))
    name=(dos.version,case)
    assert observed==dos.turn_events,(name,observed,dos.turn_events)
    assert roll[0]==dos.roll_index,name
    assert (turn.index,turn.wrap,turn.round,turn.displayed & 65535,rules.current_side)==tuple(
        dos.word(a) for a in (base+0x173,base+0x118,base+0x135,dos.displayed,dos.side)), name
    assert bytes(turn.order)==dos.cpu.mem_read(base+0x163,16),name
    assert bytes(diplomacy[:64])==dos.cpu.mem_read(base+0x153b,64),name
    actual_tiles=dos.cpu.mem_read(dos.tile_base,2*CELLS)
    if bytes(tiles)!=actual_tiles:
        different=[(i,hex(x),hex(y)) for i,(x,(y,)) in enumerate(zip(tiles,struct.iter_unpack("<H",actual_tiles))) if x!=y]
        raise AssertionError((name, "owners",different[:5], dos.frames, dos.scans, dos.word(dos.cursor)))
    assert bytes(terrain)==dos.cpu.mem_read(ptr(TERRAIN),CELLS),(name,"terrain")
    assert bytes(weights)==dos.cpu.mem_read(ptr(WEIGHTS),2*CELLS),(name,"weights")
    for j,a in enumerate(armies):
        struct.pack_into("<hh",raw,j*22,a.position.x,a.position.y)
        struct.pack_into("<b",raw,j*22+7,a.points)
        struct.pack_into("<hh",raw,j*22+18,a.destination.x,a.destination.y)
    assert bytes(raw)==dos.cpu.mem_read(16*dos.pool_seg+dos.pool_off,len(raw)),(name,"armies")
    if play:
        assert (armies[0].position.x,armies[0].position.y,armies[0].points)==(14,10,4),name


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("library",type=Path);p.add_argument("research",type=Path)
    args=p.parse_args()
    if not __debug__:raise SystemExit("Run without -O to enable comparisons")
    lib=ct.CDLL(str(args.library.resolve()));configure_game(lib)
    lib.w2c_turnLoop.argtypes,lib.w2c_turnLoop.restype=[PT],None
    lib.w2c_moveStack.argtypes,lib.w2c_moveStack.restype=[PW,Point,WORD],WORD
    scenarios=("stopped","single_flag","human","army_order","computer_then_human","stop_after_computer",
               "all_computers","round_wrap","shuffled_round")
    for version,(directory,digest) in VERSIONS.items():
        b=(args.research/"references/local-builds"/directory/"WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(b).hexdigest()==digest
        dos=TurnDOS(b,version,args.research/"decompilation"/("classic-"+version))
        for case in scenarios: compare_turn(dos,lib,case)
        print(f"Classic {version}: {len(scenarios)} original turn-loop comparisons, including an army move.")
