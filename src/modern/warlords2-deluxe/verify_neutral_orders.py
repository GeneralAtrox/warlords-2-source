"""Follow the original visible-map neutral army dispatch after city evaluation."""
import ctypes as ct
import struct
from unicorn import UC_HOOK_CODE, UC_HOOK_INTR
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_BX, UC_X86_REG_CX, UC_X86_REG_DX, UC_X86_REG_EFLAGS
from verify_originals import END,I16,STACK
from verify_assaults import far
from verify_production import SavedSession


class NeutralOrder(ct.Structure):
    _fields_=[('en_route',ct.c_uint8*100),('origin',I16),('army',I16),('target',I16),
              ('candidates',I16*8),('candidate_count',ct.c_uint8)]


def neutral_entries(d):
    def near(parent,delta):
        seg,ip=d.entries[parent]
        at=d.location(parent,delta)
        assert d.cpu.mem_read(at,1)==b'\xe8'
        return seg,ip+delta+3+struct.unpack('<h',d.cpu.mem_read(at+1,2))[0]
    d.entries['neutralMain']=far(d,'armyAI',0x2d2)
    d.entries['neutralMove']=far(d,'heroOrder',0xe4c-0xa7f)
    d.entries['neutralAttack']=near('neutralMove',0x19c)
    d.entries['neutralDispatch']=near('neutralMain',0xb2)
    d.entries['neutralGarrison']=near('neutralDispatch',0xe7)
    d.entries['neutralCandidates']=near('neutralGarrison',0x347)
    d.entries['nearestArmy']=near('neutralCandidates',0x28a)
    d.entries['unassignedCity']=near('neutralDispatch',0x13a)
    d.entries['cityMission']=far(d,'neutralCandidates',0x1f2)
    d.entries['cityCorner']=near('cityMission',0x29c)
    d.entries['computerBattle']=far(d,'neutralAttack',0x71)
    d.entries['computerProduction']=near('armyAI',0x41a)
    d.entries['underway']=far(d,'computerProduction',0x7a)
    d.entries['afterVectors']=near('armyAI',0x443)


def trace_neutral(o,visited):
    d,s=o.d,o.session
    # The hero dispatcher and the neutral group dispatcher share this move
    # wrapper. Install the comparison only after the earlier phases have run.
    from verify_computer_hero import name_calls
    name_calls(d)
    neutral_entries(d)
    # Some tables hide these calls from the static exports. Check each exact
    # instruction while the original real-time orders and production run.
    traced_sites={'neutralMove':(0x19c,), 'neutralDispatch':(0xe7,0x13a),
                  'neutralGarrison':(0x2c,), 'neutralCandidates':(0x1f2,0x20c,0x28a),
                  'computerProduction':(0x14e,)}
    missing={(label,offset) for label,offsets in traced_sites.items() for offset in offsets}
    for label,offset in tuple(missing):
        site=d.location(label,offset)
        o.watch_computer(site,lambda *_,key=(label,offset):missing.discard(key))
    requested=NeutralOrder()
    o.neutral_order=requested
    clock=[0]
    def clock_ticks(cpu,interrupt,*_):
        service=cpu.reg_read(UC_X86_REG_AX)>>8
        if getattr(o,'battle_prompt',False):
            if interrupt==0x21 and service==0x40 and cpu.reg_read(UC_X86_REG_BX) in (1,2):
                cpu.reg_write(UC_X86_REG_AX,cpu.reg_read(UC_X86_REG_CX))
                cpu.reg_write(UC_X86_REG_EFLAGS,cpu.reg_read(UC_X86_REG_EFLAGS)&~1)
                return
            if interrupt==0x16 and service in (0,1):
                cpu.reg_write(UC_X86_REG_AX,0x1c0d)
                cpu.reg_write(UC_X86_REG_EFLAGS,cpu.reg_read(UC_X86_REG_EFLAGS)&~0x40)
                return
        assert interrupt==0x1a and service==0
        clock[0]+=1
        cpu.reg_write(UC_X86_REG_AX,0);cpu.reg_write(UC_X86_REG_CX,0);cpu.reg_write(UC_X86_REG_DX,clock[0])
    d.cpu.hook_add(UC_HOOK_INTR,clock_ticks)
    def before_battle(*_):
        if 'neutral_order' in visited: return
        fn=o.lib.w2d_beginNeutralCityOrder
        fn.argtypes=[ct.POINTER(SavedSession),ct.POINTER(NeutralOrder)]
        assert fn(ct.byref(s),ct.byref(requested)) and o.player.dialog==12
        city,x,y=struct.unpack('<3h',d.args(6))
        assert requested.army==13 and requested.origin==66 and requested.target==city
        assert s.map.armies[requested.army].order.x==x and s.map.armies[requested.army].order.y==y
        o.same()
        o.start_attack_packets=len(o.local_packets)
        visited.append('neutral_order')
    stop=d.location('neutralAttack')
    o.watch_computer(stop,before_battle)
    after=d.location('neutralMove',0x19f)
    def after_battle(*_):
        if 'neutral_battle' in visited: return
        fn=o.lib.w2d_fightNeutralCity
        fn.argtypes=[ct.POINTER(SavedSession),ct.POINTER(NeutralOrder)]
        won=fn(ct.byref(s),ct.byref(requested))
        assert won>=0,(won,o.clock_seconds,requested.target,ct.string_at(o.player.state+0x159,2))
        assert won==(s.game.cities[requested.target].data[21]==s.world.side)
        o.same()
        packets=o.local_packets[o.start_attack_packets:]
        assert [code for code,_ in packets]==[0x2c,0x2c,0x12,0x24,0x27,0x14,0x55,0x25,0x23,0x2f,0x32]
        assert struct.unpack('<h',packets[2][1])==(15,)
        assert struct.unpack('<2h',packets[4][1])==(requested.target,s.world.side)
        arriving=s.map.armies[requested.army]
        assert struct.unpack('<2h',packets[7][1])==(arriving.position.x,arriving.position.y)
        visited.append('neutral_battle')
    o.watch_computer(after,after_battle)
    final=d.location('armyAI',0x2e7)
    def second_order(*_):
        fn=o.lib.w2d_continueNeutralOrder
        fn.argtypes=[ct.POINTER(SavedSession),ct.POINTER(NeutralOrder)]
        while o.player.dialog==14:
            assert fn(ct.byref(s),ct.byref(requested))
            if o.player.dialog==12:
                assert o.lib.w2d_fightNeutralCity(ct.byref(s),ct.byref(requested))>=0
        finish=o.lib.w2d_finishNeutralCityOrders
        finish.argtypes=fn.argtypes
        assert finish(ct.byref(s),ct.byref(requested)),(o.clock_seconds,o.player.dialog,requested.target)
        o.same()
        assert not s.map.selected
        visited.append('neutral_end')
    o.watch_computer(final,second_order)
    # An exhausted army and two small owned garrisons leave the intervening
    # reserve and assault passes without a state change.
    for offset in (0x310,0x380,0x3a9,0x3d2,0x3fb):
        at=d.location('armyAI',offset)
        o.watch_computer(at,lambda *_:o.same())
    sent=[]
    start=d.location('armyAI',0x3fb)
    o.watch_computer(start,lambda *_:sent.append(len(o.local_packets)))
    def after_production(*_):
        from verify_production import SEND
        reported=[]
        @SEND
        def record(ctx,code,index):
            reported.append((code,index,bytes(s.game.cities[index])))
        s.p.send=record
        fn=o.lib.w2d_processComputerProduction
        fn.argtypes=[ct.POINTER(SavedSession)]
        assert fn(ct.byref(s)) and o.player.dialog==16,(o.clock_seconds,o.player.dialog)
        s.p.send=SEND()
        original=[(code,struct.unpack_from('<h',body)[0],body[2:67])
                  for code,body in o.local_packets[sent[0]:] if code==0x14]
        assert original==reported,(original,reported)
        o.same()
        visited.append('production')
    at=d.location('armyAI',0x424)
    o.watch_computer(at,after_production)
    final=d.location('armyAI',0x44d)
    def after_vectors(*_):
        o.same()
        assert not missing,(o.edition,missing)
        visited.append('vectors')
    o.watch_computer(final,after_vectors)
    d.cpu.mem_write(final,b'\xbc\x04\xfe\xea'+struct.pack('<HH',0,END>>4))

