"""Trace the first original computer hero after the human Erythea turn."""
import ctypes as ct
import struct
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_BP
from verify_assaults import far
from verify_originals import END,STACK,U8,I16
from verify_gameplay import Point
from verify_armies import ArmyMap
from verify_orders import ORDER
from verify_production import SavedSession


def trace_computer_hero(o,visited):
    d,s=o.d,o.session
    d.entries['heroAI']=far(d,'armyAI',0x115)
    # The original formatting, planning, progress and order callbacks run.
    # The byte-pattern logger and its presentation callbacks are supplied here.
    # The actual receiver handles local gameplay commands from the human end turn.
    for delta in (0x72,0x7d,0xc6): d.patch_call('armyAI',delta,lambda *_:None)
    o.lib.w2d_prepareComputerHeroOrder.argtypes=[ct.POINTER(SavedSession)]
    at=d.location('heroAI',0x11c)
    def ready(cpu,*_):
        assert o.lib.w2d_prepareComputerHeroOrder(ct.byref(s)) and o.player.dialog==6
        o.same()
        work=STACK+cpu.reg_read(UC_X86_REG_BP)-0x4c
        original=struct.unpack('<32h',cpu.mem_read(work,64))
        assert original[:6]==tuple(o.player.computer_heroes[:6])
        assert original[0]==81 and original[6]==66
        for i in (6,12,18): assert original[i]==o.player.computer_heroes[i]
        visited.append('hero')
    d.cpu.hook_add(UC_HOOK_CODE,ready,begin=at,end=at)
    o.lib.w2d_orderComputerHeroToSite.argtypes=[ct.POINTER(SavedSession)]
    after_choice=d.location('heroAI',0x346)
    def remember_targets(cpu,*_):
        work=STACK+cpu.reg_read(UC_X86_REG_BP)-0x4c
        o.chosen_targets=struct.unpack('<8h',cpu.mem_read(work+48,16))
    d.cpu.hook_add(UC_HOOK_CODE,remember_targets,begin=after_choice,end=after_choice)
    original_steps=[]
    for event,label in ((1,'relocateSelectedArmies'),(2,'finishArmyMoveTile')):
        at=d.location(label)
        def step(*_,event=event):
            if 'hero' in visited: original_steps.append((event,*struct.unpack('<2h',d.args(4))))
        d.cpu.hook_add(UC_HOOK_CODE,step,begin=at,end=at)
    rebuilt_steps=[]
    o.lib.w2d_relocateSelectedArmies.argtypes=[ct.POINTER(ArmyMap),I16,I16]
    o.lib.w2d_finishArmyMoveTile.argtypes=[ct.POINTER(ArmyMap),I16,I16]
    @ORDER
    def deliver(ctx,event,a,b,unit):
        if event==1:
            rebuilt_steps.append((event,a,b))
            o.lib.w2d_relocateSelectedArmies(ct.byref(s.map),a,b)
        elif event==2:
            rebuilt_steps.append((event,a,b))
            o.lib.w2d_finishArmyMoveTile(ct.byref(s.map),a,b)
    final=d.location('armyAI',0x121)
    def ordered(*_):
        o.player.orders.event=deliver
        moved=o.lib.w2d_orderComputerHeroToSite(ct.byref(s))
        o.player.orders.event=ORDER()
        assert original_steps==rebuilt_steps and len(original_steps)>2,(original_steps,rebuilt_steps)
        at=o.ds+d.word(d.location('orderSelectedArmy',0x124f+2-0x1243))
        off,sg=struct.unpack('<HH',d.cpu.mem_read(at,4))
        assert (off,sg)==(0,0) and not s.map.selected
        members=struct.unpack('<16H',d.cpu.mem_read(at-0x24,32))
        assert members[0]+16*members[1]==o.tile_ptr+34944+81*22 and not any(members[2:])
        assert ct.addressof(s.map.group[0].contents)==ct.addressof(s.map.armies[81])
        assert s.map.armies[81].flags&0x40
        assert [msg for msg,body in o.local_packets][-2:]==[8,6]
        assert moved==1 and o.player.dialog==7,(moved,tuple(o.player.computer_heroes))
        o.same()
        assert tuple(o.player.computer_heroes[24:])==o.chosen_targets
        assert o.player.computer_heroes[26]==30 and o.player.computer_heroes[27]==11
        visited.append('ordered')
    d.cpu.hook_add(UC_HOOK_CODE,ordered,begin=final,end=final)
    from verify_computer_cities import trace_cities
    trace_cities(o,visited)

