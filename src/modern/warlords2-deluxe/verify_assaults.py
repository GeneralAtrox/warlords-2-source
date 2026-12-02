"""Compare ordinary city combat from selected army and raw city/army state through packet delivery."""
import argparse
import ctypes as ct
import itertools
import hashlib
import struct
from pathlib import Path

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_AX
from verify_armies import Army
from verify_gameplay import City, Table
from verify_originals import HERE,read_rows
from verify_combat import Battle, Combat, Controller, EDITIONS, EVENT, FieldCombat, Gameplay, I16, Orders, PA, Point, Roster, STACK, U8, configure, configure_army, configure_orders, native_library, signatures

class CityRecord(ct.Structure):
    _fields_=[('data',U8*65)]

class Bonuses(ct.Structure):
    _fields_=[('personal',I16*4),('army',I16*4),('enemy',I16),('ability',I16)]

class Assault(ct.Structure):
    _fields_=[('cities',ct.POINTER(CityRecord)),('n',I16),('gold',I16*8),('cap',I16),('turn',I16),('medal_excluded',U8*29),('movement_cities',ct.POINTER(City)),('camera',I16*6),('units',ct.POINTER(Bonuses))]

def put(c,off,*values):
    data=struct.pack('<'+'h'*len(values),*values)
    c.data[off:off+len(data)]=data

def far(d,name,disp):
    at=d.location(name,disp)
    assert d.cpu.mem_read(at,1)==b'\x9a',(name,disp)
    off,seg=struct.unpack('<HH',d.cpu.mem_read(at+1,4))
    return seg,off

