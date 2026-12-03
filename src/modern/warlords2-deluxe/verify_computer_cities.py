"""Compare the post-hero strategic army and city passes with the DOS callers."""
import ctypes as ct
import struct
from unicorn import UC_HOOK_CODE
from verify_originals import END,STACK,I16
from verify_assaults import far
from verify_armies import ArmyMap
from verify_gameplay import Point
from verify_production import SavedSession


def entries(d):
    for name,at in [('fogSearch',0x18c),('explore',0x1d1),('assaultPlan',0x1fa),
                    ('standing',0x223),('rescue',0x24c),('evaluate',0x27f),('cleanCities',0x2a9)]:
        d.entries[name]=far(d,'armyAI',at)
    d.entries['nextStanding']=far(d,'standing',0x2d7)
    d.entries['nearbyNeutrals']=far(d,'evaluate',0x1a4)
    cs,ip=d.entries['evaluate']
    at=d.location('evaluate',7)
    assert d.cpu.mem_read(at,1)==b'\xe8'
    d.entries['flyerCity']=(cs,ip+10+struct.unpack('<h',d.cpu.mem_read(at+1,2))[0])


def trace_cities(o,visited):
    d,s=o.d,o.session
    entries(d)
    def after_standing(*_):
        fn=o.lib.w2d_processStandingArmyOrders
        fn.argtypes=[ct.POINTER(SavedSession)]
        assert fn(ct.byref(s)) and o.player.dialog==10
        o.same()
        addr=o.ds+d.word(d.location('nextStanding',0x66a-0x5e3))
        assert tuple(o.player.cursor)==struct.unpack('<hh',d.cpu.mem_read(addr,4)),(tuple(o.player.cursor),d.cpu.mem_read(addr,4))
        visited.append('standing')
    post=d.location('armyAI',0x258)
    d.cpu.hook_add(UC_HOOK_CODE,after_standing,begin=post,end=post)
    def after_evaluation(*_):
        fn=o.lib.w2d_evaluateComputerCities
        fn.argtypes=[ct.POINTER(SavedSession)]
        assert fn(ct.byref(s)) and o.player.dialog==11
        o.same()
        plan=o.player.plans+1068*s.world.side
        assert struct.unpack('<4h',ct.string_at(plan,8))==(1,1,7,72)
        visited.append('cities')
    end=d.location('armyAI',0x2b5)
    d.cpu.hook_add(UC_HOOK_CODE,after_evaluation,begin=end,end=end)
    from verify_neutral_orders import trace_neutral
    trace_neutral(o,visited)


