"""Run the retail city-panel and side-production code using real records and compare compiled C."""
import argparse
import hashlib
import os
import ctypes as ct
from pathlib import Path
import struct
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_BP, UC_X86_REG_DI, UC_X86_REG_DS, UC_X86_REG_SI, UC_X86_REG_SS
from verify_assaults import Assault, Cities, CityRecord, far
from verify_armies import Army, ArmyMap
from verify_combat import Combat, Controller, EDITIONS, Gameplay, I16, STACK, U8, native_library
from verify_gameplay import City, Finder, Point
from verify_originals import HERE, read_rows
from verify_victory import Panel, Victory

SEND = ct.CFUNCTYPE(None,ct.c_void_p,I16,I16)
REFRESH = ct.CFUNCTYPE(None,ct.c_void_p)
DRAW = ct.CFUNCTYPE(None,ct.c_void_p,Point)

class Report(ct.Structure):
    _fields_=[(n,I16) for n in ("army","city","unit","destination","kind")]

class Production(ct.Structure):
    _fields_=[('world',ct.POINTER(Victory)),('capacity',I16),('bonus',I16),('scratch',Army),
              ('context',ct.c_void_p),('send',SEND),('refresh',REFRESH),('view',I16),('draw',DRAW),('report_count',I16),('reports',Report*100),
              ('items',ct.POINTER(U8)),('roads',ct.POINTER(U8)),('initial_standard_block',I16)]

class SavedSession(ct.Structure):
    _fields_=[('p',Production),('world',Victory),('game',Assault),('map',ArmyMap),('levels',I16*8),
              ('turn',I16),('scenario',ct.c_char*17),('player',ct.c_void_p)]

def setup_library(path):
    lib=native_library(path)
    lib.w2d_openOccupiedProduction.argtypes=[ct.POINTER(Victory)]
    lib.w2d_cityProductionInput.argtypes=[ct.POINTER(Production),I16,I16,ct.c_uint32]
    lib.w2d_cityProductionInput.restype=I16
    lib.w2d_runLocalCityProduction.argtypes=[ct.POINTER(Production),I16]
    lib.w2d_runLocalCityProduction.restype=I16
    lib.w2d_openSavedCitySession.argtypes=[ct.c_char_p,ct.POINTER(SavedSession)]
    lib.w2d_openSavedCitySession.restype=ct.c_int
    lib.w2d_freeSavedCitySession.argtypes=[ct.POINTER(SavedSession)]
    lib.w2d_recruitCityArmy.argtypes=[ct.POINTER(Production),I16,Point,I16]
    lib.w2d_recruitCityArmy.restype=I16
    return lib

