"""Compare Classic turn overlays, including an army order issued inside a human turn."""
import argparse
import csv
import ctypes as ct
import hashlib
import itertools
from pathlib import Path
import struct

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_SP
from compare_dos import Cache, Move, Point, STACK, START, WORD, ptr, VERSIONS
from gameplay_dos import CELLS, U8, U16, System, TileMap, WEIGHTS, TERRAIN, configure_game
from army_orders_dos import Army, Selection, Notify, Visible
from army_movement_dos import MoveDOS, Site, World, PW
from search_dos import City, Rules
from overlay_dos import load_overlay


class Turn(ct.Structure):
    pass

class Item(ct.Structure):
    _fields_=[("name",ct.c_char*20),("power",ct.c_int8),("amount",ct.c_int8),("location",ct.c_int8),("carrier",WORD),("x",WORD),("y",WORD)]

class Economy(ct.Structure):
    _fields_=[("items",ct.POINTER(Item)),("income",WORD*8),("upkeep",WORD*8),("count",WORD),
              ("carried",WORD*30),("names",(ct.c_char*32)*30)]


PT = ct.POINTER(Turn)
Service = ct.CFUNCTYPE(WORD, PT, ct.c_int, WORD)
Turn._fields_ = [
    ("world", PW), ("diplomacy", ct.POINTER(U8)), ("levels", WORD * 8), ("active", WORD * 8),
    ("order", WORD * 8), ("index", WORD), ("wrap", WORD), ("random_order", WORD), ("displayed", WORD),
    ("round", U16), ("game_over", WORD), ("stop", WORD), ("after_ai", WORD), ("force_ai", WORD),
    ("service", Service), ("hide_sites", WORD), ("cities_owned", WORD * 8),
    ("home", Point * 8), ("capitol", Point * 8), ("production",ct.c_void_p),
    ("unit_traits",ct.POINTER(U8)), ("neutral_level",WORD), ("gold",WORD*8), ("enhanced",WORD*8),
    ("economy",Economy), ("recruits",ct.c_void_p), ("recruit_capacity",WORD), ("recruit_count",WORD),
    ("surrender",WORD), ("surrender_shown",WORD), ("tutorial",WORD), ("tutorial_flags",U8), ("score",WORD*8), ("selected_hero",ct.c_void_p), ("world_map",ct.c_void_p),
    ("computer",ct.c_void_p),
    ("ruins", ct.c_void_p),
]