def direct_neutral_checks(o):
    from verify_gameplay import Point
    from verify_assaults import CityRecord
    d,s,p=o.d,o.session,o.player
    near=o.lib.w2d_nearestPlayerArmyDistance
    near.argtypes=[ct.POINTER(SavedSession),Point,I16]
    near.restype=I16
    corner=o.lib.w2d_nearestCityCorner
    corner.argtypes=[Point,Point]
    corner.restype=Point
    find=o.lib.w2d_findUnassignedNeutralCity
    find.argtypes=[ct.POINTER(SavedSession),I16,ct.c_void_p]
    active=o.lib.w2d_cityProductionUnderway
    active.argtypes=[ct.POINTER(CityRecord)]
    # Square corners independently on either side of each axis and at equality.
    for x in (-1,49,50,51,111):
        for y in (-1,79,80,81,155):
            d.cpu.mem_write(STACK+0x5500,struct.pack('<2h',50,80))
            d.run('cityCorner',x,y,0x5500,STACK>>4,0x5502,STACK>>4)
            assert bytes(corner(Point(x,y),Point(50,80)))==d.cpu.mem_read(STACK+0x5500,4)
    for fog in (0,1):
        flag=struct.pack('<h',fog)
        ct.memmove(p.state+0x124,flag,2);d.cpu.mem_write(o.gs+0x124,flag)
        for owner in (-2,-1,0,1,7,15):
            for xy in [(0,0),(48,121),(55,117),(111,155),(0,155),(111,0)]:
                assert near(ct.byref(s),Point(*xy),owner)==I16(d.run('nearestArmy',*xy,owner)[0]).value
    ct.memset(p.state+0x124,0,2);d.cpu.mem_write(o.gs+0x124,bytes(2))
    for maximum in (0,2,3,4,127,128):
        orders=(ct.c_uint8*100)(*((maximum if i%3!=1 else maximum+1) for i in range(100)))
        d.cpu.mem_write(STACK+0x5500,bytes(orders))
        for i in range(s.game.n):
            assert find(ct.byref(s),i,orders)==d.run('unassignedCity',i,0x5500,STACK>>4)[0]
    i=66
    city=s.game.cities[i]
    previous=bytes(city)
    for option in (0,1,2,3,99):
        city.data[44]=city.data[22+option] if option<4 else 99
        for remain in (0,1,2,3,4,255):
            city.data[45]=remain
            d.cpu.mem_write(o.gs+0x157d+65*i,bytes(city))
            assert active(ct.byref(city))==d.run('underway',i)[0]
    ct.memmove(ct.addressof(city),previous,65);d.cpu.mem_write(o.gs+0x157d+65*i,previous)
    o.same()