def direct_city_checks(o):
    d,s,p=o.d,o.session,o.player
    lib=o.lib
    army_fn=lib.w2d_findNextStandingArmy
    army_fn.restype=I16
    army_fn.argtypes=[ct.POINTER(ArmyMap),I16,ct.POINTER(Point)]
    neutral_fn=lib.w2d_findNearbyNeutralCities
    neutral_fn.argtypes=[ct.POINTER(SavedSession),I16,ct.c_void_p,ct.c_void_p]
    flyer_fn=lib.w2d_markFlyerProduction
    flyer_fn.argtypes=[ct.POINTER(SavedSession),ct.c_void_p]
    side=s.world.side
    plan=p.plans+1068*side
    dos_plan=STACK+0xb500+1068*side
    city_plan=ct.string_at(plan,1068)

    # Each optional output pointer is independent. The original leaves holes
    # at rejected route slots. The cutoff applies only after one acceptance.
    def compare_neutrals(origin,mask):
        out=(ct.c_uint8*12)(*([0xa5]*12))
        d.cpu.mem_write(STACK+0x5500,bytes(out))
        ptrs=[]
        for i in range(2):
            ptrs.extend((0x5500+6*i,STACK>>4) if mask&(1<<i) else (0,0))
        expected=d.run('nearbyNeutrals',origin,*ptrs)[0]
        actual=neutral_fn(ct.byref(s),origin,ct.byref(out) if mask&1 else None,
                          ct.byref(out,6) if mask&2 else None)
        assert actual==expected and bytes(out)==d.cpu.mem_read(STACK+0x5500,12)
    for origin in range(s.game.n):
        for mask in range(4): compare_neutrals(origin,mask)
    at=o.ds+d.word(d.location('nearbyNeutrals',0x27e-0x24a))
    off,sg=struct.unpack('<HH',d.cpu.mem_read(at,4))
    routes=16*sg+off
    assert bytes(p.city_routes)==d.cpu.mem_read(routes,1200)
    initial=bytes(p.city_routes)
    neutral=next(i for i in range(s.game.n) if s.game.cities[i].data[21]==15)
    for excluded in (-1,neutral):
        value=struct.pack('<h',excluded)
        ct.memmove(plan+0x46,value,2);d.cpu.mem_write(dos_plan+0x46,value)
        for first in (0,1,2,5):
            for limit in (0,19,20,255):
                p.city_routes[:6]=[255]*first+[neutral]*(6-first)
                p.city_routes[600:606]=[limit]*6
                d.cpu.mem_write(routes,bytes(p.city_routes))
                compare_neutrals(0,3)
    p.city_routes[:]=initial;d.cpu.mem_write(routes,initial)

    # Dirty flags must survive on ruins. In an intact city only CF_FLYER can
    # change, regardless of which production slot contains the flying unit.
    i=66
    city=s.game.cities[i]
    initial_city=bytes(city)
    pos=s.game.movement_cities[i].position
    tile=112*pos.y+pos.x
    original_tile=s.map.tiles[2*tile]
    open_tile=next(j for j in range(17472) if s.map.finder.contents.table.classes[s.map.tiles[2*j]]!=10)
    ground=s.map.tiles[2*open_tile]
    flying=next(j for j in range(29) if p.attributes[j][0])
    for tile_id in (original_tile,ground):
        s.map.tiles[2*tile]=tile_id;d.cpu.mem_write(o.tile_ptr+2*tile,bytes([tile_id]))
        for slot in range(-1,4):
            for dirty in (0,255):
                record=bytearray(city_plan);record[0x11e+i]=dirty
                ct.memmove(plan,bytes(record),1068);d.cpu.mem_write(dos_plan,bytes(record))
                city.data[22:26]=[255]*4
                if slot>=0: city.data[22+slot]=flying
                d.cpu.mem_write(o.gs+0x157d+65*i,bytes(city))
                d.run('flyerCity')
                flyer_fn(ct.byref(s),plan)
                assert ct.string_at(plan,1068)==d.cpu.mem_read(dos_plan,1068)
    ct.memmove(ct.addressof(city),initial_city,65);d.cpu.mem_write(o.gs+0x157d+65*i,initial_city)
    s.map.tiles[2*tile]=original_tile;d.cpu.mem_write(o.tile_ptr+2*tile,bytes([original_tile]))
    ct.memmove(plan,city_plan,1068);d.cpu.mem_write(dos_plan,city_plan)

    # Compare the complete evaluation caller on the real map after changing
    # city ownership, the new/established posture and hidden-city counters.
    # The clean flag makes the following city-cleanup pass an identity.
    home=66
    initial_owner=s.game.cities[home].data[21]
    for owner in (side,15):
        s.game.cities[home].data[21]=owner
        d.cpu.mem_write(o.gs+0x157d+65*home+21,bytes([owner]))
        for posture in (1,5,8):
            for hidden in (0,1):
                for threshold in (4,5):
                    record=bytearray(city_plan)
                    for j in range(s.game.n):
                        record[0x11e+j] |= 4
                        record[0x11e+j]=(record[0x11e+j]&0xfe)|hidden
                    record[0x56+home]=posture
                    record[0xba+home]=255
                    struct.pack_into('<h',record,0x24,threshold)
                    ct.memmove(plan,bytes(record),1068);d.cpu.mem_write(dos_plan,bytes(record))
                    p.dialog=10
                    d.run('evaluate',side);d.run('cleanCities')
                    assert lib.w2d_evaluateComputerCities(ct.byref(s))
                    assert ct.string_at(plan,1068)==d.cpu.mem_read(dos_plan,1068)
    s.game.cities[home].data[21]=initial_owner
    d.cpu.mem_write(o.gs+0x157d+65*home+21,bytes([initial_owner]))
    ct.memmove(plan,city_plan,1068);d.cpu.mem_write(dos_plan,city_plan)

    # Include exact ties, a cursor on an army, dead and foreign units, both
    # selection exclusions, the unusual zero-distance penalty and an empty bank.
    old_count=s.map.army_count
    old_armies=ct.string_at(s.map.armies,8*22)
    cursor_addr=o.ds+d.word(d.location('nextStanding',0x66a-0x5e3))
    old_cursor=bytes(d.cpu.mem_read(cursor_addr,4))
    for count in (0,1,4,8):
        s.map.army_count=count;d.cpu.mem_write(o.gs+0x181,struct.pack('<h',count))
        for blocked in (0,1,0x40,0x200):
            for j in range(8):
                army=s.map.armies[j]
                army.owner=side if j%4!=2 else (side+1)%8
                army.position=Point((-1,15,15,17,16,0,17,14)[j],(16,16,16,16,18,0,16,16)[j])
                army.flags=1 if not j%3 else blocked
            d.cpu.mem_write(o.tile_ptr+34944,ct.string_at(s.map.armies,8*22))
            for xy in ((16,16),(15,16),(17,16),(0,0)):
                cursor=Point(*xy)
                d.cpu.mem_write(cursor_addr,bytes(cursor))
                off,seg=d.run('nextStanding')
                expected=(16*seg+off-o.tile_ptr-34944)//22 if seg else -1
                result=army_fn(ct.byref(s.map),side,ct.byref(cursor))
                assert result==expected,(count,blocked,xy,result,expected,hex(off),hex(seg))
                assert bytes(cursor)==d.cpu.mem_read(cursor_addr,4)
    ct.memmove(s.map.armies,old_armies,8*22);d.cpu.mem_write(o.tile_ptr+34944,old_armies)
    s.map.army_count=old_count;d.cpu.mem_write(o.gs+0x181,struct.pack('<h',old_count))
    d.cpu.mem_write(cursor_addr,old_cursor)
    o.same()
