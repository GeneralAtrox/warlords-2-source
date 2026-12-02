"""Run actual Classic army moves and compare their gameplay effects with C."""
import argparse
import csv
import ctypes as ct
import hashlib
from pathlib import Path
import struct

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX, UC_X86_REG_SP
from compare_dos import Cache, Move, Point, STACK, CACHE, START, guarded, ptr, VERSIONS, WORD
from gameplay_dos import CELLS, U8, U16, System, TileMap, WEIGHTS, TERRAIN, configure_game
from army_orders_dos import ArmyDOS, Army, ArmyPtr, Selection, Sel, Notify
from search_dos import Rules


class Site(ct.Structure):
    _fields_ = [("position", Point), ("type", U8)]


class World(ct.Structure):
    pass


PW = ct.POINTER(World)
Event = ct.CFUNCTYPE(ct.c_uint32, PW, ct.c_int, Point)
World._fields_ = [("selection", Sel), ("armies", ArmyPtr), ("army_count", WORD), ("group_count", WORD),
                  ("tiles", ct.POINTER(U16)), ("relations", ct.POINTER(U8)), ("flight", ct.POINTER(U8)),
                  ("strength", ct.POINTER(ct.c_int8)), ("at_tile", ArmyPtr * 8), ("change", WORD),
                  ("encounter", Point), ("sites", ct.POINTER(Site)), ("site_count", WORD), ("event", Event),
                  ("player_level", WORD)]


class MoveDOS(ArmyDOS):
    def __init__(self, binary, version, folder):
        super().__init__(binary, version, folder)
        place, issue, walk = [self.location(n) for n in ("placeStackAtStep", "moveStack", "walkPath")]
        occ = self.location("armiesAtTile")
        self.groups = 16 * self.ds + self.word(walk + 0x2f)
        self.sea_change = 16 * self.ds + self.word(walk + 0x53)
        self.at_tile = 16 * self.ds + self.word(occ + 0x2c)
        self.fly_base = 16 * self.ds + self.word(place + 0x260)
        self.pool_seg = self.word(occ + 0x4a)
        self.pool_off = self.word(occ + 0x88)
        self.map_data = self.side - 0x110
        self.screen = {self.far_target(place + off): job for off, job in
                       ((0x18,0),(0x328,1),(0x30,2),(0x4a,3),(0xd0,4),(0x109,5),(0x122,6),
                        (0x12a,7),(0x12f,8),(0x143,9))}
        self.screen.update({self.far_target(issue + off): job for off,job in ((0xb6,10),(0xbb,11),(0xc0,12))})
        self.load_site_overlay(binary, folder, version)
        for address in self.screen:
            self.cpu.mem_write(address, bytes((0xcb,)))
            self.cpu.hook_add(UC_HOOK_CODE, self.render, begin=address, end=address)

    def load_site_overlay(self, binary, folder, version):
        original_ip = self.entries["siteAt"][1]
        with (folder / "functions.tsv").open() as stream:
            entry = next(r for r in csv.DictReader(stream,delimiter="\t") if r["name"] == "site_at")
        start = int(entry["original_file_offset"], 16)
        length = int(entry["body_bytes"])
        body = bytearray(binary[start:start+length])
        mz = struct.unpack_from("<14H", binary)
        end = (mz[2]-1)*512 + (mz[1] or 512)
        assert binary[end:end+4] == b"FBOV"
        _, table, nseg = struct.unpack_from("<3I", binary, end+4)
        fixed = []
        for i in range(nseg):
            seg, _, flags, _ = struct.unpack_from("<4H", binary, table+i*8)
            if flags != 3: continue
            off, size, fix_size = struct.unpack_from("<IHH", binary, mz[4]*16 + seg*16 + 4)
            code = end + 16 + off
            if code + original_ip != start: continue
            for (where,) in struct.iter_unpack("<H", binary[code+size:code+size+fix_size]):
                relative = where - original_ip
                if 0 <= relative < length:
                    sel = struct.unpack_from("<H", body, relative)[0]
                    resolved = struct.unpack_from("<H", binary, table+sel)[0]
                    assert sel % 8 == 0 and sel // 8 < nseg
                    struct.pack_into("<H", body, relative, resolved)
                    fixed.append(relative)
        assert sorted(fixed) == [13,33,53], fixed
        self.cpu.mem_write(self.location("siteAt"), bytes(body))
        if version == "1.11":
            target = self.far_target(self.location("canUseLastMovePoint")+0x56)
            seg,ip = self.entries["siteAt"]
            self.cpu.mem_write(target,struct.pack("<BHH",0xea,ip,seg))

    def render(self, cpu, address, size, data):
        job = self.screen[address]
        self.frames.append(job)
        response = self.reply(job)
        if job == 3:
            args = 16*STACK + cpu.reg_read(UC_X86_REG_SP)+4
            op,off,seg = struct.unpack("<HHH",cpu.mem_read(args,6))
            assert op == 0
            cpu.mem_write(16*seg+off,struct.pack("<I",response))
        cpu.reg_write(UC_X86_REG_AX, response & 65535)
        cpu.reg_write(UC_X86_REG_DX, response >> 16)


