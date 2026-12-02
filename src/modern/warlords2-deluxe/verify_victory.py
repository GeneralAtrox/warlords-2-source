"""Compare Deluxe conquest controls, production losses, payouts and razed city state to retail DOS."""
import argparse
import ctypes as ct
import itertools
import struct
from pathlib import Path

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_AX
from verify_assaults import Assault,Cities,CityRecord,far,put
from verify_combat import Combat,Controller,EDITIONS,Gameplay,I16,STACK,U8,configure,configure_army,configure_orders,native_library,signatures
from verify_armies import ArmyMap
from verify_originals import HERE, U32, read_rows


class Loss(ct.Structure):
    _fields_=[('count',I16),('total',I16),('remaining',I16),('types',I16*3),('gold',I16*3)]

SERVICE=ct.CFUNCTYPE(None,ct.c_void_p,ct.c_int,I16,I16)

class Panel(ct.Structure):
    _fields_=[(n,I16) for n in ('mode','action','city','x','y','slot','windows')]

class Victory(ct.Structure):
    _fields_=[('game',ct.POINTER(Assault)),('map',ct.POINTER(ArmyMap)),('seed',ct.POINTER(U32)),
              ('costs',ct.POINTER(I16)),('levels',ct.POINTER(I16))]+[(n,I16) for n in
              ('side','city','previous','raze','active','display','network','quest','quest_type','quest_city','visible')]+[
                  ('penalties',I16*8),('initial_cost',I16),('loss',Loss),('panel',Panel),('context',ct.c_void_p),('event',SERVICE)]

def configure_victory(lib):
    ptr=ct.POINTER(Victory)
    lib.w2d_beginConquest.argtypes=[ptr,I16,I16,I16];lib.w2d_beginConquest.restype=I16
    lib.w2d_victoryLegal.argtypes=[ptr];lib.w2d_victoryLegal.restype=U8
    lib.w2d_victoryEvent.argtypes=[ptr,I16,I16];lib.w2d_victoryEvent.restype=I16
    lib.w2d_razeCityMap.argtypes=[ptr,I16,I16];lib.w2d_razeCityMap.restype=I16
    lib.w2d_sendRazeOrder.argtypes=[ptr,I16,I16,I16]
    for n in ('countCityProduction','cityProductionLevel'):
        fn=getattr(lib,'w2d_'+n);fn.argtypes=[ct.POINTER(CityRecord)];fn.restype=I16
    for n in ('findPillageAmount','findSackAmount','pillageProduction','sackProduction'):
        fn=getattr(lib,'w2d_'+n);fn.argtypes=[ptr,I16];fn.restype=I16 if n.startswith('find') else None