class TurnDOS(MoveDOS):
    def __init__(self, binary, version, folder):
        super().__init__(binary, version, folder)
        for name in ("turnLoop", "nextSide", "setTurnOrder", "refreshMapOwners", "flagPendingDiplomacy",
                     "disembarkCityArmies", "getCityAt", "getNearestCityAt", "countCitiesOwned", "updateSiteTiles"):
            load_overlay(self, binary, folder, name)
        for name in ("doNeutralProduction","produceGarrison","cityIsBuilding","bestProductionFor",
                     "setCityProduction","gameTurn","vectorCityTo"):
            load_overlay(self,binary,folder,name)
        load_overlay(self,binary,folder,"cityProduceArmy",end_ip=0x0f97 if version=="1.02a" else None)
        load_overlay(self,binary,folder,"citySlotOfType",end_ip=0x33 if version=="1.02a" else None)
        load_overlay(self, binary, folder, "repositionCapitol", end_ip=0x12a7 if version == "1.11" else None)
        with (folder/"calls.tsv").open() as stream:
            edges = list(csv.DictReader(stream, delimiter="\t"))
        def calls_from(entry):
            seg,ip=self.entries[entry]
            return [r for r in edges if r["caller"]==f"{seg+0x1000:04x}:{ip:04x}"]
        for alias,parent,n in (("originalHuman","turnLoop",16),("originalComputer","turnLoop",12),
                              ("originalInventory","sideGoldPerCity",0)):
            caller=calls_from(parent)[n]["callee"]
            seg,ip=(int(x,16) for x in caller.split(":"))
            self.entries[alias]=(seg-0x1000,ip)
        for name in ("originalHuman","originalComputer","applyIncome","recalcIncome","computeUpkeep","sideGoldPerCity"):
            load_overlay(self,binary,folder,name)
        # The DOS code's eight CS-relative switch entries immediately follow the instruction body.
        load_overlay(self,binary,folder,"originalInventory",end_ip=0x942 if version=="1.11" else 0x70b)
        for name in ("doSideProduction","armyCanArrive","standardPlantedAt","stopMissingStandardVectors"):
            load_overlay(self,binary,folder,name)
        load_overlay(self,binary,folder,"cityFreeTile",end_ip=0xd4f if version=="1.02" else None)
        load_overlay(self,binary,folder,"humanProductionPhase",end_ip=0x62a if version=="1.02a" else None)
        seg,_=self.entries["doSideProduction"]
        for ip in (0x9,0x6b2):  # The test supplies the locked 801-byte production-report buffer.
            pc=seg*16+ip
            assert self.cpu.mem_read(pc,2)==bytes((0x0e,0xe8))
            self.cpu.mem_write(pc,bytes((0x90,))*4)
        report_pointer = self.ds*16+self.word(self.location("doSideProduction")+0x14)
        self.report=0xd2000
        self.cpu.mem_write(report_pointer,struct.pack("<HH",0,0xd200))
        for name in ("resetMovement","heroDoubleMoveItems"):
            load_overlay(self,binary,folder,name)
        fortification = calls_from("originalHuman")[11]["callee"]
        assert calls_from("originalComputer")[23]["callee"] == fortification
        seg, ip = (int(x,16) for x in fortification.split(":"))
        self.entries["fortifyStationaryArmies"] = seg-0x1000, ip
        load_overlay(self,binary,folder,"fortifyStationaryArmies")
        self.hero_offer=0
        self.turn_hooks = {}
        human_jobs=[-1]*len(calls_from("originalHuman"))
        assert len(human_jobs)==41
        for i in (2,3,4,9,10,11,12,22,37,40):human_jobs[i]=None
        for i,action in ((0,19),(8,20),(13,9),(39,-3)):human_jobs[i]=action
        computer_jobs=[-1]*30
        for i in (9,19,20,21,22,23,24):computer_jobs[i]=None
        for i,action in ((10,23),(16,22),(21,-4),(25,6)):computer_jobs[i]=action
        for name, jobs in (
            ("turnLoop", (0,1,2,None,None,None,None,None,None,3,4,5,21,7,None,8,None)),
            ("nextSide", (None,10,11,-1,None,13,14)),
            ("setTurnOrder", (15,15)),
            ("updateSiteTiles", (16,17,18)),
            ("originalHuman",human_jobs),
            ("originalComputer",computer_jobs),
            ("humanProductionPhase",(None,26,27,28,29,30,31,30,32,None,33,34,-1,35,-1)),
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
                if action==-4:
                    self.turn_hooks[pc]=24
                    self.cpu.hook_add(UC_HOOK_CODE,self.observe_turn,begin=pc,end=pc)
                    continue
                if (name == "originalComputer" and action == 6) or (name == "originalHuman" and action == 9):
                    # Keep the actual per-side 0x240 flag reset; these call sites also mark
                    # the boundary of the human/computer events observed by older tests.
                    reset_seg,reset_ip=(int(x,16) for x in row["callee"].split(":"))
                    self.entries["resetArmyOrderFlags"] = reset_seg-0x1000,reset_ip
                    load_overlay(self,binary,folder,"resetArmyOrderFlags")
                elif not (name=="turnLoop" and action==21):
                    self.cpu.mem_write(target, bytes((0xcb,)))
                if action == -1:
                    continue
                if action == -3:
                    self.human = target
                    continue
                self.turn_hooks[pc] = action
                self.cpu.hook_add(UC_HOOK_CODE,self.observe_turn,begin=pc,end=pc)
        base = self.location("turnLoop")
        self.displayed = self.ds*16+self.word(base+0xc3)
        self.after_ai = self.ds*16+self.word(base+0xea)
        self.owned = self.ds*16+self.word(self.location("countCitiesOwned")+0xd)
        self.income = self.owned-32
        self.upkeep = self.owned-16

    def service_order(self, cpu, address, size, data):
        if self.army_services[address] == "visible" and getattr(self, "visible_corners", None) is not None:
            args = 16*STACK+cpu.reg_read(UC_X86_REG_SP)+4
            mode, x, y = struct.unpack("<3h",cpu.mem_read(args,6))
            assert mode == 1
            self.visible_input = int((x,y) in self.visible_corners)
        return super().service_order(cpu, address, size, data)

    def observe_turn(self, cpu, pc, size, data):
        event = self.turn_hooks[pc]
        args = 16*STACK+cpu.reg_read(UC_X86_REG_SP)
        value = self.word(args) if event in (4,6,9,14) else 0
        if event in (6,9,19,20,21,22,23,24):
            value = self.word(self.side)
        if event in (30,32):
            value=self.word(args)
        if event==29:
            cpu.reg_write(UC_X86_REG_AX,self.hero_offer)
        if event == 17:
            mode,x,y = struct.unpack("<3h",cpu.mem_read(args,6))
            assert mode == 0
            value = self.site_positions.index((x,y))
        if event == 15:
            assert struct.unpack("<3h",cpu.mem_read(args,6)) == (1,8,-1)
            value = 8
            cpu.reg_write(UC_X86_REG_AX,self.rolls[self.roll_index%len(self.rolls)])
            self.roll_index += 1
        self.turn_events.append((event,value))
        if event in (6,9,19,20,21,22,23,24) and hasattr(self,"balances"):
            self.balances.append((event,bytes(cpu.mem_read(self.income,16)),bytes(cpu.mem_read(self.upkeep,16)),
                                  tuple(self.word(self.map_data+0x185+20*i) for i in range(8))))
            if event==self.change_income_at:
                cpu.mem_write(self.map_data+0x157d+65*2+42,struct.pack("<h",41))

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
    from production_dos import Production, army_bytes
    base = dos.map_data
    play = case == "army_order"
    recruit = case in ("human_recruit","computer_recruit")
    def word(address,value):
        dos.cpu.mem_write(address,struct.pack("<H",value & 65535))
    turn,world,s,system,rules=Turn(),World(),Selection(),System(),Rules()
    cache,move=Cache(),Move()
    tiles,overlay=(U16*CELLS)(),(U8*CELLS)()
    for i in range(CELLS):
        tiles[i] = 7 | ((i%16)<<8) | (0x3000 if i%7==0 else 0) | (0x8000 if i%11==0 else 0)
    costs,classes=(WORD*12)(*([1]*12)),(U8*256)()
    classes[7],classes[10]=7,10
    city_records=[(22,14,3),(35,27,15),(44,25,2),(45,36,2),(75,25,5)]
    if case in ("no_cities_owned","landless_computer"):
        city_records = [(x,y,15 if owner==2 else owner) for x,y,owner in city_records]
    cities=(City*len(city_records))()
    queues=(Production*len(cities))()
    turn.production=ct.addressof(queues)
    for j,(x,y,owner) in enumerate(city_records):
        cities[j]=City(Point(x,y),owner)
        dos.cpu.mem_write(base+0x157d+65*j,bytes(65))
        dos.cpu.mem_write(base+0x157d+65*j,struct.pack("<hh",x,y))
        dos.cpu.mem_write(base+0x157d+65*j+21,bytes((owner,)))
        queues[j].income=10+j
        word(base+0x157d+65*j+42,queues[j].income)
        for xx in (x,x+1):
            for yy in (y,y+1): tiles[yy*112+xx]=10
    if recruit:
        q=queues[2]
        q.units[:]=(3,-1,-1,-1)
        q.time[0],q.strength[0],q.movement[0],q.cost[0]=2,5,14,8
        q.current,q.remaining=3,1
        pos=base+0x157d+65*2
        dos.cpu.mem_write(pos+22,b"".join(bytes(getattr(q,n)) for n in ("units","time","strength","movement","cost")))
        dos.cpu.mem_write(pos+44,bytes((3,1)))
    if case=="destroyed_capitol":
        tiles[25*112+44]=7
    word(dos.city_count,len(city_records))
    word(base+0x11a,0)
    for off in (0x15d,0x15f,0x12e,0x134):
        word(base+off,0)
    for i in range(8):
        dos.cpu.mem_write(base+0xcff+29*i,bytes(1))
    army_inputs=[(10,10,2),(23,15,2),(22,14,5),(20,33,0),(0,-1,7)]
    if recruit:army_inputs.append((-1,-1,255))
    armies=(Army*len(army_inputs))()
    raw=bytearray([0xab]*(22*len(armies)))
    for j,(x,y,owner) in enumerate(army_inputs):
        a=armies[j]
        a.position,a.destination,a.points,a.type,a.owner=Point(x,y),Point(-1,-1),8,4,owner
        struct.pack_into("<hhBB",raw,j*22,x,y,4,owner)
        a.base_movement=6
        raw[j*22+6]=6
        raw[j*22+7]=8
        a.flags = 0x1082 if j in (1,2,3) else 0
        a.upkeep=1+j
        raw[j*22+11]=a.upkeep
        struct.pack_into("<H",raw,j*22+12,a.flags)
        raw[j*22+17]=a.reserved
        struct.pack_into("<hh",raw,j*22+18,-1,-1)
    if recruit:raw=bytearray(b"".join(map(army_bytes,armies)))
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
    site_data = [(60,50,1,0,0), (61,50,0,0,255), (62,50,0,1,4), (63,50,0,1,0)]
    sites = (Site * len(site_data))()
    dos.site_positions = []
    word(base+0x80f,len(sites))
    for i,(x,y,kind,rich,seen) in enumerate(site_data):
        sites[i] = Site(Point(x,y),kind,rich,seen)
        dos.site_positions.append((x,y))
        start = base+0x811+31*i
        dos.cpu.mem_write(start,struct.pack("<hh",x,y))
        dos.cpu.mem_write(start+24,bytes((kind,)))
        dos.cpu.mem_write(start+27,struct.pack("<HH",rich,seen))
    terrain,weights=(U8*CELLS)(*([171]*CELLS)),(WORD*CELLS)()
    dos.memory(cache,move,1,None,terrain,weights)
    diplomacy=(U8*80)(*[(i*7+3)&255 for i in range(80)])
    strength=(ct.c_int8*(9*29))();flight=(U8*29)()
    dos.cpu.mem_write(base+0x153b,bytes(diplomacy[:64]))
    dos.cpu.mem_write(base+0x60b,bytes(strength))
    for i in range(29): dos.cpu.mem_write(dos.fly_base+6*i,bytes(1))
    rules.edition={"1.02":0,"1.02a":2,"1.11":1}[dos.version]
    rules.current_side,rules.cities,rules.city_count,rules.visibility=2,cities,len(cities),overlay
    system.map,system.cache,system.terrain,system.weights=TileMap(tiles,classes,costs),ct.pointer(cache),terrain,weights
    system.ready,system.search=1,ct.addressof(rules)
    s.system,s.leader,s.armies[0],s.status=ct.pointer(system),ct.pointer(armies[0]),ct.pointer(armies[0]),1
    s.notify=Notify(lambda *_:None)
    world.selection,world.armies,world.army_count,world.group_count=ct.pointer(s),armies,len(armies),1
    world.army_capacity=len(armies)
    world.tiles,world.relations,world.strength,world.flight=tiles,diplomacy,strength,flight
    world.sites, world.site_count = sites, len(sites)
    turn.world,turn.diplomacy=ct.pointer(world),diplomacy
    turn.hide_sites = int(case in ("army_order","computer_then_human","round_wrap"))
    word(base+0x11e,turn.hide_sites)
    for side in range(8):
        turn.gold[side]=100
        word(base+0x185+20*side,100)
        word(dos.income+2*side,0)
        word(dos.upkeep+2*side,0)
        turn.home[side] = Point(47,31)
        turn.capitol[side] = Point(75,25) if side == 5 else Point(22,14)
        if case=="destroyed_capitol" and side==2:
            turn.capitol[side] = Point(45,26)
        turn.cities_owned[side] = 123
        dos.cpu.mem_write(base+0x189+20*side,bytes(turn.home[side]))
        dos.cpu.mem_write(base+0x193+20*side,bytes(turn.capitol[side]))
    dos.cpu.mem_write(dos.owned,bytes(turn.cities_owned))
    turn.order[:]=list(range(8))
    turn.active[2]=turn.active[5]=1
    if case=="one_active":
        turn.active[5]=0
    if case in ("computer_recruit","computer_then_human","landless_computer","computer_upkeep_change","round_wrap","shuffled_round","all_computers","stop_after_computer"):
        turn.levels[2]=1
    if case=="all_computers":
        turn.levels[5]=1
    if case in ("computer_recruit","stop_after_computer","all_computers","shuffled_round","round_wrap"):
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
    dos.balances=[]
    dos.change_income_at={"human_upkeep_change":20,"computer_upkeep_change":22}.get(case,-1)
    dos.frames,dos.calls,dos.headings,dos.port_calls,dos.scans,dos.prepares,dos.computer_turn=[],[],[],0,0,0,0
    dos.reply=lambda job: 1 if job in (2,5) else 0xffffffff if job==8 else 0
    dos.cpu.mem_write(16*STACK+0xe000,bytes(0x1e00))
    dos.run("turnLoop",instruction_limit=20000000)
    observed,roll,balances=[],[0],[]
    def service(_,event,arg):
        observed.append((event,arg))
        if event in (6,9,19,20,21,22,23,24):
            balances.append((event,bytes(turn.economy.income),bytes(turn.economy.upkeep),tuple(turn.gold)))
            if event==dos.change_income_at:
                queues[2].income=41
        if event==15:
            i=roll[0];roll[0]+=1
            return dos.rolls[i%len(dos.rolls)]
        if event==9 and play:
            lib.w2c_moveStack(ct.byref(world),Point(14,10),1)
        return 0
    turn.service=Service(service)
    lib.w2c_turnLoop(ct.byref(turn))
    name=(dos.version,case)
    assert observed==dos.turn_events,(name,observed,dos.turn_events)
    assert balances==dos.balances,(name,"financial state at dispatch boundaries",balances,dos.balances)
    assert roll[0]==dos.roll_index,name
    assert (turn.index,turn.wrap,turn.round,turn.displayed & 65535,rules.current_side)==tuple(
        dos.word(a) for a in (base+0x173,base+0x118,base+0x135,dos.displayed,dos.side)), name
    assert bytes(turn.order)==dos.cpu.mem_read(base+0x163,16),name
    assert bytes(turn.cities_owned)==dos.cpu.mem_read(dos.owned,16),(name,"cities owned")
    assert bytes(turn.economy.income)==dos.cpu.mem_read(dos.income,16),(name,"income")
    assert bytes(turn.economy.upkeep)==dos.cpu.mem_read(dos.upkeep,16),(name,"upkeep")
    for side in range(8):
        assert turn.gold[side]==dos.word(base+0x185+20*side),(name,"gold",side)
        assert bytes(turn.home[side])==dos.cpu.mem_read(base+0x189+20*side,4),(name,"home",side)
        assert bytes(turn.capitol[side])==dos.cpu.mem_read(base+0x193+20*side,4),(name,"capitol",side)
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
        struct.pack_into("<H",raw,j*22+12,a.flags)
        raw[j*22+17]=a.reserved
        struct.pack_into("<hh",raw,j*22+18,a.destination.x,a.destination.y)
    if recruit:
        raw=bytearray(b"".join(map(army_bytes,armies)))
        a=armies[-1]
        assert (a.type,a.owner,a.position.x,a.position.y,a.home_city,turn.recruit_count)==(3,2,44,25,2,1),name
        q=queues[2]
        assert (q.current,q.remaining)==struct.unpack("<bb",dos.cpu.mem_read(base+0x157d+65*2+44,2)),name
    assert bytes(raw)==dos.cpu.mem_read(16*dos.pool_seg+dos.pool_off,len(raw)),(name,"armies")
    if play:
        assert (armies[0].position.x,armies[0].position.y,armies[0].points)==(14,10,4),name


def compare_diplomacy_flags(dos, lib):
    turn, world, selection, system, rules = Turn(), World(), Selection(), System(), Rules()
    turn.world, world.selection = ct.pointer(world), ct.pointer(selection)
    selection.system, system.search = ct.pointer(system), ct.addressof(rules)
    matrix = (U8 * 64)()
    turn.diplomacy = matrix
    lib.w2c_flagPendingDiplomacy.argtypes = [PT]
    address = dos.map_data + 0x153b
    cases = 0
    for index, proposals in enumerate(itertools.product((-1, 0, 1), repeat=7)):
        side = index % 8
        rules.current_side = side
        dos.cpu.mem_write(dos.side, struct.pack("<H", side))
        matrix[:] = [(index + i * 73) & 255 for i in range(64)]
        rivals = (n for n in range(8) if n != side)
        for rival, change in zip(rivals, proposals):
            cell = rival * 8 + side
            current = 1 + (index + rival) % 2
            matrix[cell] = (matrix[cell] & 0xf0) | ((current + change) << 2) | current
        dos.cpu.mem_write(address, bytes(matrix))
        dos.run("flagPendingDiplomacy")
        lib.w2c_flagPendingDiplomacy(ct.byref(turn))
        assert bytes(matrix) == bytes(dos.cpu.mem_read(address, 64)), (dos.version, side, proposals)
        cases += 1
    return cases


def compare_city_lookup(dos, lib):
    rows = [(20,22,2), (22,20,5), (20,22,3), (50,50,15)]
    cities = (City*len(rows))()
    for i, (x,y,side) in enumerate(rows):
        cities[i] = City(Point(x,y),side)
        dos.cpu.mem_write(dos.city_count+2+65*i,struct.pack("<hh",x,y))
        dos.cpu.mem_write(dos.city_count+23+65*i,bytes((side,)))
    dos.cpu.mem_write(dos.city_count,struct.pack("<H",len(rows)))
    turn, world, selection, system, rules = Turn(), World(), Selection(), System(), Rules()
    turn.world,world.selection,selection.system,system.search = ct.pointer(world),ct.pointer(selection),ct.pointer(system),ct.addressof(rules)
    rules.cities, rules.city_count = cities, len(rows)
    lib.w2c_getNearestCityAt.argtypes,lib.w2c_getNearestCityAt.restype = [PT,Point,WORD,WORD],WORD
    lib.w2c_getCityAt.argtypes,lib.w2c_getCityAt.restype = [PT,Point],WORD
    comparisons=0
    for x,y in itertools.product(range(19,25),repeat=2):
        expected = dos.run("getCityAt",x,y)
        assert lib.w2c_getCityAt(ct.byref(turn),Point(x,y)) == expected,(dos.version,x,y)
        comparisons+=1
    for hidden, seen_only, owner, visible in itertools.product((0,1),(0,1),(2,3,5,7,14,15),
                         (set(),{(20,22),(22,20)},{(21,22),(23,21)},{(20,23)},{(21,23),(51,51)})):
        rules.hidden_map = hidden
        dos.cpu.mem_write(dos.hidden,struct.pack("<H",hidden))
        dos.visible_corners, dos.calls = visible, []
        checked = []
        def lookup(_, p):
            checked.append((p.x,p.y))
            return int((p.x,p.y) in visible)
        selection.visible = Visible(lookup)
        expected = dos.run("getNearestCityAt",20,20,owner,seen_only)
        actual = lib.w2c_getNearestCityAt(ct.byref(turn),Point(20,20),owner,seen_only)
        assert actual == expected,(dos.version,hidden,seen_only,owner,visible,actual,expected)
        assert checked == [value[1:] for value in dos.calls if isinstance(value,tuple)]
        comparisons+=1
    dos.visible_corners = None
    return comparisons


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("library",type=Path);p.add_argument("research",type=Path)
    args=p.parse_args()
    if not __debug__:raise SystemExit("Run without -O to enable comparisons")
    lib=ct.CDLL(str(args.library.resolve()));configure_game(lib)
    lib.w2c_turnLoop.argtypes,lib.w2c_turnLoop.restype=[PT],None
    lib.w2c_moveStack.argtypes,lib.w2c_moveStack.restype=[PW,Point,WORD],WORD
    scenarios=("stopped","single_flag","human","army_order","computer_then_human","stop_after_computer",
               "all_computers","round_wrap","shuffled_round","one_active","destroyed_capitol","no_cities_owned",
               "landless_computer","human_upkeep_change","computer_upkeep_change","human_recruit","computer_recruit")
    for version,(directory,digest) in VERSIONS.items():
        b=(args.research/"references/local-builds"/directory/"WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(b).hexdigest()==digest
        dos=TurnDOS(b,version,args.research/"decompilation"/("classic-"+version))
        for case in scenarios: compare_turn(dos,lib,case)
        lookups = compare_city_lookup(dos,lib)
        flags = compare_diplomacy_flags(dos,lib)
        print(f"Classic {version}: {len(scenarios)} original turn loops, {lookups} city lookups, {flags} diplomacy states.")