def name_calls(d):
    def near(label,name,off):
        cs,ip=d.entries[name]
        at=d.location(name,off)
        assert d.cpu.mem_read(at,1)==b'\xe8'
        d.entries[label]=cs,ip+off+3+struct.unpack('<h',d.cpu.mem_read(at+1,2))[0]
    near('postures','armyAI',0xce)
    d.entries['diplomacy']=far(d,'armyAI',0xfd)
    near('previousRegion','diplomacy',0x2d)
    near('heroList','heroAI',0x93)
    d.entries['garrisonAI']=far(d,'heroAI',0x114)
    near('rankSites','heroAI',0x316); near('rankItems','heroAI',0x324)
    near('rankCities','heroAI',0x332); near('chooseObjective','heroAI',0x340)
    near('eligibleSite','rankSites',0x1532-0x148e)
    near('eligibleItem','rankItems',0x17b4-0x16f2)
    d.entries['visibleTile']=far(d,'eligibleSite',0x1c45-0x1ba2)
    near('heroOrder','heroAI',0x364)
    d.entries['runOrder']=far(d,'heroOrder',0xe4c-0xa7f)
    d.entries['heroItems']=far(d,'runOrder',0x58)

def direct_hero_checks(o):
    d,s,p=o.d,o.session,o.player
    name_calls(d)
    side=s.world.side
    S=ct.POINTER(SavedSession)
    lib=o.lib
    rng=o.ds+d.word(d.location('rand',6))
    ptr=ct.c_void_p
    lib.w2d_isNearVisibleTile.argtypes=[ptr,I16,I16]
    lib.w2d_isComputerHeroSiteEligible.argtypes=[S,I16,I16]
    lib.w2d_isComputerHeroItemEligible.argtypes=[S,I16]
    lib.w2d_chooseComputerHeroObjective.argtypes=[ptr,ct.c_int,ct.c_int,ct.POINTER(ct.c_uint32)]
    lib.w2d_updateComputerCityPostures.argtypes=[S,ptr]
    lib.w2d_claimUnassignedCityRegion.argtypes=[S,I16]
    lib.w2d_collectComputerHeroes.argtypes=[S,ptr,ptr]
    lib.w2d_collectDroppedHeroItems.argtypes=[S,I16,Point]
    plan=p.plans+1068*side
    dos_plan=STACK+0xb500+1068*side
    def gs_word(at,val):
        b=struct.pack('<h',val)
        ct.memmove(p.state+at,b,2);d.cpu.mem_write(o.gs+at,b)
    def region_records():
        for i in range(s.game.n): assert bytes(s.game.cities[i])==d.cpu.mem_read(o.gs+0x157d+65*i,65)
    for y in (0,65,155):
        for x in (0,49,111):
            for mode in (0,1,2):
                mask=bytearray(17472)
                if mode: mask[112*min(155,y+mode-1)+max(0,x-1)]=32
                elif x<111: mask[112*y+x+1]=0x1f
                d.cpu.mem_write(o.road_ptr,bytes(mask))
                assert d.run('visibleTile',x,y)[0]==lib.w2d_isNearVisibleTile(bytes(mask),x,y)
    d.cpu.mem_write(o.road_ptr,ct.string_at(p.roads,17472))
    for i in range(s.map.ruin_count):
        assert d.run('eligibleSite',i,81)[0]==lib.w2d_isComputerHeroSiteEligible(ct.byref(s),i,81)
    for i in range(22):
        assert d.run('eligibleItem',i)[0]==lib.w2d_isComputerHeroItemEligible(ct.byref(s),i)

    # Drive the closed and open sides of both visibility gates, settlement
    # ownership, occupied ground, used ruins, temple visits and strict range.
    first_item=ct.string_at(p.state+0xce9,29)
    initial_roads=ct.string_at(p.roads,17472)
    for pos in ((48,121),(86,8),(45,110)):
        cell=112*pos[1]+pos[0]
        orig_flags=s.map.tiles[2*cell+1]
        for visible in (0,1):
            mask=bytearray(17472);mask[cell]=32*visible
            d.cpu.mem_write(o.road_ptr,bytes(mask));ct.memmove(p.roads,bytes(mask),len(mask))
            for flags in (0,17,18):
                s.map.tiles[2*cell+1]=flags;d.cpu.mem_write(o.tile_ptr+2*cell+1,bytes([flags]))
                item=bytearray(first_item);item[22]=1;struct.pack_into('<hh',item,25,*pos)
                ct.memmove(p.state+0xce9,bytes(item),29);d.cpu.mem_write(o.gs+0xce9,bytes(item))
                assert d.run('eligibleItem',0)[0]==lib.w2d_isComputerHeroItemEligible(ct.byref(s),0)
        s.map.tiles[2*cell+1]=orig_flags;d.cpu.mem_write(o.tile_ptr+2*cell+1,bytes([orig_flags]))
    ct.memmove(p.state+0xce9,first_item,29);d.cpu.mem_write(o.gs+0xce9,first_item)
    hero=s.map.armies[81]
    old_x,old_y=hero.position.x,hero.position.y
    at=s.map.ruins[30].position; cell=112*at.y+at.x
    flags=s.map.tiles[2*cell+1]
    ct.memmove(p.roads,initial_roads,17472);d.cpu.mem_write(o.road_ptr,initial_roads)
    rawsite=bytearray(ct.string_at(p.state+0x811+31*30,31))
    for radius in (0,1):
        slot=0x48
        ct.memmove(plan+slot,bytes([radius,0]),2);d.cpu.mem_write(dos_plan+slot,bytes([radius,0]))
        for rich in (0,1):
            for kind in (1,2):
                site=bytearray(rawsite);site[24]=kind;struct.pack_into('<h',site,27,rich)
                ct.memmove(p.state+0x811+31*30,bytes(site),31);d.cpu.mem_write(o.gs+0x811+31*30,bytes(site))
                s.map.ruins[30].kind=kind
                for delta in (0,2,12,24):
                    hero.position.x=at.x+delta;hero.position.y=at.y
                    d.cpu.mem_write(o.tile_ptr+34944+22*81,bytes(hero))
                    for used in (0,64):
                        s.map.tiles[2*cell+1]=(flags&0xbf)|used
                        d.cpu.mem_write(o.tile_ptr+2*cell+1,bytes([s.map.tiles[2*cell+1]]))
                        assert d.run('eligibleSite',30,81)[0]==lib.w2d_isComputerHeroSiteEligible(ct.byref(s),30,81)
    hero.position.x,hero.position.y=old_x,old_y
    d.cpu.mem_write(o.tile_ptr+34944+22*81,bytes(hero))
    ct.memmove(p.state+0x811+31*30,bytes(rawsite),31);d.cpu.mem_write(o.gs+0x811+31*30,bytes(rawsite))
    s.map.ruins[30].kind=rawsite[24]
    s.map.tiles[2*cell+1]=flags;d.cpu.mem_write(o.tile_ptr+2*cell+1,bytes([flags]))

    for distance in (0,1,99):
        for home in (-1,66):
            for n in (1,4,5):
                for candidates in range(16):
                    values=(I16*32)(*([0]*32))
                    values[6]=home
                    for j in range(4):
                        values[24+2*j]=(j+1 if candidates&(1<<j) else -1)
                        values[25+2*j]=distance+j
                    seed=ct.c_uint32(0x10f1adc1+candidates)
                    d.cpu.mem_write(rng,struct.pack('<I',seed.value))
                    d.cpu.mem_write(STACK+0x5500,bytes(values))
                    d.cpu.mem_write(dos_plan+0x182+66,bytes([n]))
                    raw=d.run('chooseObjective',0,0x5500,STACK>>4)[0]&255
                    rebuilt=lib.w2d_chooseComputerHeroObjective(values,0,n,ct.byref(seed))
                    assert raw==rebuilt and d.cpu.mem_read(rng,4)==struct.pack('<I',seed.value)
    for dis in (0,1):
        for fog in (0,1):
            for turn in (1,2,4,5):
                record=bytearray(1068)
                for i in range(s.game.n):
                    record[0x56+i]=(11,13,5)[i%3]
                    record[0x11e+i]=7
                record[0x38]=19
                d.cpu.mem_write(dos_plan,bytes(record));ct.memmove(plan,bytes(record),1068)
                s.turn=turn; gs_word(0x135,turn); gs_word(0x124,fog); gs_word(0x128,dis)
                d.run('postures')
                lib.w2d_updateComputerCityPostures(ct.byref(s),plan)
                assert ct.string_at(plan,1068)==d.cpu.mem_read(dos_plan,1068)
                addr=o.ds+d.word(d.location('postures',0x4a9-0x48f))
                assert d.word(addr+2*side)==p.postures[side]==19
    # Invert which side previously claimed every city, then let the real DOS
    # network sender publish the modified 65-byte record. An unchanged run and
    # disabled-owner runs cover the gate in addition to the natural opening.
    for pattern in (0,1,2):
        for i in range(s.game.n):
            prior=(side,15,i%8)[pattern]
            s.game.cities[i].data[47]=prior
            d.cpu.mem_write(o.gs+0x157d+65*i+47,bytes([prior]))
        d.run('previousRegion')
        lib.w2d_claimUnassignedCityRegion(ct.byref(s),66)
        region_records()
    # Preserve the original unused hero slots. Exercise the upper cap with
    # eight owned heroes, on a city, a ruin and open terrain.
    originals=ct.string_at(s.map.armies,22000)
    hero_template=bytes(s.map.armies[81])
    for count in (0,1,6,8):
        for i in range(8):
            ct.memmove(ct.addressof(s.map.armies[i]),hero_template,22)
            a=s.map.armies[i]
            a.owner=side if i<count else -1
            a.position=Point(*( ((48,121),(47,110),(45,110))[i%3] ))
        s.map.army_count=8;gs_word(0x181,8)
        d.cpu.mem_write(o.tile_ptr+34944,ct.string_at(s.map.armies,22*8))
        buffer=(ct.c_uint8*64)(*([0xa5]*64))
        d.cpu.mem_write(STACK+0x5500,bytes(buffer))
        d.run('heroList',0x5500,STACK>>4)
        lib.w2d_collectComputerHeroes(ct.byref(s),plan,buffer)
        assert bytes(buffer)==d.cpu.mem_read(STACK+0x5500,64)
        assert ct.string_at(plan,1068)==d.cpu.mem_read(dos_plan,1068)
    ct.memmove(s.map.armies,originals,22000);d.cpu.mem_write(o.tile_ptr+34944,originals)
    s.map.army_count=82; gs_word(0x181,82)
    item_base=o.gs+0xce9
    for point in ((48,121),(47,110)):
        for mode in (0,1,2):
            for i in range(22):
                at=0xce9+29*i
                r=bytearray(ct.string_at(p.state+at,29))
                r[22]=1 if i%3 else 2
                struct.pack_into('<3h',r,23,-1,point[0]+i%3,point[1]+(i>>1)%3)
                d.cpu.mem_write(o.gs+at,bytes(r));ct.memmove(p.state+at,bytes(r),29)
            hero=(-1,13,81)[mode]
            ptr_at=o.ds+d.word(d.location('heroItems',0x4aa-0x46c))
            d.cpu.mem_write(ptr_at,struct.pack('<HH',0,0) if hero<0 else struct.pack('<HH',0x8880+22*hero,o.tile_ptr>>4))
            d.run('heroItems',*point)
            lib.w2d_collectDroppedHeroItems(ct.byref(s),hero,Point(*point))
            assert ct.string_at(p.state+0xce9,22*29)==d.cpu.mem_read(item_base,22*29)