class Cities(FieldCombat):
    def __init__(self,controller,core):
        super().__init__(controller,core)
        d=self.dos
        d.entries['manager']=(d.entries['runFight'][0],0)
        d.entries['stage']=far(d,'manager',0x2e2)
        d.entries['terrain']=(d.entries['stage'][0],0)
        d.entries['unitdef']=far(d,'stage',0x9a5-0x8d)
        d.patch_call('unitdef',5,lambda *_:None)
        d.patch_call('unitdef',0x46,lambda *_:None)
        self.unitptr=controller.ds+d.word(d.location('unitdef',0x13))
        self.city_packet=self.record_packet
        def history(cpu,*_):
            words=struct.unpack('<6H',d.args(12))
            self.events.append((17,words[3],None))
        def loot(cpu,*_):
            if not self.active:return
            words=struct.unpack('<4H',d.args(8))
            self.events.append((18,words[3],None))
        d.patch_call('apply',0xce,history)
        d.patch_call('apply',0x479,loot)
        d.patch_call('apply',0x487,lambda *_:None)
        d.patch_call('apply',0x493,lambda *_:None)
        d.patch_call('apply',0x5ec,lambda *_:self.events.append((15,3,None)))
        # Run the original city recount. It supplies the defender's share of the treasury.
        recount=far(d,'apply',0x2fc)
        d.cpu.mem_write(16*recount[0]+recount[1],b'\x55')
        # The 0x14 and 0x1d receivers draw the city/economy panel after updating memory.
        # Find those calls in the original switch, by command number, in every release.
        switch=d.location('commandSwitch')
        head=bytes(d.cpu.mem_read(switch,96))
        table=struct.unpack_from('<H',head,head.index(b'\x2e\xff\xa7')+3)[0]
        net=d.entries['commandSwitch'][0]
        for cmd,body_length in ((0x14,95),(0x1d,150),(0x27,60)):
            dest=d.word(net*16+table+2*(cmd-4))
            label='packet'+str(cmd)
            d.entries[label]=(net,dest)
            code=bytes(d.cpu.mem_read(d.location(label),body_length))
            if cmd==0x14:
                copycall=code.index(b'\xb9\x41\x00\x9a')+3
                d.patch_call(label,copycall+5,lambda *_:None)
            if cmd==0x1d:
                draw=code.index(b'\x9a',code.index(b'\x85\x01\x00\x00')+4)
                d.patch_call(label,draw,lambda *_:None)
            if cmd==0x27:
                self.paint=far(d,label,code.index(b'\x50\x9a')+1)


        for delta in (0x1c4,0x31c,0x326,0x32c,0x338,0x3ab,0x4c5,0x521,0x547,0x54c):
            d.patch_call('manager',delta,lambda *_:None)
        # Disable the battle camera flyover and close the ordinary post-battle panel.
        d.patch_call('manager',0x2ba,lambda cpu,*_:cpu.reg_write(UC_X86_REG_AX,0))
        d.patch_call('manager',0x539,lambda cpu,*_:cpu.reg_write(UC_X86_REG_AX,1))
        rewards=far(d,'manager',0x515)
        d.entries['medals']=rewards
        self.medal_rolls=set()
        def medal_event(*_):
            self.medal_seed=bytes(d.cpu.mem_read(core.seed,4))
            self.events.append((19,struct.unpack('<h',d.args(2))[0],None))
        start=16*rewards[0]+rewards[1]
        d.cpu.hook_add(UC_HOOK_CODE,medal_event,begin=start,end=start)
        d.patch_call('manager',0x583,lambda *_:self.events.append((20,struct.unpack('<6H',d.args(12))[-1],None)))
        def start_apply(cpu,*_):
            self.active=True
            self.won=struct.unpack('<H',d.args(2))[0]
        def end_apply(cpu,*_):
            self.active=False
            self.control=cpu.reg_read(UC_X86_REG_AX)
        d.cpu.hook_add(UC_HOOK_CODE,start_apply,begin=d.location('apply'),end=d.location('apply'))
        ret=d.location('manager',0x4bf)
        d.cpu.hook_add(UC_HOOK_CODE,end_apply,begin=ret,end=ret)
        # Packet 7 updates the selected-unit display. 0x22 redraws the map/panel.
        for cmd in (7,0x22):
            dest=d.word(net*16+table+2*(cmd-4))
            name='packet'+str(cmd)
            d.entries[name]=(net,dest)
            data=bytes(d.cpu.mem_read(net*16+dest,50))
            if cmd==7:
                where=data.index(b'\x9a')
                d.patch_call(name,where,lambda *_:None)
            else:
                for where in (data.index(b'\x9a'),data.index(b'\x9a',data.index(b'\x9a')+5)):
                    d.patch_call(name,where,lambda *_:None)

    def check_entries(self,lib,research,edition):
        d=self.dos
        assert self.paint == d.entries['setCityTileOwner'] and d.entries['terrain'] == d.entries['battleTerrain']
        source=(research/'references/local-builds'/EDITIONS[edition]/'W2.EXE').read_bytes()
        for row in read_rows(HERE/'combat-coverage.tsv'):
            if row['edition']!=edition:continue
            start=int(row['original_file_offset'],16)
            length=int(row['full_routine_bytes'])
            assert hashlib.sha256(source[start:start+length]).hexdigest()==row['full_routine_sha256']
        tiles=(U8*(2*112*156))()
        classes=(ct.c_int8*256)()
        table=Table(tiles,classes,None)
        checks=0
        for cl,flags in itertools.product(range(-1,13),(0,0x20)):
            classes[10]=cl
            tiles[2*(12*112+14)]=10;tiles[2*(12*112+14)+1]=flags
            d.cpu.mem_write(d.classes,bytes(classes));d.cpu.mem_write(d.map_base,bytes(tiles))
            original=d.run('battleTerrain',14,12)[0]
            assert original==lib.w2d_battleTerrain(ct.byref(table),14,12)
            checks+=1
        for side,point in itertools.product((*range(8),15),((0,0),(110,154))):
            tiles[:]=bytes([0xad])*len(tiles)
            city=CityRecord();put(city,0,*point)
            d.cpu.mem_write(d.map_base,bytes(tiles));d.cpu.mem_write(STACK+0x3000,bytes(city))
            d.run('setCityTileOwner',0x3000,STACK>>4,side)
            lib.w2d_setCityTileOwner(tiles,ct.byref(city),side)
            assert bytes(tiles)==d.cpu.mem_read(d.map_base,len(tiles))
            checks+=1
        return checks

    def record_packet(self,msg,body):
        if msg in (7,0x22): return
        if msg==0x14:
            index=struct.unpack_from('<H',body)[0]
            assert body[2:]==bytes(self.dos.cpu.mem_read(self.c.city_at+65*index,65))
            self.events.append((12,index,None))
        elif msg==0x1d:
            side,change=struct.unpack('<hh',body)
            self.gold_packets.append((side,change));self.events.append((13,change,None))
        elif msg==0x27:
            index,side=struct.unpack('<hh',body)
            assert side==3
            self.events.append((14,index,None))
        elif msg==0x55:
            side,index,zero=struct.unpack('<3h',body)
            assert side==3 and zero==0
            self.events.append((16,index,None))

    def fixture(self,lib,group,seed,defender,corner,boost,garrison,occupation=None):
        d,c,sbase=self.dos,self.c,self.core.base
        self.active=False
        d.cpu.mem_write(self.sync_start,b'\xcb')
        d.cpu.ctl_remove_cache(self.sync_start,self.sync_start+8)
        orders,m,move,armies=c.order_fixture(group,0,1,18)
        if garrison==32:
            expanded=(Army*42)()
            ct.memmove(expanded,armies,ct.sizeof(armies))
            armies=expanded
            m.armies=armies;m.army_count=len(armies)
            m.selected=ct.pointer(armies[1])
            for j,n in enumerate((0,1,2,3,None,6,None,None)):
                m.group[j]=ct.pointer(armies[n]) if n is not None else None
            c.write(c.army_count,len(armies))
        defenders=list(range(7,11))+list(range(13,41))
        defenders=defenders[:garrison]
        gold=(81 if boost else 2001)
        cities=(CityRecord*4)()
        origin=Point(14,12)
        for i,city in enumerate(cities):
            for at in range(65):city.data[at]=(at*3+11+i)&255
            put(city,0,14 if i==1 else 32+i*4,12 if i==1 else 15+i*3)
            city.data[0x15]=defender if i in (1,2) else i+3
            city.data[0x14]=3
            city.data[0x2f]=3 if boost else 5
            city.data[0x30]=1
            put(city,0x31,1 if i<=2 else 0,14 if i!=2 else 0,12)
            d.cpu.mem_write(c.city_at+65*i,bytes(city))
        catalog=(City*len(cities))(*(City(Point(*struct.unpack_from('<hh',bytes(q))),q.data[0x15]) for q in cities))
        m.finder.contents.world.cities=catalog
        m.finder.contents.world.city_count=len(cities)
        c.write(c.count_at,len(cities))
        definitions=(Bonuses*29)()
        raw=bytearray(62*29)
        for i,unit in enumerate(definitions):
            unit.personal[:]=(i%3-1,0,0,0)
            unit.army[:]=(i%4,0,0,0)
            unit.enemy=-int(i%5==0)
            unit.ability=(i*3)%5 if boost else 0
            slot=(i*7)%29
            struct.pack_into('<h',raw,62*slot,i)
            struct.pack_into('<4h',raw,62*slot+0x20,*unit.personal)
            struct.pack_into('<4h',raw,62*slot+0x28,*unit.army)
            struct.pack_into('<2h',raw,62*slot+0x32,unit.enemy,unit.ability)
        d.cpu.mem_write(STACK+0x4000,bytes(raw))
        d.cpu.mem_write(self.unitptr,struct.pack('<2H',0x4000,STACK>>4))
        s=Assault();s.cities=cities;s.n=4;s.units=definitions;s.cap=3;s.movement_cities=catalog
        s.turn=11 if boost else 25
        c.write(self.core.gs+0x135,s.turn)
        for i in range(29):
            s.medal_excluded[i]=int(i%3==2)
            d.cpu.mem_write(c.transport+6*i+4,bytes([s.medal_excluded[i]]))
        s.gold[:]=[902]*8;s.gold[3]=29997 if boost else 9
        if defender<8:s.gold[defender]=gold
        for i,val in enumerate(s.gold):c.write(self.core.gs+0x185+20*i,val)
        c.write(self.core.gs+0x112,s.cap)
        town=[(14,12),(15,12),(14,13),(15,13)]
        for i,(x,y) in enumerate(town):
            at=2*(112*y+x);m.tiles[at]=10
            m.tiles[at+1]=0x10|defender|(0x20 if boost and i==0 else 0)
        for i,r in enumerate(armies):
            r.kind=(i*3+1)%27
            if boost:r.flags &= 0xefff
            r.bytes8[0]=(14 if (seed&1)==int(i<7) else 1)
            if i in defenders:
                r.owner=defender;r.position=Point(*town[defenders.index(i)%4])
            if garrison==32 and i==41: r.position=Point(80,75)
            if i in (11,12):
                r.owner=defender;r.position=Point(-1,-1);r.bytes14[0]=1;r.bytes14[1]=2 if i==11 else 4
        if not group:
            for j in range(8):
                m.group[j]=ct.pointer(armies[1]) if j==0 else None
                d.cpu.mem_write(c.group+4*j,c.ptr(1) if j==0 else bytes(4))
        c.sync(m,armies)
        # As in ordinary order tests, map legality and city tiles use the original shared records.
        x,y=town[corner]
        res=lib.w2d_orderSelectedArmy(ct.byref(orders),x,y,0)
        original=d.run('orderSelectedArmy',x,y,0,instruction_limit=7000000)[0]
        assert original==res==5,(original,res,x,y)
        x,y=orders.encounter.x,orders.encounter.y
        assert (x,y) in town and (d.word(c.enc_x),d.word(c.enc_y))==(x,y),(x,y,d.word(c.enc_x),d.word(c.enc_y))
        self.point=orders.encounter
        d.cpu.mem_write(self.sync_start,b'\x55')
        d.cpu.ctl_remove_cache(self.sync_start,self.sync_start+8)
        b=Battle();b.seed=seed;b.large_dice=boost
        for i in range(40):b.losses[i]=0xa5
        self.core.stage(b)
        # stage() initializes the seed/arena; the actual staging code reads the game-side globals.
        c.write(c.side_at,3);c.write(c.level_at+6,0)
        c.write(c.count_at,len(cities))
        c.write(self.core.gs+0x112,s.cap)
        d.cpu.mem_write(c.ds+d.word(d.location('apply',0x15)),bytes(4))
        s.camera[:]=(8,8,16,16,12,12) if boost else (0,0,4,4,2,2)
        d.cpu.mem_write(self.core.gs+0x175,bytes(s.camera))
        c.write(self.core.gs+0x11c,0)  # diplomacy does not prompt for this test order.
        self.events=[]; self.city_views=[];self.gold_packets=[]
        if occupation: occupation.prepare(orders,m,b,s,armies)
        self.won=self.control=None
        d.run('manager',x,y,instruction_limit=9000000)
        self.medal_rolls.add(self.medal_seed!=bytes(d.cpu.mem_read(self.core.seed,4)))
        won=self.won
        assert won in (0,1) and self.control==(33 if won else 1),(won,self.control)
        assert d.cpu.mem_read(sbase+0xbc2,2)==bytes([3,defender])
        native=[]; native_views=[]
        def receiver(ctx,kind,p,v,a):
            index=(ct.addressof(a.contents)-ct.addressof(armies))//22 if a else None
            native.append((kind,v,index))
            if kind in (7,9,10):native_views.append((kind,p.x,p.y))
            if kind==20 and occupation: occupation.choose()
        r=Roster();r.event=EVENT(receiver)
        assert lib.w2d_resolveCityAssault(ct.byref(orders),res,ct.byref(b),ct.byref(r),ct.byref(s))==won
        self.core.compare(b)
        assert self.events==native,(self.events,native)
        assert [side for side,_ in self.gold_packets]==([3,defender] if won and defender<8 else [])
        assert b.defenders.count==garrison
        assert self.city_views==native_views,(self.city_views,native_views)
        assert bytes(armies)==d.cpu.mem_read(c.armies,ct.sizeof(armies))
        assert bytes(cities)==d.cpu.mem_read(c.city_at,ct.sizeof(cities))
        assert ct.string_at(m.tiles,2*112*156)==d.cpu.mem_read(d.map_base,2*112*156)
        assert [d.word(self.core.gs+0x185+20*i) for i in range(8)]==list(s.gold)
        assert bytes(s.camera)==d.cpu.mem_read(self.core.gs+0x175,12)
        assert d.word(c.points)==orders.points and d.word(c.count)==orders.count
        assert catalog[1].owner==cities[1].data[0x15]
        for address,army in [(c.selected,m.selected)]+[(c.group+4*i,a) for i,a in enumerate(m.group)]:
            index=(ct.addressof(army.contents)-ct.addressof(armies))//22 if army else None
            assert d.cpu.mem_read(address,4)==(c.ptr(index) if army else bytes(4))
        for count,table,base in [(b.attackers.count,r.attackers,0xcb6),(b.defenders.count,r.defenders,0xcd6)]:
            for i in range(count):
                index=(ct.addressof(table[i].contents)-ct.addressof(armies))//22
                assert c.ptr(index)==d.cpu.mem_read(sbase+base+4*i,4)
        return won

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('library',type=Path)
    p.add_argument('--research',type=Path,required=True);args=p.parse_args()
    if not __debug__:raise SystemExit('Run Python without -O to enable comparisons.')
    lib=native_library(args.library);configure(lib);configure_army(lib);configure_orders(lib);signatures(lib)
    lib.w2d_resolveCityAssault.argtypes=[ct.POINTER(Orders),I16,ct.POINTER(Battle),ct.POINTER(Roster),ct.POINTER(Assault)]
    lib.w2d_resolveCityAssault.restype=I16
    lib.w2d_battleTerrain.argtypes=[ct.POINTER(Table),I16,I16]
    lib.w2d_battleTerrain.restype=I16
    lib.w2d_setCityTileOwner.argtypes=[ct.POINTER(U8),ct.POINTER(CityRecord),I16]
    for version in EDITIONS:
        d=Gameplay(args.research,version);d.setup()
        oracle=Cities(Controller(d,lib),Combat(d))
        checks=oracle.check_entries(lib,args.research,version)
        outcomes=[]
        for case in itertools.product((0,1),(41,48),(2,15),range(4),(0,1),(0,1,4)):
            try:outcomes.append(oracle.fixture(lib,*case))
            except Exception as e:raise AssertionError((version,case)) from e
        for defender in (2,15): outcomes.append(oracle.fixture(lib,1,41,defender,3,1,32))
        assert set(outcomes)=={0,1} and oracle.medal_rolls=={True,False}
        print(f'{version}: {checks} classifier/ownership checks and {len(outcomes)} city orders, {sum(outcomes)} captures and {len(outcomes)-sum(outcomes)} repulses matched.',flush=True)

if __name__=='__main__':main()