class ProductionOracle(Cities):
    def __init__(self,lib,research,edition):
        d=Gameplay(research,edition)
        d.setup()
        super().__init__(Controller(d,lib),Combat(d))
        self.lib=lib
        mapped=d.entries.copy()
        fs=read_rows(research/'decompilation'/('deluxe-'+edition)/'functions.tsv')
        def identify(name,offset,size):
            row,=[r for r in fs if r['ghidra_entry'].endswith(':'+offset) and int(r['body_bytes'])==size]
            seg,off=[int(a,16) for a in row['ghidra_entry'].split(':')]
            d.entries[name]=(seg-4096,off)
        identify('turnProduction','0014',2074)
        turnseg=d.entries['turnProduction'][0]
        for name,off in [('renewProduction',0x82e),('recruitCityArmy',0xce5),('findCitySpace',0xb00)]:
            d.entries[name]=(turnseg,off)
        # Execute the original side-turn branch that conditionally renews production.
        # Stop at the next unrelated UI phase; the inner production routines run in full.
        far_turn=b'\x9a'+struct.pack('<HH',0x14,turnseg)
        far_renew=b'\x9a'+struct.pack('<HH',0x82e,turnseg)
        flat=(research/'decompilation'/('deluxe-'+edition)/'flat-analysis.exe').read_bytes()
        image=flat[struct.unpack_from('<H',flat,8)[0]*16:]
        seq=b'\x83\xfe\x02\x7f\x0e'+far_turn+b'\x0b\xc0\x74\x05'+far_renew
        assert image.count(seq)==1
        site=image.index(seq)
        # Recover the caller segment from the containing overlay export.
        starts=[]
        for f in fs:
            if f['entry_evidence']!='overlay-export':continue
            sg,of=(int(x,16) for x in f['ghidra_entry'].split(':'))
            starts.append(((sg-4096)*16+of,sg-4096,of))
        _,caller,entry=max(row for row in starts if row[0]<=site)
        d.entries['phaseCaller']=(caller,entry)
        d.entries['productionBlock']=(caller,site-16*caller)
        assert d.cpu.mem_read(site+len(seq),3)==bytes.fromhex('83fe03')
        d.cpu.mem_write(site+len(seq),b'\xcb')
        def count_result(cpu,*_):self.last_result=cpu.reg_read(UC_X86_REG_AX)
        d.cpu.hook_add(UC_HOOK_CODE,count_result,begin=site+10,end=site+10)
        prod,off=far(d,'recruitCityArmy',0x25)
        assert off==0
        for name,off in [('findCityProductionSlot',0),('chooseCityProduction',0x37),('applyCityProduction',0x8d),('stopCityProduction',0xff)]:
            d.entries[name]=(prod,off)
        panel,off=far(d,'applyCityProduction',0x5f)
        assert off==0x2f6
        d.entries['cityPanel']=(panel,0)
        d.entries['panelEvent']=(panel,0x249d)
        assert far(d,'panelEvent',0x25ca-0x249d)==d.entries['chooseCityProduction']
        assert far(d,'panelEvent',0x2511-0x249d)==d.entries['stopCityProduction']
        d.entries['prepareNewArmy']=far(d,'recruitCityArmy',0x39)
        d.entries['installNewArmy']=(d.entries['prepareNewArmy'][0],0x338)
        d.entries['rebuildOccupancy']=far(d,'renewProduction',0xba)
        d.cpu.mem_write(d.location('rebuildOccupancy'),b'\x55')
        self.panel_base=self.c.ds+d.word(d.location('cityPanel',0x2f))
        self.display=self.c.ds+d.word(d.location('turnProduction',0xf))
        self.windows=self.c.ds+d.word(d.location('cityPanel',0x3b))
        def hit(cpu,*_):
            x,y=struct.unpack('<hh',d.args(4))
            assert (x,y)==(260,142)
            cpu.reg_write(UC_X86_REG_AX,self.control)
        d.patch_call('panelEvent',0x2567-0x249d,hit)
        self.redraws=0
        def redraw(*_):self.redraws+=1
        d.patch_call('applyCityProduction',0x5f,redraw)
        d.patch_call('applyCityProduction',0x65,lambda *_:None)
        d.patch_call('applyCityProduction',0x6a,lambda *_:None)
        d.patch_call('installNewArmy',0x78,lambda cpu,*_:cpu.reg_write(UC_X86_REG_AX,self.prod.view))
        d.patch_call('renewProduction',0xbf,lambda *_:None) # viewport renderer
        def square(*_):
            x,y,zero=struct.unpack('<3h',d.args(6))
            assert zero==0
            self.drawn.append((x,y))
        d.patch_call('installNewArmy',0xe2,square)
        self.scratch=[]
        def allocator(*_):
            off,seg=struct.unpack('<2H',d.args(4))
            self.scratch.append(bytes(d.cpu.mem_read(16*seg+off,22)))
        addr=d.location('prepareNewArmy')
        d.cpu.hook_add(UC_HOOK_CODE,allocator,begin=addr,end=addr)
        self.commands=[]
        self.city_packet=self.packet
        for name in ('findCityProductionSlot','chooseCityProduction','applyCityProduction','stopCityProduction',
                     'prepareNewArmy','installNewArmy','recruitCityArmy','rebuildOccupancy'):
            assert d.entries[name]==mapped[name],(edition,name)
        original=(research/'references/local-builds'/EDITIONS[edition]/'W2.EXE').read_bytes()
        partial={r['full_routine_entry']:r for r in read_rows(HERE/'combat-coverage.tsv') if r['edition']==edition}
        for name in ('phaseCaller','panelEvent','turnProduction','renewProduction','findCitySpace'):
            seg,off=d.entries[name]
            row=partial[f'{seg+4096:04x}:{off:04x}']
            start=int(row['original_file_offset'],16);size=int(row['full_routine_bytes'])
            assert hashlib.sha256(original[start:start+size]).hexdigest()==row['full_routine_sha256']
    def packet(self,msg,payload):
        assert msg in (0x11,0x14),msg
        idx=struct.unpack_from('<H',payload)[0]
        if msg==0x14:assert payload[2:]==self.dos.cpu.mem_read(self.c.city_at+65*idx,65)
        self.commands.append((msg,idx,bytes(payload[2:])))

    def fixture(self,raw_cities,raw_map,active,side,gold,bonus):
        d=self.dos;c=self.c
        c.events=[];c.visible=0;self.cities=(CityRecord*(len(raw_cities)//65)).from_buffer_copy(raw_cities)
        self.armies=(Army*1000).from_buffer_copy(raw_map[34944:56944])
        self.tiles=(U8*34944).from_buffer_copy(raw_map[:34944])
        self.game=Assault();self.game.n=len(self.cities);self.game.cities=self.cities
        self.game.gold[side]=gold
        self.map=ArmyMap();self.map.armies=self.armies;self.map.army_count=active;self.map.tiles=self.tiles
        self.v=Victory();self.v.game=ct.pointer(self.game);self.v.map=ct.pointer(self.map);self.v.levels=(I16*8)()
        self.v.display=1;self.v.side=side
        self.prod=Production();self.prod.world=ct.pointer(self.v);self.prod.capacity=1000;self.prod.bonus=bonus
        self.events=[];self.native_army_events=[];c.dos_commands=[]
        self.native=[];self.commands=[];self.redraws=0;self.native_redraws=0
        def send(_,cmd,idx):
            if cmd in (0x12,0x13):
                self.native_army_events.append((2 if cmd==0x12 else 3,0,idx))
                return
            self.native.append((cmd,idx,bytes(self.cities[idx]) if cmd==0x14 else None))
            if cmd==0x11 and len(self.scratch)>1:
                self.scratch.pop(0)
                self.prod.scratch=Army.from_buffer_copy(self.scratch[0])
        def refresh(_):self.native_redraws+=1
        self.prod.send=SEND(send);self.prod.refresh=REFRESH(refresh)
        d.cpu.mem_write(d.map_base,raw_map)
        d.cpu.mem_write(c.city_at,raw_cities)
        c.write(c.count_at,len(self.cities));c.write(c.army_count,active)
        c.write(self.display-4,side);c.write(c.side_at,side);c.write(self.core.gs+0x135,3);c.write(self.core.gs+0xf0+2*side,bonus)
        c.write(self.core.gs+0x185+20*side,gold)
        c.write(c.level_at+2*side,0)
        d.cpu.mem_write(self.display,bytes([1]))
        c.write(self.windows,0);c.write(self.panel_base,0);c.write(self.panel_base+6,-1)
        c.write(self.core.gs+0x12e,0)
        self.drawn=[];self.native_drawn=[]
        self.prod.draw=DRAW(lambda _,pt:self.native_drawn.append((pt.x,pt.y)))
        self.scratch=[]
    def check(self):
        d=self.dos;c=self.c
        assert bytes(self.cities)==d.cpu.mem_read(c.city_at,len(self.cities)*65)
        aa=bytes(self.armies);original=bytes(d.cpu.mem_read(c.armies,len(aa)))
        assert aa==original,[(i,aa[i],original[i]) for i in range(len(aa)) if aa[i]!=original[i]][:12]
        assert self.map.army_count==d.word(c.army_count)
        tile_bytes=bytes(d.cpu.mem_read(d.map_base,34944))
        assert bytes(self.tiles)==tile_bytes,[(i,self.tiles[i],tile_bytes[i]) for i in range(34944) if self.tiles[i]!=tile_bytes[i]][:8]
        assert self.drawn==self.native_drawn
        assert self.native_army_events==[e for e in self.events if e[0] in (2,3)]
        assert len(self.native)==len(self.commands),(self.native,self.commands)
        for (c1,i1,p1),(c2,i2,p2) in zip(self.native,self.commands):
            assert (c1,i1)==(c2,i2)
            assert (p1 if c1==0x14 else bytes(self.armies[i1]))==p2
        self.commands=[];self.native=[]
    def open(self,idx):
        self.v.city=idx
        x,y=struct.unpack_from('<hh',bytes(self.cities[idx]))
        self.dos.run('cityPanel',2,x,y)
        self.lib.w2d_openOccupiedProduction(ct.byref(self.v))
        assert self.dos.word(self.panel_base+6)==self.v.panel.city
        assert I16(self.dos.word(self.panel_base+12)).value==self.v.panel.slot
        self.redraws=0
    def click(self,stop,slot):
        self.control=9 if stop else 6+slot
        typ=9 if stop else 11
        d=self.dos
        evt=bytearray(18);struct.pack_into('<hh',evt,0,typ,self.control if stop else 0)
        struct.pack_into('<I',evt,6,1);struct.pack_into('<hh',evt,14,260,142)
        d.cpu.mem_write(STACK+0x7100,bytes(evt))
        assert d.run('panelEvent',0x7100,STACK>>4)[0]==0
        assert self.lib.w2d_cityProductionInput(ct.byref(self.prod),typ,self.control,1)==1
        assert I16(d.word(self.panel_base+12)).value==self.v.panel.slot
        assert self.native_redraws==self.redraws
        self.check()
    def turn(self,turn=3):
        d=self.dos
        self.c.write(self.core.gs+0x135,turn)
        self.scratch=[]
        self.last_result=None
        d.cpu.reg_write(UC_X86_REG_SI,2)
        d.run('productionBlock',instruction_limit=12000000)
        count=self.last_result
        assert count is not None
        if self.scratch:self.prod.scratch=Army.from_buffer_copy(self.scratch[0])
        result=self.lib.w2d_runLocalCityProduction(ct.byref(self.prod),turn)
        assert result==count,(result,count)
        if turn>1:
            report_base=self.c.ds+d.word(d.location('renewProduction',0xd2))
            assert d.cpu.mem_read(report_base+800,1)[0]==self.prod.report_count==count
            indices=[index for msg,index,_ in self.commands if msg==0x11]
            for i in range(count):
                r=self.prod.reports[i]
                if r.kind==0:
                    pointer=struct.unpack('<HH',d.cpu.mem_read(report_base+400+4*i,4))
                    index=(pointer[1]*16+pointer[0]-self.c.armies)//22
                else:
                    index=indices.pop(0)
                fields=[d.cpu.mem_read(report_base+off+i,1)[0] for off in (0,100,200,300)]
                # Retail stores a pointer to temporary returned production data. The
                # portable report retains the slot actually synchronized in command 0x11.
                assert fields==[r.kind,r.unit,r.city,r.destination&255] and r.army==index, (fields,r.kind,r.unit,r.city,r.destination,r.army,index)
        self.check()
        return count

def initial_armies():
    records=(Army*1000)()
    for a in records:a.position=Point(-1,-1);a.owner=-1;a.kind=-1
    return bytes(records)

def direct_recruits(o):
    for dest in (-1,2,99,100,107):
        raw=bytearray(65)
        struct.pack_into('<hh',raw,0,20,25)
        raw[21:30]=bytes((3,4,6,2,255,1,2,3,0))
        raw[44:46]=bytes((6,1))
        bank=bytearray(initial_armies())
        struct.pack_into('<hhbb',bank,0,32,45,1,3)
        o.fixture(bytes(raw),bytes(34944)+bank,3,3,73,1)
        o.dos.run('recruitCityArmy',0,20,25,dest)
        o.prod.scratch=Army.from_buffer_copy(o.scratch[0])
        assert o.lib.w2d_recruitCityArmy(ct.byref(o.prod),0,Point(20,25),dest)==1
        o.check()
    return 5

def read_saved_banks(lib,research,edition,path):
    data=path.read_bytes()
    assert hashlib.sha256(data).hexdigest()=='434e82c2cf2e7ddc6015f611883fa34c92636b5570705e1dbbda53045e463677'
    gs=data[86:86+12003]
    bank=data[86+12003:86+12003+56944]
    s=SavedSession()
    assert lib.w2d_openSavedCitySession(os.fsencode(path),ct.byref(s))==1
    try:
        assert ct.string_at(s.game.cities,65*s.game.n)==gs[0x157d:0x157d+65*s.game.n]
        assert ct.string_at(s.map.armies,22000)==bank[34944:]
        assert ct.string_at(s.map.tiles,34944)==bank[:34944]
        assert (s.world.side,s.turn,s.game.n,s.map.army_count)==(4,20,44,282)
        assert list(s.game.gold)==[struct.unpack_from('<h',gs,0x185+20*i)[0] for i in range(8)]
    finally:lib.w2d_freeSavedCitySession(ct.byref(s))
    if edition=='2.2.5-demo':return
    # Run the actual local loader from its file-open success branch through its
    # road, visibility, history, strategy and route reads. EMS and file I/O are supplied.
    class SaveReader(Gameplay):
        def io_callback(self,*_):
            # The shared SAGE file reader receives the actual save handle below.
            pass
    d=SaveReader(research,edition)
    rows=read_rows(research/'decompilation'/('deluxe-'+edition)/'functions.tsv')
    item,=[r for r in rows if int(r['body_bytes'])==1074 and r['ghidra_entry'].endswith((':05d8',':05f6'))]
    seg,off=[int(v,16) for v in item['ghidra_entry'].split(':')]
    d.entries['loadSave']=(seg-4096,off)
    d.entries['readBanks']=(seg-4096,off+0x193)
    from verify_strategic import complete_save_reader, PLAN_BASE, PLAN_BYTES
    assert d.cpu.mem_read(d.location('readBanks'),2)==b'\x80\x3e'
    ds=d.cpu.reg_read(UC_X86_REG_DS)*16
    d.cpu.mem_write(ds+d.word(d.location('readBanks',2)),b'\x00')
    d.cpu.reg_write(UC_X86_REG_DI,7);d.cpu.reg_write(UC_X86_REG_BP,0xfb00)
    d.cpu.mem_write(STACK+0xfafa,bytes(4))
    pos=0; reads=[]
    def read(cpu,*_):
        nonlocal pos
        fd,a,sg,size=struct.unpack('<4H',d.args(8))
        assert fd==7
        addr=sg*16+a
        d.cpu.mem_write(addr,data[pos:pos+size])
        reads.append((addr,size))
        cpu.reg_write(UC_X86_REG_AX,size)
        pos+=size
    d.patch_call('loadSave',0x1b2,read)
    d.patch_call('loadSave',0x204,lambda *_:None)
    complete_save_reader(d,ds)
    d.run('readBanks')
    assert [n for _,n in reads]==[2,84,12003,56944,17472,17472,4,8634,4,2972]+[1068]*8+[1200]
    assert pos==125335
    assert d.cpu.mem_read(PLAN_BASE,8*PLAN_BYTES)==data[115591:115591+8*PLAN_BYTES]
    assert d.cpu.mem_read(reads[-1][0],1200)==data[pos-1200:pos]
    assert d.cpu.mem_read(reads[2][0],12003)==gs and d.cpu.mem_read(reads[3][0],56944)==bank

def compare_open_city_squares(o):
    city = bytearray(65)
    struct.pack_into("<hh", city, 0, 7, 13)
    find = o.lib.w2d_findOpenCitySquare
    find.argtypes = [ct.POINTER(ArmyMap), ct.POINTER(CityRecord), ct.POINTER(Point)]
    for counts in ((0,0,0,0), (7,8,8,8), (8,7,8,8), (9,8,7,8),
                   (9,9,8,7), (8,8,8,8), (9,9,9,9)):
        bank = bytearray(initial_armies())
        n = 0
        for square, count in enumerate(counts):
            for _ in range(count):
                struct.pack_into("<hh", bank, n*22, 7+(square & 1), 13+(square >> 1))
                n += 1
        o.fixture(bytes(city), bytes(34944)+bank, n, 3, 100, 1)
        at = Point(-11, -13)
        native = find(ct.byref(o.map), o.cities, ct.byref(at))
        o.dos.cpu.mem_write(STACK+0x300, struct.pack("<hh", -11, -13))
        result, _ = o.dos.run("findCitySpace", 0, 0, 0x300, STACK >> 4, 0x302, STACK >> 4)
        original = struct.unpack("<hh", o.dos.cpu.mem_read(STACK+0x300, 4))
        assert (native, at.x, at.y) == (result & 255, *original), (counts, native, at.x, at.y, original)
    print("City space: seven original results and coordinate pairs matched", flush=True)

def compare_hero_arrivals(o):
    # Recruitment pushes fallback=1. After the call it discards the arguments
    # and immediately calls the allocator, which replaces the return registers.
    entry = o.dos.location("recruit_hero", 0xa9)
    target_seg, target_ip = o.dos.entries["findCitySpace"]
    assert o.dos.cpu.mem_read(entry-5, 5) == bytes.fromhex("6a 01 ff 76 fe")
    assert o.dos.cpu.mem_read(entry, 5) == struct.pack("<BHH", 0x9a, target_ip, target_seg)
    assert o.dos.cpu.mem_read(entry+5, 4) == bytes.fromhex("83 c4 0c 9a")
    city = bytearray(65)
    struct.pack_into("<hh", city, 0, 7, 13)
    choose = o.lib.w2d_chooseHeroArrival
    choose.argtypes = [ct.POINTER(ArmyMap), ct.POINTER(CityRecord), ct.POINTER(ct.c_uint32), ct.POINTER(Point)]
    rng = o.c.ds + o.dos.word(o.dos.location("rand", 6))
    failures = 0
    for count, available in ((0, set()), (32, {(6,12)}), (32, {(7,12),(6,14)}), (32, set())):
        bank = bytearray(initial_armies())
        for i in range(count):
            struct.pack_into("<hh", bank, i*22, 7+(i%2), 13+((i//2)%2))
        tiles = bytearray(34944)
        for y in range(12,15):
            for x in range(6,9):
                tiles[2*(112*y+x)+1] = 0 if (x,y) in available else 0x10
        for start in (1, 77, 0xff00ff00):
            o.fixture(bytes(city), bytes(tiles+bank), count, 3, 100, 1)
            seed, at = ct.c_uint32(start), Point(-1,-1)
            o.dos.cpu.mem_write(rng, struct.pack("<I", start))
            result, _ = o.dos.run("findCitySpace", 0, 1, 0x300, STACK >> 4, 0x302, STACK >> 4)
            original = struct.unpack("<hh", o.dos.cpu.mem_read(STACK+0x300, 4))
            assert choose(ct.byref(o.map), o.cities, ct.byref(seed), ct.byref(at))
            assert (at.x, at.y) == original
            assert seed.value == struct.unpack("<I", o.dos.cpu.mem_read(rng, 4))[0]
            failures += not (result & 255)
    assert failures >= 3  # The recruitment caller still uses the final coordinates.
    print("Hero arrivals: 12 original coordinate and RNG comparisons passed", flush=True)

def first_case(oracle):
    city=bytearray(65);struct.pack_into('<2h',city,0,7,13);city[21:42]=bytes((3,4,8,18,255,1,2,3,0,5,10,2,0,12,14,16,0,9,14,1,0))
    oracle.fixture(bytes(city),bytes(34944)+initial_armies(),0,3,100,1)
    oracle.open(0);oracle.click(False,1);assert oracle.turn()==0;assert oracle.turn()==1
    oracle.click(True,0);assert oracle.turn()==0

def synthetic_cases(o):
    runs=0
    for occupancy in (0,7,8,16,24,31,32):
        for balance in (0,1):
            for bonus in (0,1):
                b=bytearray(initial_armies())
                for i in range(occupancy):
                    off=22*i
                    struct.pack_into('<hhbb',b,off,14+(i//8)%2,10+(i//8)//2,1,3)
                # Use a vacancy below the high-water index as well as a new last record.
                raw=bytearray(130)
                for i in range(2):
                    c=memoryview(raw)[65*i:65*i+65]
                    struct.pack_into('<hh',c,0,14+12*i,10+4*i);c[21]=3
                    c[22:26]=bytes((4,9,4,255));c[26:30]=bytes((1,2,7,9))
                    c[30:34]=bytes((7,2,5,6));c[34:38]=bytes((14,10,12,0));c[38:42]=bytes((7,11,9,0))
                    c[44]=255
                o.fixture(bytes(raw),bytes(34944)+b,occupancy,3,balance,bonus)
                o.prod.view=bonus
                o.game.camera[:]=(0,0,50,50,25,25)
                o.dos.cpu.mem_write(o.core.gs+0x175,bytes(o.game.camera))
                o.open(0);o.click(False,2);o.click(False,2);o.click(False,3)
                assert o.turn(1)==0
                got=o.turn(2)
                assert got==int(balance>0 and occupancy<32)
                o.click(False,1);assert o.turn(3)==0
                o.click(True,0);assert o.turn(4)==0
                runs+=1
    return runs

def vector_case(o, standard=None):
    cities=bytearray(130)
    for i in range(2):
        struct.pack_into('<hh',cities,65*i,14+8*i,10)
        cities[65*i+21]=3
    cities[22]=4
    cities[26]=4
    cities[44:46]=bytes((4,1))
    target=22 if standard is None else 32
    delivery=(22,10) if standard is None else (-2,-2)
    struct.pack_into('<hhh',cities,49,1,*delivery)
    occupied={'enemy':1,'full':8,'room':7}.get(standard,0)
    records=bytearray(initial_armies())
    for i in range(occupied):
        struct.pack_into('<hhbb',records,22*i,target,10,1,2 if standard=='enemy' else 3)
    o.fixture(bytes(cities),bytes(34944)+records,occupied,3,100,0)
    o.game.movement_cities=(City*2)(City(Point(14,10),3),City(Point(22,10),3))
    o.map.finder=ct.pointer(Finder())
    o.map.types=(U8*29)()
    o.map.types[4]=1
    # Recover the per-type transport table operand from the landing check.
    o.dos.cpu.mem_write(o.sync_start,b'\x55')
    o.dos.cpu.ctl_remove_cache(o.sync_start,o.sync_start+8)
    seg=o.dos.entries['turnProduction'][0]
    code=bytes(o.dos.cpu.mem_read(seg*16+0xc56,140))
    offset=code.index(bytes.fromhex('80bf'))+2
    transport=struct.unpack_from('<H',code,offset)[0]
    o.dos.cpu.mem_write(o.c.ds+transport+6*4,bytes([1]))
    if standard is not None:
        code=bytes(o.dos.cpu.mem_read(seg*16+0x14,2074))
        signature=bytes.fromhex('9a5108')
        assert code.count(signature)==1
        off=code.index(signature)
        standard_entry=struct.unpack_from('<H',code,off+3)[0]*16+0x851
        # Match both possible inputs of the original uninitialized enemy flag.
        o.prod.initial_standard_block=255 if standard=='stale' else 0
        def stack_input(cpu,*_):
            frame=16*cpu.reg_read(UC_X86_REG_SS)+cpu.reg_read(UC_X86_REG_BP)
            o.c.write(frame-24,o.prod.initial_standard_block)
        frame_ready=seg*16+0x1a
        assert o.dos.cpu.mem_read(frame_ready-3,3)==bytes.fromhex('83ec1c')
        o.dos.cpu.hook_add(UC_HOOK_CODE,stack_input,begin=frame_ready,end=frame_ready)
        assert standard_entry==o.dos.location('standardPlantedAt')
        road_base=o.dos.word(standard_entry+0x4e)*16
        o.prod.items=(U8*(29*8))()
        o.prod.roads=(U8*17472)()
        item=bytearray(29)
        item[22]=1
        struct.pack_into('<hh',item,25,target,10)
        ct.memmove(ct.addressof(o.prod.items.contents)+3*29, bytes(item), 29)
        o.dos.cpu.mem_write(o.core.gs+0xce9+3*29,bytes(item))
        bits=0 if standard=='absent' else 0x40
        o.prod.roads[1120+target]=bits
        o.dos.cpu.mem_write(road_base+1120+target,bytes([bits]))
        fn=o.lib.w2d_standardPlantedAt
        fn.argtypes=[ct.POINTER(Production),ct.c_int,ct.POINTER(Point)]
        for side in range(8):
            planted,_=o.dos.run('standardPlantedAt',side,0x6100,STACK>>4,0x6102,STACK>>4)
            point=Point()
            assert fn(ct.byref(o.prod),side,ct.byref(point))==planted
            assert (point.x,point.y)==struct.unpack('<hh',o.dos.cpu.mem_read(STACK+0x6100,4))
    if standard=='absent':
        assert o.turn(2)==1 and o.prod.reports[0].kind==2
        assert bytes(o.cities[0])[49:55]==struct.pack('<hhh',0,-2,-2)
        return
    assert o.turn(2)==1 and o.prod.reports[0].kind==1
    if standard=='unplanted':
        o.prod.roads[1120+target]=0
        o.dos.cpu.mem_write(road_base+1120+target,bytes([0]))
    if standard=='carried':
        o.prod.items[3*29+22]=3
        o.dos.cpu.mem_write(o.core.gs+0xce9+3*29+22,bytes([3]))
    assert o.prod.reports[0].destination==(1 if standard is None else 103)
    assert o.turn(3)==0 and o.armies[occupied].bytes14[2]==102
    if standard in ('enemy','full','unplanted','carried','stale'):
        assert o.turn(4)==0 and o.armies[occupied].position.x==-1 and o.armies[occupied].bytes14[2]==101
        assert o.turn(5)==0 and o.armies[occupied].bytes14[2]==102
        assert o.turn(6)==2
        assert (o.armies[occupied].position.x,o.armies[occupied].position.y)==(14,10)
        return
    assert o.turn(4)==1 and o.prod.reports[0].kind==0
    assert (o.armies[occupied].position.x,o.armies[occupied].position.y)==(target,10)


def scenario_case(oracle,path):
    data=path.read_bytes()
    n=struct.unpack_from('<H',data,0x157b)[0]
    raw=data[0x157d:0x157d+65*n]
    # Scenario creation fills the raw army bank with zeros. Isolate this order from
    # the unrecovered distribution of starting units with a known empty roster.
    records=bytearray(raw)
    for i in range(n): records[65*i+45]=0
    choice=None
    for i in range(n):
        c=raw[65*i:65*(i+1)]
        if c[21]>=8:continue
        for slot in range(4):
            unit=c[22+slot]
            if unit<29 and 0<c[26+c[22:26].index(unit)]<=10:
                choice=(i,c[21],slot,c[26+c[22:26].index(unit)]);break
        if choice is not None:break
    if choice is None:
        # The owned SEVERUS cities in the installed template have no selectable
        # production type. Verify the disabled slot and Stop on its genuine data.
        city=next(i for i in range(n) if raw[65*i+21]<8)
        side=raw[65*city+21]
        oracle.fixture(bytes(records),path.with_suffix('.MAP').read_bytes()[:34944]+initial_armies(),0,side,1,0)
        oracle.open(city);oracle.click(False,0);oracle.click(True,0);assert oracle.turn()==0
        return 1
    city,side,slot,duration=choice
    tiles=path.with_suffix('.MAP').read_bytes()[:34944]
    gold=struct.unpack_from('<h',data,0x185+side*20)[0]
    oracle.fixture(bytes(records),tiles+initial_armies(),0,side,gold,0)
    oracle.open(city);oracle.click(False,slot)
    count=0
    for t in range(duration):count+=oracle.turn(2+t)
    assert count==int(gold>0),(path,city,slot,count,gold)
    return 1

def save_case(oracle,path):
    data=path.read_bytes()
    assert data[:2]==bytes((1,0))
    gs=data[86:86+12003];bank=data[86+12003:86+12003+56944]
    n=struct.unpack_from('<h',gs,0x157b)[0]
    active=struct.unpack_from('<h',gs,0x181)[0]
    turn=struct.unpack_from('<h',gs,0x135)[0]
    original_side=struct.unpack_from('<h',gs,0x110)[0]
    cases=0;recruits=0
    for side in [original_side,0,2]:
        gold=struct.unpack_from('<h',gs,0x185+side*20)[0]
        bonus=struct.unpack_from('<h',gs,0xf0+side*2)[0]
        raw=gs[0x157d:0x157d+65*n]
        oracle.fixture(raw,bank,active,side,gold,bonus)
        city=next(i for i in range(n) if raw[65*i+21]==side and raw[65*i+22]<29)
        oracle.open(city)
        oracle.click(False,0)
        recruits+=oracle.turn(turn)
        cases+=1
    return cases,recruits

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('library',type=Path);p.add_argument('--research',type=Path,required=True);p.add_argument('--edition',choices=EDITIONS)
    p.add_argument('--install',type=Path)
    a=p.parse_args()
    if not __debug__:raise SystemExit('Enable Python assertions.')
    lib=setup_library(a.library)
    for edition in ((a.edition,) if a.edition else EDITIONS):
        o=ProductionOracle(lib,a.research,edition);compare_open_city_squares(o);compare_hero_arrivals(o);first_case(o)
        for standard in (None,'planted','unplanted','carried','enemy','full','room','stale','absent'):
            vector_case(ProductionOracle(lib,a.research,edition),standard)
        synthetic=synthetic_cases(o)
        direct=direct_recruits(o)
        read_saved_banks(lib,a.research,edition,a.research/'references/tournament/A19T21S1.SAV')
        count,units=save_case(o,a.research/'references/tournament/A19T21S1.SAV')
        scenarios=0
        if a.install:
            paths=sorted((a.install/'SCENARIO').glob('*/*.SCN'))
            assert paths
            for path in paths:
                try:scenarios+=scenario_case(o,path)
                except Exception as e:raise AssertionError((edition,path)) from e
        print(f'{edition}: {synthetic+1} synthetic sequences, nine vector routes, {direct} direct recruits, {count} tournament save cases ({units} recruits), {scenarios} scenario production orders passed.',flush=True)

if __name__=='__main__':main()