class Occupation(Cities):
    def __init__(self,c,core):
        super().__init__(c,core)
        d=self.dos
        menu,off=far(d,'manager',0x583)
        assert off==0
        for name,offset in [('menu',0),('raze_action',0x241),('sack_action',0x2ca),('occupy_action',0x31f),
           ('production_panel',0x353),('pillage_action',0x384),('findSackAmount',0x3d9),('findPillageAmount',0x442),
           ('pillageProduction',0x49e),('sackProduction',0x559),('victoryLegal',0x621),('victoryEvent',0x694),
           ('msgSack',0x8b8),('msgPillage',0x974),('msgRaze',0xa30)]:
            if name in d.entries: assert d.entries[name]==(menu,offset)
            d.entries[name]=(menu,offset)
        for name,source,delta in [('countCityProduction','findSackAmount',0xd),('cityProductionLevel','pillageProduction',0xa2),
                                  ('razeCityMap','msgRaze',0x29),('sendRazeOrder','raze_action',0x7d),
                                  ('sendSackOrder','sack_action',0x49),('sendPillageOrder','pillage_action',0x49)]:
            dest=far(d,source,delta)
            if name in d.entries:assert d.entries[name]==dest
            d.entries[name]=dest
        self.in_menu=False
        self.events_menu=[]
        self.native_menu=[]
        self.flag=c.ds+d.word(d.location('menu',0x18))
        self.city_id=c.ds+d.word(d.location('menu',0x34))
        self.previous_owner=c.ds+d.word(d.location('menu',0x30))
        self.active_ui=c.ds+d.word(d.location('msgSack',0x7e))
        self.loss_base=c.ds+d.word(d.location('pillageProduction',0x11))-6
        self.penalty_base=core.gs+d.word(d.location('msgSack',0x6e))
        def words(n):
            return struct.unpack('<'+'h'*n,d.args(2*n))
        def start(*_):
            self.in_menu=True
            if self.v.quest:
                d.cpu.mem_write(c.ds+d.word(d.location('apply',0x15)),c.ptr(1))
        def highlight(*_):
            self.highlight=1+words(3)[1]//77
        d.patch_call('menu',0x167,highlight)
        def commit(*_):
            if self.in_menu:self.events_menu.append((16,0,0))
        d.patch_call('killSender',0x4c,commit)
        start_at=d.location('menu')
        d.cpu.mem_write(start_at,b'\x55')
        d.cpu.hook_add(UC_HOOK_CODE,start,begin=start_at,end=start_at)
        def observer(name,delta,kind,build=lambda:(0,0)):
            def hook(*_):
                if self.in_menu:self.events_menu.append((kind,*build()))
            d.patch_call(name,delta,hook)
        for delta in (0xa1,0x167,0x173,0x18f,0x21d,0x238):
            d.patch_call('menu',delta,lambda *_:None)
        # At SAGE's modal event boundary execute both real registered callbacks.
        input_seg,input_off=far(d,'menu',0x22a)
        d.patch_call('menu',0x22a,lambda *_:None)
        dispatch=(b'\x9a'+struct.pack('<HH',0x621,menu)+b'\x68'+struct.pack('<H',STACK>>4)
                  +b'\x68\x00\x72\x9a'+struct.pack('<HH',0x694,menu)+b'\x83\xc4\x04\xcb')
        d.cpu.mem_write(input_seg*16+input_off,dispatch)
        observer('victoryLegal',7,0,lambda:words(2))
        observer('victoryLegal',0x6c,1)
        observer('victoryEvent',0x7c9-0x694,2,lambda:words(2))
        observer('victoryEvent',0x7d3-0x694,3,lambda:(words(1)[0],0))
        observer('victoryEvent',0x7bb-0x694,4)
        def delegated_input():
            form,offset,segment=struct.unpack('<3H',d.args(6))
            event_type,value=struct.unpack('<2h',d.cpu.mem_read(segment*16+offset,4))
            assert event_type==18
            return form,value
        observer('victoryEvent',0x7ee-0x694,5,delegated_input)
        observer('occupy_action',3,6)
        observer('occupy_action',0xe,7,lambda:(words(3)[0],words(3)[2]))
        observer('raze_action',0x52,8,lambda:(self.v.city,0))
        observer('occupy_action',0x25,9,lambda:(words(5)[0],words(5)[2]))
        observer('production_panel',0x27,10,lambda:(self.v.city,words(3)[0]))
        d.entries['cityPanel']=far(d,'production_panel',0x27)
        d.cpu.mem_write(d.location('cityPanel'),b'\x55')
        self.panel_base=c.ds+d.word(d.location('cityPanel',0x2f))
        self.windows=c.ds+d.word(d.location('cityPanel',0x3b))
        for delta in (0x157,0x15d):d.patch_call('cityPanel',delta,lambda *_:None)
        self.modal_choice=0
        def modal_end(cpu,*_):
            self.modal_choice=cpu.reg_read(UC_X86_REG_AX)
        at=d.location('menu',0x22f)
        d.cpu.hook_add(UC_HOOK_CODE,modal_end,begin=at,end=at)
        observer('msgPillage',0x96,13,lambda:(words(1)[0],0))
        observer('msgPillage',0xb1,14)
        def visible(cpu,*_):
            if self.in_menu:cpu.reg_write(UC_X86_REG_AX,self.v.visible)
        d.patch_call('msgRaze',0x6c,visible)
        observer('msgRaze',0x98,15,lambda:words(3)[:2])

    def record_packet(self,msg,body):
        if self.in_menu:
            if msg in (0x51,0x52,0x53):
                side,index,penalty=struct.unpack('<3h',body)
                assert side==self.v.side and index==self.v.city
                self.events_menu.append((11,msg,penalty))
                return
            if msg==0x55:
                side,index,kind=struct.unpack('<3h',body)
                assert side==self.v.side
                self.events_menu.append((12,index,kind))
                return
        super().record_packet(msg,body)

    def prepare(self,orders,m,b,s,armies):
        d,c=self.dos,self.c
        self.v=Victory();v=self.v
        v.game=ct.pointer(s);v.map=ct.pointer(m)
        v.seed=ct.cast(ct.byref(b,b.__class__.seed.offset),ct.POINTER(U32))
        costs=(I16*29)(*((-1 if i%2 else 1)*(2*i+11) for i in range(29)))
        v.costs=costs;v.levels=orders.levels
        v.side=3;v.city=1;v.previous=self.defender;v.raze=self.allowed;v.display=self.ui
        v.active=1;v.quest=self.quest;v.quest_type=self.quest_type;v.quest_city=1
        v.visible=self.visible;v.network=self.network
        v.panel=Panel(2 if self.ui else 1,3,1 if self.ui else -1,20,21,4,1 if self.ui else 0)
        for offset,value in zip((0,2,6,8,10,12),(v.panel.mode,v.panel.action,v.panel.city,v.panel.x,v.panel.y,v.panel.slot)):
            c.write(self.panel_base+offset,value)
        c.write(self.windows,v.panel.windows)
        c.write(self.active_ui-4,3)
        c.write(self.core.gs+0x124,0)
        orders.levels[3]=self.level
        c.write(c.level_at+6,self.level)
        d.cpu.mem_write(self.active_ui+1,bytes([v.network]))
        v.penalties[:]=[i*3 for i in range(8)]
        self.dos.cpu.mem_write(self.penalty_base,bytes(v.penalties))
        v.loss=Loss(11,23,29,(I16*3)(31,32,33),(I16*3)(41,42,43))
        for delta,what in [(0,bytes(v.loss.gold)),(6,struct.pack('<hhh',v.loss.total,v.loss.remaining,v.loss.count)),(12,bytes(v.loss.types))]:
            d.cpu.mem_write(self.loss_base+delta,what)
        for i,cost in enumerate(costs):
            slot=(i*7)%29
            d.cpu.mem_write(STACK+0x4000+62*slot+30,struct.pack('<h',cost))
        for i in range(4):s.cities[1].data[0x16+i]=(i*4+2) if i<self.slots else 255
        s.cities[1].data[0x14]=3
        d.cpu.mem_write(c.city_at+65,bytes(s.cities[1]))
        c.write(self.core.gs+0x114,v.raze)
        c.write(self.core.gs+0x11e,1 if v.quest else 0)
        quest=self.core.gs+0x1103+3*12
        d.cpu.mem_write(quest,struct.pack('<4h',int(bool(v.quest)),v.quest_type,1,v.quest_city))

        d.cpu.mem_write(self.active_ui,bytes([v.display]))
        d.cpu.mem_write(STACK+0x7200,struct.pack('<2h',self.input_type,self.input_value))
        self.in_menu=False;self.events_menu=[];self.native_menu=[]
        v.event=SERVICE(lambda ctx,k,a,b:self.native_menu.append((k,a,b)))

    def choose(self):
        self.default=self.lib.w2d_beginConquest(ct.byref(self.v),3,self.v.previous,1)
        self.lib.w2d_victoryLegal(ct.byref(self.v))
        self.action_result=self.lib.w2d_victoryEvent(ct.byref(self.v),self.input_type,self.input_value)

    def exercise(self,lib,typ,val,slots,ui,allow,visible,quest=0,quest_type=0,level=0,network=0,defender=2):
        self.lib=lib;self.defender=defender;self.input_type=typ;self.input_value=val;self.slots=slots
        self.level=level;self.network=network;self.ui=ui;self.allowed=allow;self.visible=visible;self.quest=quest;self.quest_type=quest_type
        self.in_menu=False
        result=self.fixture(lib,1,41,defender,0,0,0,self)
        assert result==1
        assert self.highlight==self.default
        assert self.modal_choice==self.action_result
        assert self.dos.word(self.previous_owner)==self.v.previous
        assert self.dos.word(self.city_id)==self.v.city
        panel=self.v.panel
        stored=[I16(self.dos.word(self.panel_base+k)).value for k in (0,2,6,8,10,12)]
        assert stored==[panel.mode,panel.action,panel.city,panel.x,panel.y,panel.slot],stored
        assert self.events_menu==self.native_menu,(self.events_menu,self.native_menu)
        assert bytes(self.v.penalties)==self.dos.cpu.mem_read(self.penalty_base,16)
        assert self.dos.cpu.mem_read(self.flag,1)[0]==self.v.active
        assert self.dos.cpu.mem_read(self.loss_base,18)==bytes(self.v.loss.gold)+struct.pack('<3h',self.v.loss.total,self.v.loss.remaining,self.v.loss.count)+bytes(self.v.loss.types)
        self.in_menu=False


    def direct(self,lib):
        v,d=self.v,self.dos
        city=v.game.contents.cities[1]
        self.in_menu=True
        checks=0
        for mask,price in itertools.product(range(16),(0,19,-15,-32768)):
            for i in range(4):
                kind=(4*i+2)
                city.data[0x16+i]=kind if mask&(1<<i) else 255
                v.costs[kind]=price if i%2==0 else I16(price+5).value
                slot=(kind*7)%29
                d.cpu.mem_write(STACK+0x4000+62*slot+30,struct.pack('<h',v.costs[kind]))
            snapshot=bytes(city)
            initial=Loss(7,17,13,(I16*3)(21,22,23),(I16*3)(31,32,33))
            v.initial_cost=17
            for routine in ('countCityProduction','cityProductionLevel','findPillageAmount','findSackAmount','pillageProduction','sackProduction'):
                ct.memmove(ct.byref(city),snapshot,65)
                d.cpu.mem_write(self.c.city_at+65,snapshot)
                v.loss=initial
                d.cpu.mem_write(self.loss_base,bytes(initial.gold)+struct.pack('<3h',initial.total,initial.remaining,initial.count)+bytes(initial.types))
                # Missing production IDs make the original lookup leave its local
                # descriptor untouched. Supply the initial word for holes explicitly.
                d.cpu.mem_write(STACK+0xfd00,struct.pack('<h',v.initial_cost)*120)
                ax,_=d.run(routine,1)
                fn=getattr(lib,'w2d_'+routine)
                if routine in ('countCityProduction','cityProductionLevel'):assert I16(ax).value==fn(ct.byref(city))
                elif routine.startswith('find'):assert I16(ax).value==fn(ct.byref(v),1),(routine,mask,price,ax)
                else:
                    fn(ct.byref(v),1)
                    assert d.cpu.mem_read(self.c.city_at+65,65)==bytes(city),(routine,mask,price)
                    assert d.cpu.mem_read(self.loss_base,18)==bytes(v.loss.gold)+struct.pack('<3h',v.loss.total,v.loss.remaining,v.loss.count)+bytes(v.loss.types),(routine,mask,price)
                checks+=1
        for old,x,y in itertools.product((0,5,7,15),(14,15),(12,13)):
            for i in range(4):
                other=v.game.contents.cities[i]
                other.data[0x2c]=3;other.data[0x2d]=4
                put(other,0x31,1 if i<3 else 0,14 if i!=2 else 29,12)
                d.cpu.mem_write(self.c.city_at+65*i,bytes(other))
            city.data[0x15]=old;v.game.contents.movement_cities[1].owner=old
            d.cpu.mem_write(self.c.city_at+65,bytes(city))
            assert d.run('razeCityMap',x,y)[0]==lib.w2d_razeCityMap(ct.byref(v),x,y)==1
            assert ct.string_at(v.game.contents.cities,260)==d.cpu.mem_read(self.c.city_at,260)
            assert ct.string_at(v.map.contents.tiles,34944)==d.cpu.mem_read(d.map_base,34944)
            checks+=1
        for post_capture in (0,1,256,-256,257):
            self.events_menu=[];self.native_menu=[]
            d.run('sendRazeOrder',v.side,1,post_capture)
            lib.w2d_sendRazeOrder(ct.byref(v),v.side,1,post_capture)
            assert self.events_menu==self.native_menu
            assert bytes(v.penalties)==d.cpu.mem_read(self.penalty_base,16)
            assert d.cpu.mem_read(self.core.seed,4)==bytes(v.seed.contents)
            checks+=1
        self.in_menu=False
        return checks


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('library',type=Path);p.add_argument('--research',type=Path,required=True)
    args=p.parse_args()
    if not __debug__:raise SystemExit('Enable Python assertions.')
    lib=native_library(args.library);configure(lib);configure_army(lib);configure_orders(lib);signatures(lib);configure_victory(lib)
    from verify_assaults import Orders,Battle,Roster
    lib.w2d_resolveCityAssault.argtypes=[ct.POINTER(Orders),I16,ct.POINTER(Battle),ct.POINTER(Roster),ct.POINTER(Assault)]
    lib.w2d_resolveCityAssault.restype=I16
    for version in EDITIONS:
        d=Gameplay(args.research,version);d.setup()
        o=Occupation(Controller(d,lib),Combat(d))
        for action,name in (('raze_action','chooseRaze'),('sack_action','chooseSack'),
                            ('occupy_action','chooseOccupy'),('pillage_action','choosePillage'),
                            ('production_panel','openOccupiedProduction')):
            assert d.entries[action]==d.entries[name],(version,name)
        # Compare both partial entry locations reached through actual calls with their records.
        partial={row['full_routine_entry'] for row in read_rows(HERE/'combat-coverage.tsv') if row['edition']==version}
        for name in ('menu','cityPanel'):
            seg,off=d.entries[name]
            assert f'{seg+0x1000:04x}:{off:04x}' in partial
        n=0
        for choice,slots,ui in itertools.product(range(1,5),range(5),(0,1)):
            try:o.exercise(lib,9,choice,slots,ui,1,1)
            except Exception as e:raise AssertionError((version,choice,slots,ui)) from e
            n+=1
        for key in (13,79,80,82,83,111,112,114,115,241,0):
            o.exercise(lib,5,key,3,1,0,0);n+=1
        for qtype,slots in ((5,4),(6,4),(6,1),(6,0)):
            o.exercise(lib,5,13,slots,1,1,0,1,qtype);n+=1
        for level,display,network in itertools.product((1,2),(0,1),(0,1)):
            o.exercise(lib,9,2,3,display,1,0,level=level,network=network);n+=1
        for typ,val in ((9,0),(9,5),(18,6),(0,1)):
            o.exercise(lib,typ,val,2,0,1,0);n+=1
        o.exercise(lib,9,1,3,1,1,1,defender=15);n+=1
        direct=o.direct(lib)
        print(f'{version}: {n} capture-to-conquest menu actions and {direct} direct comparisons passed.',flush=True)

if __name__=='__main__':main()