def compare_move(dos, lib, case, group, silent, points, computer=False, level=None):
    start = (10,10)
    target = (14,10)
    blocked = case == "blocked"
    if level is None:
        level = int(computer)
    tiles = (U16 * CELLS)(*([7] * CELLS))
    overlay, classes = (U8 * CELLS)(), (U8 * 256)()
    for i in range(12): classes[i] = i
    costs = (WORD * 12)(*([1] * 12))
    terrain, weights = (U8 * CELLS)(*([17] * CELLS)), (WORD * CELLS)()
    side = 2
    if case == "straight100":
        target = (110, 10)
    # Confine all test routes to a known corridor; collisions happen on its centerline.
    for x in range(112):
        for y in range(156):
            if y != 10: terrain[x * 156 + y] = 0
    if blocked: terrain[target[0] * 156 + target[1]] = 0
    is_sea = case.startswith("embark")
    if is_sea:
        tiles[10 * 112 + 14] = 2
        terrain[14 * 156 + 10] = 25
    if case == "enemy_city":
        tiles[10 * 112+13] = (5 << 8) | 10
    if case in ("enemy_army","allied_army","friendly_full"):
        tiles[10 * 112+13] = (0x1000 | ((side if case == "friendly_full" else 5) << 8) | 7)
    if case == "last_road":
        overlay[11 * 112+14] = 1
    if case == "last_site":
        tiles[10 * 112+14] = 11
    if case == "last_city":
        tiles[11 * 112+14] = 10
    tiles[10*112+10] = 0x3000 | (side << 8) | 7
    count = 12
    armies = (Army * count)()
    raw = bytearray([0xac] * (22 * count))
    selected = (0, 1, 3) if group else (0,)
    for i, army in enumerate(armies):
        x,y = start if i in selected else (30+i, 15)
        if case == "friendly_full" and i >= 4: x,y = 13,10
        if case in ("enemy_army","allied_army") and i == 6: x,y=13,10
        if case == "origin_occupied" and i==6: x,y=start
        army.position, army.destination = Point(x,y), Point(-1,-1)
        army.owner = 5 if i == 6 and case in ("enemy_army","allied_army") else side
        army.type = 28 if case == "embark_hero" and i == 0 else (2 if i==1 else 4)
        army.flags = 0x1000 if case=="disembark" else 0
        army.points = points + (1 if i in selected[1:] else 0)
        p=i*22
        struct.pack_into("<hhBB",raw,p,x,y,army.type,army.owner)
        struct.pack_into("<b",raw,p+7,army.points)
        struct.pack_into("<H",raw,p+12,army.flags)
        struct.pack_into("<hh",raw,p+18,-1,-1)
    cache, move = Cache(), Move()
    dos.memory(cache, move, 1, None, terrain, weights)
    cpu = dos.cpu
    cpu.mem_write(dos.tile_base, bytes(tiles))
    cpu.mem_write(dos.class_base, bytes(classes))
    cpu.mem_write(dos.visible, bytes(overlay))
    cpu.mem_write(dos.cost_base, bytes(costs))
    relations = (U8*80)(); relations[side*8+5] = int(case=="enemy_army")
    flight = (U8*29)()
    if case=="embark_hero": flight[2]=1
    strength = (ct.c_int8*(9*29))(*[i%27 for i in range(9*29)])
    cpu.mem_write(dos.map_data+0x153b, bytes(relations))
    cpu.mem_write(dos.map_data+0x60b, bytes(strength))
    for i,f in enumerate(flight):cpu.mem_write(dos.fly_base+6*i,bytes((f,)))
    cpu.mem_write(16*dos.pool_seg+dos.pool_off, bytes(raw))
    def word(addr,value):cpu.mem_write(addr, struct.pack("<h",value))
    def army_pointer(i):return struct.pack("<HH",dos.pool_off+i*22,dos.pool_seg)
    for i in range(8):cpu.mem_write(dos.slots+4*i,army_pointer(i) if i in selected else bytes(4))
    cpu.mem_write(dos.leader,army_pointer(0))
    cpu.mem_write(dos.at_tile, bytes(32))
    for addr,v in ((dos.groups,len(selected)),(dos.status,1),(dos.bonus,8 if case=="disembark" else 0),
                   (dos.multiple,int(group)),(dos.budget,points),(dos.map_data+0x181,count),
                   (dos.hidden,0),(dos.city_flag,0),(dos.city_count,0),(dos.random,0),
                   (dos.side,side),(dos.map_data+0xd0+side*2,level),(dos.sea_change,0),
                   (dos.sea_change+2,-3),(dos.sea_change+4,-4),
                   (dos.cursor,0),(dos.count,0),(dos.affordable,0),(dos.map_data+0x80f,2),
                   (dos.map_data+0x811,60),(dos.map_data+0x813,50),(dos.map_data+0x829,0),
                   (dos.map_data+0x830,14),(dos.map_data+0x832,10),(dos.map_data+0x848,1)):
        word(addr,v)
    cpu.mem_write(dos.end,bytes(804))
    cpu.mem_write(16*STACK+0xe000,bytes(0x1e00))
    dos.frames, dos.calls, dos.headings, dos.port_calls, dos.scans, dos.prepares, dos.computer_turn = [],[],[],0,0,0,int(computer)
    ticks = [100]
    def reply(job):
        if job==2: return int(case!="clock_ticks")
        if job==5: return 1
        if job==8: return 0 if case in ("animate","clock_ticks") else 0xffffffff
        if job==3:
            ticks[0] += 1
            return ticks[0]
        return 0
    dos.reply=reply
    original=dos.run("moveStack",*target,int(silent),instruction_limit=20000000)
    rules, sys, selection, world = Rules(), System(), Selection(), World()
    rules.current_side, rules.computer_turn, rules.visibility = side,int(computer),overlay
    rules.edition=int(dos.version=="1.11")
    sys.ready,sys.cache,sys.weights,sys.terrain = 1,ct.pointer(cache),weights,terrain
    sys.map,sys.search = TileMap(tiles,classes,costs),ct.addressof(rules)
    selection.system,selection.leader=ct.pointer(sys),ct.pointer(armies[0])
    for i in selected:selection.armies[i]=ct.pointer(armies[i])
    selection.status,selection.bonus,selection.multiple,selection.budget=1,8 if case=="disembark" else 0,int(group),points
    notifications=[]
    selection.notify=Notify(lambda _,a:notifications.append(("reject","redraw","refresh")[a]))
    world.selection,world.armies,world.army_count,world.group_count=ct.pointer(selection),armies,count,len(selected)
    world.tiles,world.relations,world.flight,world.strength=tiles,relations,flight,strength
    world.encounter=Point(-4,-3)
    world.player_level=level
    sites=(Site*2)(Site(Point(60,50),0),Site(Point(14,10),1))
    world.sites,world.site_count=sites,2
    frames=[]
    def on_event(_,job,point):
        frames.append(job)
        return reply(job)
    world.event=Event(on_event)
    ticks[0]=100
    result=lib.w2c_moveStack(ct.byref(world),Point(*target),int(silent))
    name=(dos.version,case,group,silent,points,computer)
    assert result==original,(name,"status",result,original)
    assert frames==dos.frames and dos.calls==notifications,(name,"effects",frames[:30],dos.frames[:30],dos.calls,notifications)
    for i,army in enumerate(armies):
        p=i*22
        struct.pack_into("<hh",raw,p,army.position.x,army.position.y)
        struct.pack_into("<b",raw,p+7,army.points)
        struct.pack_into("<H",raw,p+12,army.flags)
        struct.pack_into("<hh",raw,p+18,army.destination.x,army.destination.y)
    assert bytes(raw)==cpu.mem_read(16*dos.pool_seg+dos.pool_off,len(raw)),(name,"army")
    assert bytes(tiles)==cpu.mem_read(dos.tile_base,2*CELLS),(name,"map")
    assert bytes(weights)==cpu.mem_read(ptr(WEIGHTS),2*CELLS),(name,"weights")
    assert bytes(terrain)==cpu.mem_read(ptr(TERRAIN),CELLS),(name,"terrain")
    assert guarded(bytes(cache))==cpu.mem_read(CACHE*16,ct.sizeof(cache)+2*START),(name,"cache")
    assert (world.change,world.encounter.x&65535,world.encounter.y&65535)==(
        dos.word(dos.sea_change),dos.word(dos.sea_change+4),dos.word(dos.sea_change+2)),(name,"encounter")
    assert (selection.preview.count,selection.preview.cursor,selection.preview.affordable,selection.budget)==(
        dos.word(dos.count),dos.word(dos.cursor),dos.word(dos.affordable),dos.word(dos.budget)),(name,"budget")
    assert bytes(selection.preview.points)==cpu.mem_read(dos.coordinates,800),(name,"preview")
    assert bytes(selection.preview.endpoint)==cpu.mem_read(dos.end,4),(name,"endpoint")
    expected=b"".join(army_pointer((ct.addressof(p.contents)-ct.addressof(armies))//ct.sizeof(Army))
                      if p else bytes(4) for p in world.at_tile)
    assert expected==cpu.mem_read(dos.at_tile,32),(name,"occupancy")
    for x,y in ((60,50),(14,10),(60,10)):
        assert lib.w2c_siteAt(ct.byref(world),Point(x,y)) == dos.run("siteAt",x,y),name
    for x,y in ((10,10),(13,10),(14,10)):
        count = WORD()
        choice = lib.w2c_armiesAtTile(ct.byref(world),Point(x,y),ct.byref(count))
        expected_ptr = army_pointer((ct.addressof(choice.contents)-ct.addressof(armies))//ct.sizeof(Army)) if choice else bytes(4)
        dos.run("armiesAtTile",x,y,0x100,0xc000)
        assert cpu.mem_read(0xc0100,2) == bytes(count),name
        actual_ptr = struct.pack("<HH",cpu.reg_read(UC_X86_REG_AX),cpu.reg_read(UC_X86_REG_DX))
        assert expected_ptr == actual_ptr,(name,"chosen army")
    return result


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("library",type=Path);p.add_argument("research",type=Path)
    args=p.parse_args()
    if not __debug__: raise SystemExit("Run without -O to enable comparisons")
    lib=ct.CDLL(str(args.library.resolve()));configure_game(lib)
    lib.w2c_moveStack.argtypes,lib.w2c_moveStack.restype=[PW,Point,WORD],WORD
    lib.w2c_siteAt.argtypes,lib.w2c_siteAt.restype=[PW,Point],WORD
    lib.w2c_armiesAtTile.argtypes,lib.w2c_armiesAtTile.restype=[PW,Point,ct.POINTER(WORD)],ArmyPtr
    cases=[(s,g,False,7) for s in ("plain","blocked","origin_occupied","enemy_city","enemy_army","allied_army",
                                    "friendly_full","embark","embark_hero","disembark") for g in (0,1)]
    cases.extend([("plain",True,True,2),("plain",False,True,0),("plain",True,True,10,True),
                  ("blocked",True,True,8,True),("animate",False,False,6),("clock_ticks",False,False,6),
                  ("straight100",False,True,120)])
    cases.extend([("blocked",True,True,8,True,0),("blocked",False,False,8,False,2)])
    cases.extend([(s,False,False,5) for s in ("plain","last_road","last_site","last_city")])
    for v,(directory,digest) in VERSIONS.items():
        b=(args.research/"references/local-builds"/directory/"WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(b).hexdigest()==digest
        dos=MoveDOS(b,v,args.research/"decompilation"/("classic-"+v))
        results=[compare_move(dos,lib,*case) for case in cases]
        print(f"Classic {v}: {len(results)} army executions matched, returned codes {sorted(set(results))}.")
