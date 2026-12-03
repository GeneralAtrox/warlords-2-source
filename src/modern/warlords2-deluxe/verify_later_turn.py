"""Follow Erythea's second Stone Giants turn from the preceding human and computer orders."""
import ctypes as ct
import os
import struct
from contextlib import ExitStack
from verify_assaults import far
from verify_neutral_orders import NeutralOrder
from verify_production import SavedSession


def later_entries(d):
    def near(parent,offset):
        segment,ip=d.entries[parent]
        at=d.location(parent,offset)
        assert d.cpu.mem_read(at,1)==b'\xe8'
        return segment,ip+offset+3+struct.unpack('<h',d.cpu.mem_read(at+1,2))[0]
    d.entries['heroAtSite']=near('heroAI',0xe9)
    d.entries['visitSite']=far(d,'heroAtSite',0x151)
    d.entries['siteAction']=far(d,'visitSite',0xf0)
    d.entries['siteReward']=near('siteAction',0x1a2)
    d.entries['createAlly']=near('siteReward',0x67f)
    d.entries['recordNews']=far(d,'siteReward',0x6af)
    d.entries['assaultRatings']=far(d,'assaultPlan',0x12)
    d.entries['rateCity']=far(d,'assaultRatings',0xc6)
    d.entries['bestProduction']=near('rateCity',0x13)
    d.entries['standingTarget']=near('standing',0x21f)
    d.entries['rescueArmy']=near('rescue',0xc2f-0x9d4)
    d.entries['rescueCity']=near('rescueArmy',0x1038-0xd7a)
    d.entries['rescueCost']=far(d,'rescueCity',0x112d-0x1085)
    d.entries['rescueOdds']=far(d,'rescueCity',0x117b-0x1085)
    assert far(d,'rescueOdds',0x1865-0x1833)==d.entries['computerBattle']
    assert near('cleanCities',0x42)==d.entries['garrisonAI']


def compare_side_news(o):
    d=o.d
    fn=o.lib.w2d_recordSideNews
    fn.argtypes=[ct.c_void_p,ct.c_int16,ct.c_int8,ct.c_int16,ct.c_int16,ct.c_char_p]
    before=bytes(d.cpu.mem_read(o.gs,12003))
    native=ct.create_string_buffer(before)
    name=b'Grey Knight'
    source=o.gs+0x223
    old_name=bytes(d.cpu.mem_read(source,20))
    d.cpu.mem_write(source,name+b'\0')
    try:
        for side in (0,1,7):
            at=0x13e3+43*side
            for count in (0,1,2):
                for priorities in ((2,7),(7,2),(5,5),(128,127)):
                    for priority in (-1,0,5,9):
                        for text in (None,name):
                            record=bytes((count,*priorities))+bytes([0x45])*40
                            d.cpu.mem_write(o.gs+at,record)
                            ct.memmove(ct.addressof(native)+at,record,43)
                            ptr=(0x223,o.gs>>4) if text else (0,0)
                            d.run('recordNews',side,priority,100,30,*ptr)
                            fn(native,side,priority,100,30,text)
                            assert d.cpu.mem_read(o.gs+at,43)==native.raw[at:at+43]
    finally:
        d.cpu.mem_write(o.gs+0x13e3,before[0x13e3:0x13e3+344])
        d.cpu.mem_write(source,old_name)
    o.same()


def second_erythea_turn(o,cleared):
    d,s=o.d,o.session
    # The round-wrap history writer is external. All scheduling, new-round
    # updates, diplomacy and treasury calls execute on the original game state.
    d.patch_call('sideScheduler',0xa1 if o.edition=='2.2.5-demo' else 0x60,lambda *_:None)
    o.demo_notices=[]
    if o.edition=='2.2.5-demo':
        # The demo's ten-round reminder waits for a SAGE dialog acknowledgement.
        # Record its original caller and acknowledge the UI without replacing scheduling.
        def acknowledge_reminder(*_):
            assert struct.unpack('<6H',d.args(12))==(0x1d7b,o.ds>>4,0x1da9,o.ds>>4,0x1dd8,o.ds>>4)
            o.demo_notices.append(d.word(o.gs+0x135))
        d.patch_call('sideScheduler',0x6c,acknowledge_reminder)
    for side in (3,4,5,6,7,0):
        d.run('endTurn',instruction_limit=35000000)
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))==1
        assert s.world.side==side and s.turn==(1 if side else 2)
        o.same()
        if side:
            o.offer()
            o.answer(False)
            d.run('closePanel')
    assert s.game.gold[0]==256
    o.lib.w2d_beginSavedTurn.argtypes=[ct.POINTER(SavedSession)]
    d.run('dismiss',0,instruction_limit=20000000)
    assert o.lib.w2d_beginSavedTurn(ct.byref(s))==1
    o.same()

    with ExitStack() as o.computer_checks:
        verify_second_strategy(o,cleared)
    if not cleared: return
    d.run('dismiss',0,instruction_limit=20000000)
    assert o.lib.w2d_beginSavedTurn(ct.byref(s))
    assert s.game.gold[2]==200 and s.game.cities[47].data[45]==2
    o.same()
    o.play_order((40,86))
    assert s.map.armies[15].points==18
    compare_side_news(o)
    third_computer_opening(o)


def third_computer_opening(o):
    d,s=o.d,o.session
    for side in (3,4,5,6,7,0):
        d.run('endTurn',instruction_limit=35000000)
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert s.world.side==side and s.turn==(2 if side else 3)
        o.same()
        d.run('dismiss',0,instruction_limit=30000000)
        assert o.lib.w2d_beginSavedTurn(ct.byref(s))
        o.same()
    visited=[]
    def computer(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert s.world.side==1 and s.turn==3 and s.game.gold[1]==147
        o.same()
        visited.append('computer')
    def planner(*_):
        assert o.lib.w2d_beginComputerOpening(ct.byref(s),os.fsencode(o.install))
        assert s.game.gold[1]==222 and [s.game.cities[i].data[45] for i in (58,64,66)]==[1,0,0]
        assert [(s.map.armies[i].owner,s.map.armies[i].kind) for i in (21,84)]==[(1,0),(1,9)]
        o.same()
        visited.append('planner')
    def neutral(*_):
        order=NeutralOrder()
        assert o.lib.w2d_beginNeutralCityOrder(ct.byref(s),ct.byref(order))
        assert (order.army,order.origin,order.target)==(84,66,65)
        battles=[]
        while o.player.dialog==12:
            battles.append(order.target)
            assert o.lib.w2d_fightNeutralCity(ct.byref(s),ct.byref(order))==1
            assert o.lib.w2d_continueNeutralOrder(ct.byref(s),ct.byref(order))
        assert battles==[65,62]
        assert o.lib.w2d_finishNeutralCityOrders(ct.byref(s),ct.byref(order))
        assert [i for i in range(s.game.n) if s.game.cities[i].data[21]==1]==[54,58,62,64,65,66]
        o.same()
        visited.append('neutral')
    def banner(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert s.world.side==2 and s.turn==3 and o.player.dialog==1
        o.same()
        visited.append('banner')
    with ExitStack() as o.computer_checks:
        o.watch_computer(d.location('computerMain'),computer)
        o.watch_computer(d.location('armyAI'),planner)
        def strategy_step(name,expected):
            def compare(*_):
                assert getattr(o.lib,'w2d_'+name)(ct.byref(s))
                assert o.player.dialog==expected
                o.same()
                visited.append(name)
            return compare
        o.watch_computer(d.location('rankSites'),strategy_step('prepareComputerHeroOrder',6))
        o.watch_computer(d.location('armyAI',0x121),strategy_step('orderComputerHeroToSite',7))
        o.watch_computer(d.location('armyAI',0x258),strategy_step('processStandingArmyOrders',10))
        o.watch_computer(d.location('armyAI',0x2b5),strategy_step('evaluateComputerCities',11))
        o.watch_computer(d.location('armyAI',0x2e7),neutral)
        o.watch_computer(d.location('armyAI',0x424),strategy_step('processComputerProduction',16))
        o.watch_computer(d.location('humanStart',0x2d7),banner)
        d.run('endTurn',instruction_limit=65000000)
    assert visited==['computer','planner','prepareComputerHeroOrder','orderComputerHeroToSite',
                     'processStandingArmyOrders','evaluateComputerCities','neutral','processComputerProduction','banner']
    fourth_computer_opening(o)



def advance_quiet_human_round(o, offered_side=None, offer=None):
    d,s=o.d,o.session
    turn=s.turn
    for side in (2,3,4,5,6,7,0):
        if not d.word(o.gs+0x137+2*side): continue
        if side!=2:
            d.run('endTurn',instruction_limit=40000000)
            assert o.lib.w2d_endScenarioTurn(ct.byref(s))
            assert s.world.side==side and s.turn==turn+(side==0)
            o.same()
        d.run('dismiss',0,instruction_limit=40000000)
        if side==offered_side:
            offer(o)
        else:
            assert o.lib.w2d_beginSavedTurn(ct.byref(s))
        o.same()

def fourth_computer_opening(o):
    d,s=o.d,o.session
    advance_quiet_human_round(o)

    visited=[]
    def computer(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert s.world.side==1 and s.turn==4 and s.game.gold[1]==222
        o.same()
        visited.append('computer')

    def planner(*_):
        assert o.lib.w2d_beginComputerOpening(ct.byref(s),os.fsencode(o.install))
        assert s.game.gold[1]==356
        o.same()
        visited.append('planner')

    def treasure(*_):
        assert o.lib.w2d_prepareComputerHeroOrder(ct.byref(s))
        a=s.map.armies[81]
        assert (a.position.x,a.position.y,a.points)==(72,114,6)
        assert s.game.gold[1]==4011
        assert d.cpu.mem_read(o.gs+0x811+31*31+26,1)==b'\0'
        o.same()
        visited.append('treasure')

    def order(*_):
        assert o.lib.w2d_orderComputerHeroToSite(ct.byref(s))
        a=s.map.armies[81]
        assert (a.order.x,a.order.y,a.bytes14[1]>>1)==(68,121,33)
        o.same()
        visited.append('order')

    def standing(*_):
        assert o.lib.w2d_processStandingArmyOrders(ct.byref(s))
        o.same()
        visited.append('standing')

    def cities(*_):
        assert o.lib.w2d_evaluateComputerCities(ct.byref(s))
        o.same()
        visited.append('cities')

    def neutral(*_):
        order=NeutralOrder()
        assert o.lib.w2d_beginNeutralCityOrder(ct.byref(s),ct.byref(order))
        assert (order.army,order.origin,order.target)==(21,67,71) and o.player.dialog==13
        assert o.lib.w2d_finishNeutralCityOrders(ct.byref(s),ct.byref(order))
        assert s.map.armies[14].owner==-1
        o.same()
        visited.append('neutral')

    def production(*_):
        assert o.lib.w2d_processComputerProduction(ct.byref(s)),o.player.dialog
        assert s.game.gold[1]==3411
        assert bytes(s.game.cities[67].data[22:26])==bytes((11,2,4,255))
        o.same()
        visited.append('production')

    def banner(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s)) and s.world.side==2 and s.turn==4
        o.same()
        visited.append('banner')

    with ExitStack() as o.computer_checks:
        for name,offset,callback in (
            ('computerMain',0,computer),('armyAI',0,planner),('rankSites',0,treasure),
            ('armyAI',0x121,order),('armyAI',0x258,standing),('armyAI',0x2b5,cities),
            ('armyAI',0x2e7,neutral),('armyAI',0x424,production),('humanStart',0x2d7,banner),
        ):
            o.watch_computer(d.location(name,offset),callback)
        d.run('endTurn',instruction_limit=65000000)
    assert visited==['computer','planner','treasure','order','standing','cities','neutral','production','banner']
    fifth_computer_opening(o)




def fifth_computer_opening(o):
    d,s=o.d,o.session
    advance_quiet_human_round(o)

    visited=[]
    def computer(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert s.world.side==1 and s.turn==5 and s.game.gold[1]==3411
        o.same()
        visited.append('computer')

    def planner(*_):
        assert o.lib.w2d_beginComputerOpening(ct.byref(s),os.fsencode(o.install))
        assert s.game.gold[1]==3670
        assert [s.map.armies[i].kind for i in (10,12,14,18,19,25,31)]==[13,13,13,7,0,9,9]
        o.same()
        visited.append('planner')

    def continued(*_):
        assert o.lib.w2d_prepareComputerHeroOrder(ct.byref(s))
        a=s.map.armies[81]
        assert (a.position.x,a.position.y,a.points)==(73,120,6)
        o.same()
        visited.append('continued')

    def order(*_):
        assert o.lib.w2d_orderComputerHeroToSite(ct.byref(s))
        a=s.map.armies[81]
        assert (a.order.x,a.order.y,a.bytes14[1]>>1)==(68,121,33)
        o.same()
        visited.append('order')

    def standing(*_):
        assert o.lib.w2d_processStandingArmyOrders(ct.byref(s))
        o.same()
        visited.append('standing')

    def cities(*_):
        assert o.lib.w2d_evaluateComputerCities(ct.byref(s))
        o.same()
        visited.append('cities')

    def neutral(*_):
        order=NeutralOrder()
        assert o.lib.w2d_beginNeutralCityOrder(ct.byref(s),ct.byref(order))
        assert (order.army,order.origin,order.target)==(21,71,76) and o.player.dialog==12
        assert o.lib.w2d_fightNeutralCity(ct.byref(s),ct.byref(order))
        assert o.lib.w2d_continueNeutralOrder(ct.byref(s),ct.byref(order))
        assert o.lib.w2d_finishNeutralCityOrders(ct.byref(s),ct.byref(order))
        o.same()
        visited.append('neutral')

    def production(*_):
        assert o.lib.w2d_processComputerProduction(ct.byref(s)),o.player.dialog
        assert s.game.gold[1]==2870
        assert bytes(s.game.cities[60].data[22:26])==bytes((2,13,17,255))
        o.same()
        visited.append('production')

    def banner(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert s.world.side==2 and s.turn==5 and s.game.gold[2]==262
        o.same()
        visited.append('banner')

    with ExitStack() as o.computer_checks:
        for name,offset,callback in (
            ('computerMain',0,computer),('armyAI',0,planner),('rankSites',0,continued),
            ('armyAI',0x121,order),('armyAI',0x258,standing),('armyAI',0x2b5,cities),
            ('armyAI',0x2e7,neutral),('armyAI',0x424,production),('humanStart',0x2d7,banner),
        ):
            o.watch_computer(d.location(name,offset),callback)
        d.run('endTurn',instruction_limit=80000000)
    assert visited==['computer','planner','continued','order','standing','cities','neutral','production','banner']
    sixth_computer_opening(o)



def sixth_computer_opening(o):
    d,s=o.d,o.session
    advance_quiet_human_round(o)
    cursor=o.ds+d.word(d.location('nextStanding',0x87))

    visited=[]
    def computer(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert s.world.side==1 and s.turn==6 and s.game.gold[1]==2870
        o.same()
        visited.append('computer')

    def planner(*_):
        assert o.lib.w2d_beginComputerOpening(ct.byref(s),os.fsencode(o.install))
        assert s.game.gold[1]==3258
        assert tuple(o.player.cursor)==struct.unpack('<2h',d.cpu.mem_read(cursor,4))==(48,121)
        assert [s.map.armies[i].kind for i in (3,6,8,16,22,26,35,85,86,87,88)]==[13,13,1,13,0,4,4,7,0,2,13]
        o.same()
        visited.append('planner')

    def continued(*_):
        assert o.lib.w2d_prepareComputerHeroOrder(ct.byref(s))
        a=s.map.armies[81]
        assert (a.position.x,a.position.y,a.points)==(69,123,6)
        o.same()
        visited.append('continued')

    def order(*_):
        assert o.lib.w2d_orderComputerHeroToSite(ct.byref(s))
        a=s.map.armies[81]
        assert (a.order.x,a.order.y,a.bytes14[1]>>1)==(68,121,33)
        o.same()
        visited.append('order')

    def standing(*_):
        assert o.lib.w2d_processStandingArmyOrders(ct.byref(s))
        unit=s.map.armies[13]
        assert (unit.position.x,unit.position.y,unit.points,unit.bytes14[1]>>1)==(97,101,0,50)
        o.same()
        visited.append('standing')

    def cities(*_):
        assert o.lib.w2d_evaluateComputerCities(ct.byref(s))
        o.same()
        visited.append('cities')

    def neutral(*_):
        order=NeutralOrder()
        assert o.lib.w2d_beginNeutralCityOrder(ct.byref(s),ct.byref(order))
        assert (order.army,order.origin,order.target)==(88,76,79) and o.player.dialog==13
        assert o.lib.w2d_finishNeutralCityOrders(ct.byref(s),ct.byref(order))
        unit=s.map.armies[86]
        assert s.game.cities[75].data[21]==1
        assert (unit.position.x,unit.position.y,unit.points,unit.order.x,unit.order.y)==(28,137,0,-1,-1)
        o.same()
        visited.append('neutral')

    def production(*_):
        assert o.lib.w2d_processComputerProduction(ct.byref(s)),o.player.dialog
        assert s.game.gold[1]==2458
        assert bytes(s.game.cities[71].data[22:26])==bytes((11,2,0,255))
        o.same()
        visited.append('production')

    def banner(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert s.world.side==2 and s.turn==6 and s.game.gold[2]==278
        o.same()
        visited.append('banner')

    with ExitStack() as o.computer_checks:
        for name,offset,callback in (
            ('computerMain',0,computer),('armyAI',0,planner),('rankSites',0,continued),
            ('armyAI',0x121,order),('armyAI',0x258,standing),('armyAI',0x2b5,cities),
            ('armyAI',0x2e7,neutral),('armyAI',0x424,production),('humanStart',0x2d7,banner),
        ):
            o.watch_computer(d.location(name,offset),callback)
        d.run('endTurn',instruction_limit=80000000)
    assert visited==['computer','planner','continued','order','standing','cities','neutral','production','banner']
    seventh_computer_opening(o)



def compare_recruitment_scratch(o, records):
    from verify_production import Army,SEND
    s=o.session
    # The DOS builder preserves two bit fields from a local uninitialized
    # record. Feed that same per-unit input to the portable builder.
    records=iter(records)
    old_scratch=bytes(s.p.scratch)
    old_send=SEND(ct.cast(s.p.send,ct.c_void_p).value or 0)
    created=[]

    def replay_scratch(context,command,army):
        if old_send:
            old_send(context,command,army)
        if command==0x11:
            created.append(army)
            following=next(records,None)
            if following is not None:
                s.p.scratch=Army.from_buffer_copy(following)

    send=SEND(replay_scratch)
    s.p.scratch=Army.from_buffer_copy(next(records))
    s.p.send=send
    try:
        assert o.lib.w2d_beginComputerOpening(ct.byref(s),os.fsencode(o.install))
    finally:
        s.p.send=old_send
        s.p.scratch=Army.from_buffer_copy(old_scratch)
    return created


def gather_recruitment_scratch(o, records):
    if o.player.dialog==4:
        d=o.d
        off,seg=struct.unpack('<HH',d.args(4))
        records.append(bytes(d.cpu.mem_read(16*seg+off,22)))


def seventh_computer_opening(o):
    d,s=o.d,o.session
    advance_quiet_human_round(o)
    cursor=o.ds+d.word(d.location('nextStanding',0x87))

    visited=[]
    def computer(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert s.world.side==1 and s.turn==7 and s.game.gold[1]==2458
        o.same()
        visited.append('computer')

    scratch=[]
    def planner(*_):
        created=compare_recruitment_scratch(o,scratch)
        assert len(created)==len(scratch) and 90 in created
        assert s.game.gold[1]==2906
        assert tuple(o.player.cursor)==struct.unpack('<2h',d.cpu.mem_read(cursor,4))==(48,121)
        o.same()
        visited.append('planner')

    def treasure(*_):
        assert o.lib.w2d_prepareComputerHeroOrder(ct.byref(s))
        a=s.map.armies[81]
        assert (a.position.x,a.position.y,a.points)==(68,121,14)
        assert s.game.gold[1]==4431
        o.same()
        visited.append('treasure')

    def order(*_):
        assert o.lib.w2d_orderComputerHeroToSite(ct.byref(s))
        a=s.map.armies[81]
        assert (a.position.x,a.position.y,a.points,a.order.x,a.order.y)==(68,125,6,56,140)
        o.same()
        visited.append('order')

    def standing(*_):
        assert o.lib.w2d_processStandingArmyOrders(ct.byref(s))
        assert [s.game.cities[i].data[21] for i in (46,50,59,72)]==[1]*4
        o.same()
        visited.append('standing')

    def cities(*_):
        assert o.lib.w2d_evaluateComputerCities(ct.byref(s))
        plan=ct.string_at(o.player.plans+1068,1068)
        assert [plan[0x182+i] for i in (34,44,65,75)]==[2]*4
        assert [plan[0x56+i] for i in (34,44,65,75)]==[3,3,8,3]
        o.same()
        visited.append('cities')

    def neutral(*_):
        order=NeutralOrder()
        assert o.lib.w2d_beginNeutralCityOrder(ct.byref(s),ct.byref(order))
        assert (order.army,order.origin,order.target)==(96,76,79) and o.player.dialog==13
        assert o.lib.w2d_finishNeutralCityOrders(ct.byref(s),ct.byref(order))
        assert s.game.cities[27].data[21]==1
        assert s.map.armies[14].points==2 and s.map.armies[14].flags&0x200
        o.same()
        visited.append('neutral')

    def production(*_):
        assert o.lib.w2d_processComputerProduction(ct.byref(s)),o.player.dialog
        assert s.game.gold[1]==3831
        assert not s.map.armies[14].flags&0x200
        assert bytes(s.game.cities[53].data[22:26])==bytes((11,2,1,4))
        o.same()
        visited.append('production')

    def banner(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert s.world.side==2 and s.turn==7 and s.game.gold[2]==294
        o.same()
        visited.append('banner')

    with ExitStack() as o.computer_checks:
        for name,offset,callback in (
            ('computerMain',0,computer),('armyAI',0,planner),('rankSites',0,treasure),
            ('prepareNewArmy',0,lambda *_:gather_recruitment_scratch(o,scratch)),
            ('armyAI',0x121,order),('armyAI',0x258,standing),('armyAI',0x2b5,cities),
            ('armyAI',0x2e7,neutral),('armyAI',0x424,production),('humanStart',0x2d7,banner),
        ):
            o.watch_computer(d.location(name,offset),callback)
        d.run('endTurn',instruction_limit=80000000)
    assert visited==['computer','planner','treasure','order','standing','cities','neutral','production','banner']
    eighth_computer_opening(o)


def eighth_computer_opening(o):
    d,s=o.d,o.session
    advance_quiet_human_round(o)
    visited=[]
    scratch=[]

    def computer(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert s.world.side==1 and s.turn==8 and s.game.gold[1]==3831
        o.same()
        visited.append('computer')

    def planner(*_):
        created=compare_recruitment_scratch(o,scratch)
        assert len(created)==len(scratch) and 103 in created
        assert s.game.gold[1]==4315
        o.same()
        visited.append('planner')

    def hero(*_):
        assert o.lib.w2d_prepareComputerHeroOrder(ct.byref(s))
        o.same()
        visited.append('hero')

    def order(*_):
        assert o.lib.w2d_orderComputerHeroToSite(ct.byref(s))
        a=s.map.armies[81]
        assert (a.position.x,a.position.y,a.points,a.order.x,a.order.y)==(66,130,8,56,140)
        o.same()
        visited.append('order')

    def standing(*_):
        assert o.lib.w2d_processStandingArmyOrders(ct.byref(s))
        assert [s.game.cities[i].data[21] for i in (23,51,56,78,79)]==[1]*5
        o.same()
        visited.append('standing')

    def cities(*_):
        assert o.lib.w2d_evaluateComputerCities(ct.byref(s))
        plan=ct.string_at(o.player.plans+1068,1068)
        assert (plan[0x182+75],plan[0x56+75])==(3,3)
        o.same()
        visited.append('cities')

    def neutral(*_):
        pending=NeutralOrder()
        assert o.lib.w2d_beginNeutralCityOrder(ct.byref(s),ct.byref(pending))
        assert (pending.army,pending.origin,pending.target)==(95,75,77)
        assert o.lib.w2d_finishNeutralCityOrders(ct.byref(s),ct.byref(pending))
        assert [s.game.cities[i].data[21] for i in (13,16,19)]==[15,1,1]
        assert s.map.armies[8].owner==-1
        o.same()
        visited.append('neutral')

    def production(*_):
        assert o.lib.w2d_processComputerProduction(ct.byref(s))
        assert s.game.gold[1]==3815
        plan=ct.string_at(o.player.plans+1068,1068)
        assert struct.unpack_from('<8h',plan,0x24c)==(1,6,48,71,58,65,64,41)
        assert struct.unpack_from('<2h',plan,0x2a4)==(8,4)
        assert plan[0x56+48]==5
        o.same()
        visited.append('production')

    def banner(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert s.world.side==2 and s.turn==8 and s.game.gold[2]==303
        assert ct.string_at(o.player.plans+1068,1068)[0x56+48]==7
        o.same()
        visited.append('banner')

    with ExitStack() as o.computer_checks:
        for name,offset,callback in (
            ('computerMain',0,computer),('armyAI',0,planner),('rankSites',0,hero),
            ('prepareNewArmy',0,lambda *_:gather_recruitment_scratch(o,scratch)),
            ('armyAI',0x121,order),('armyAI',0x258,standing),('armyAI',0x2b5,cities),
            ('armyAI',0x2e7,neutral),('armyAI',0x424,production),('humanStart',0x2d7,banner),
        ):
            o.watch_computer(d.location(name,offset),callback)
        d.run('endTurn',instruction_limit=80000000)
    assert visited==['computer','planner','hero','order','standing','cities','neutral','production','banner']
    ninth_computer_opening(o)


def ninth_computer_opening(o):
    d,s=o.d,o.session
    advance_quiet_human_round(o)
    visited=[]
    scratch=[]

    def computer(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert s.world.side==1 and s.turn==9 and s.game.gold[1]==3815
        o.same()
        visited.append('computer')

    def planner(*_):
        created=compare_recruitment_scratch(o,scratch)
        assert len(created)==len(scratch) and 117 in created
        assert s.game.gold[1]==4390
        o.same()
        visited.append('planner')

    def hero(*_):
        assert o.lib.w2d_prepareComputerHeroOrder(ct.byref(s))
        o.same()
        visited.append('hero')

    def order(*_):
        assert o.lib.w2d_orderComputerHeroToSite(ct.byref(s))
        a=s.map.armies[81]
        assert (a.position.x,a.position.y,a.points,a.order.x,a.order.y)==(61,135,4,56,140)
        o.same()
        visited.append('order')

    def standing(*_):
        assert o.lib.w2d_processStandingArmyOrders(ct.byref(s))
        assert [s.game.cities[i].data[21] for i in (13,26,29,38,42,77)]==[1]*6
        army=s.map.armies[30]
        assert (army.position.x,army.position.y,army.order.x,army.order.y)==(41,94,-1,-1)
        assert army.flags&0x40 and army.bytes14[0]&15==1
        plan=ct.string_at(o.player.plans+1068,1068)
        assert struct.unpack_from('<3h',plan,0x24c)==(2,6,48)
        o.same()
        visited.append('standing')

    def cities(*_):
        assert o.lib.w2d_evaluateComputerCities(ct.byref(s))
        plan=ct.string_at(o.player.plans+1068,1068)
        assert (plan[0x182+73],plan[0x11e+73])==(5,0x36)
        assert (s.map.armies[81].position.x,s.map.armies[81].position.y)==(61,135)
        o.same()
        visited.append('cities')

    def neutral(*_):
        pending=NeutralOrder()
        assert o.lib.w2d_beginNeutralCityOrder(ct.byref(s),ct.byref(pending))
        assert (pending.army,pending.origin,pending.target)==(63,51,45)
        assert o.lib.w2d_fightNeutralCity(ct.byref(s),ct.byref(pending))==0
        assert o.lib.w2d_continueNeutralOrder(ct.byref(s),ct.byref(pending))
        assert o.lib.w2d_finishNeutralCityOrders(ct.byref(s),ct.byref(pending))
        assert s.map.armies[63].owner==-1 and s.game.cities[10].data[21]==1
        o.same()
        visited.append('neutral')

    def production(*_):
        assert o.lib.w2d_processComputerProduction(ct.byref(s))
        assert s.game.gold[1]==3790
        plan=ct.string_at(o.player.plans+1068,1068)
        assert struct.unpack_from('<8h',plan,0x24c)==(2,6,48,65,64,55,63,41)
        assert struct.unpack_from('<8h',plan,0x2a8)==(1,7,34,60,58,57,53,9)
        assert struct.unpack_from('<2h',plan,0x2a4)==(12,4)
        assert struct.unpack_from('<2h',plan,0x300)==(12,16)
        assert plan[0x40]==11
        o.same()
        visited.append('production')

    def banner(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert s.world.side==2 and s.turn==9 and s.game.gold[2]==312
        assert struct.unpack_from('<3h',bytes(s.game.cities[58]),49)==(1,83,60)
        assert all(struct.unpack_from('<3h',bytes(s.game.cities[i]),49)==(1,88,86) for i in (64,65))
        o.same()
        visited.append('banner')

    with ExitStack() as o.computer_checks:
        for name,offset,callback in (
            ('computerMain',0,computer),('armyAI',0,planner),('rankSites',0,hero),
            ('prepareNewArmy',0,lambda *_:gather_recruitment_scratch(o,scratch)),
            ('armyAI',0x121,order),('armyAI',0x258,standing),('armyAI',0x2b5,cities),
            ('armyAI',0x2e7,neutral),('armyAI',0x424,production),('humanStart',0x2d7,banner),
        ):
            o.watch_computer(d.location(name,offset),callback)
        d.run('endTurn',instruction_limit=80000000)
    assert visited==['computer','planner','hero','order','standing','cities','neutral','production','banner']

    tenth_computer_opening(o)


def tenth_computer_opening(o):
    d,s=o.d,o.session
    advance_quiet_human_round(o)
    assert o.demo_notices==([10] if o.edition=='2.2.5-demo' else [])
    visited=[]
    scratch=[]

    def computer(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert s.world.side==1 and s.turn==10 and s.game.gold[1]==3790
        o.same()
        visited.append('computer')

    def planner(*_):
        created=compare_recruitment_scratch(o,scratch)
        assert len(created)==len(scratch) and {130,132}<=set(created)
        assert s.game.gold[1]==3412
        hero=s.map.armies[2]
        assert (hero.kind,hero.position.x,hero.position.y)==(28,83,60)
        assert s.map.armies[37].kind==25
        assert ct.string_at(o.player.state+0x223+20*3,20).split(b'\0')[0]==b'Yellow-nose'
        for army,city in ((130,34),(132,48)):
            moving=s.map.armies[army]
            assert (moving.position.x,moving.position.y,moving.bytes14[1]>>1,moving.bytes14[2])==(-1,-1,city,101)
        o.same()
        visited.append('planner')

    def hero(*_):
        assert o.lib.w2d_prepareComputerHeroOrder(ct.byref(s))
        visited.append('hero')

    def order(*_):
        assert o.lib.w2d_orderComputerHeroToSite(ct.byref(s))
        newest=s.map.armies[2]
        assert (newest.position.x,newest.position.y,newest.points,newest.order.x,newest.order.y)==(91,54,0,92,53)
        veteran=s.map.armies[81]
        assert (veteran.position.x,veteran.position.y,veteran.points)==(56,140,0)
        o.same()
        visited.append('order')

    def standing(*_):
        assert o.lib.w2d_processStandingArmyOrders(ct.byref(s))
        for army in (82,83):
            escort=s.map.armies[army]
            assert (escort.position.x,escort.position.y,escort.points)==(58,138,0)
        plan=ct.string_at(o.player.plans+1068,1068)
        assert (plan[0x24c],plan[0x2a8])==(3,2)
        o.same()
        visited.append('standing')

    def cities(*_):
        assert o.lib.w2d_evaluateComputerCities(ct.byref(s))
        o.same()
        visited.append('cities')

    def neutral(*_):
        pending=NeutralOrder()
        assert o.lib.w2d_beginNeutralCityOrder(ct.byref(s),ct.byref(pending))
        assert (pending.army,pending.origin,pending.target)==(91,51,45)
        while o.player.dialog==12:
            assert o.lib.w2d_fightNeutralCity(ct.byref(s),ct.byref(pending))>=0
            assert o.lib.w2d_continueNeutralOrder(ct.byref(s),ct.byref(pending))
        assert o.lib.w2d_finishNeutralCityOrders(ct.byref(s),ct.byref(pending))
        assert s.game.cities[45].data[21]==1
        o.same()
        visited.append('neutral')

    def production(*_):
        assert o.lib.w2d_processComputerProduction(ct.byref(s))
        assert s.game.gold[1]==2612
        plan=ct.string_at(o.player.plans+1068,1068)
        assert struct.unpack_from('<8h',plan,0x24c)==(3,6,48,60,70,75,67,41)
        assert struct.unpack_from('<8h',plan,0x2a8)==(2,7,34,65,64,63,61,9)
        assert struct.unpack_from('<8h',plan,0x304)==(1,5,26,58,57,55,53,22)
        o.same()
        visited.append('production')

    def banner(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert s.world.side==2 and s.turn==10 and s.game.gold[2]==321
        o.same()
        visited.append('banner')

    with ExitStack() as o.computer_checks:
        for name,offset,callback in (
            ('computerMain',0,computer),('armyAI',0,planner),('heroAI',0,hero),
            ('prepareNewArmy',0,lambda *_:gather_recruitment_scratch(o,scratch)),
            ('armyAI',0x121,order),('armyAI',0x258,standing),('armyAI',0x2b5,cities),
            ('armyAI',0x2e7,neutral),('armyAI',0x424,production),('humanStart',0x2d7,banner),
        ):
            o.watch_computer(d.location(name,offset),callback)
        d.run('endTurn',instruction_limit=100000000)
    assert visited==['computer','planner','hero','order','standing','cities','neutral','production','banner']

    eleventh_computer_opening(o)


def eleventh_computer_opening(o):
    d,s=o.d,o.session
    advance_quiet_human_round(o)
    visited=[]
    scratch=[]
    group_scratch=[]
    d.entries['assignMission']=far(d,'heroOrder',0x0dac-0x0a7f)
    d.entries['allocateMission']=far(d,'assignMission',0x0c9c-0x0c3b)
    from unicorn.x86_const import UC_X86_REG_BP,UC_X86_REG_SS

    def remember_group_scratch(cpu,*_):
        at=16*cpu.reg_read(UC_X86_REG_SS)+((cpu.reg_read(UC_X86_REG_BP)-0xff)&0xffff)
        group_scratch.append(bytes(cpu.mem_read(at,1))[0])

    def computer(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert s.world.side==1 and s.turn==11 and s.game.gold[1]==2612
        o.same()
        visited.append('computer')

    def planner(*_):
        created=compare_recruitment_scratch(o,scratch)
        assert len(created)==len(scratch) and 162 in created
        assert s.game.gold[1]==3325
        for army,city in ((130,34),(132,48)):
            moving=s.map.armies[army]
            assert (moving.position.x,moving.position.y,moving.bytes14[1]>>1,moving.bytes14[2])==(-1,-1,city,102)
        o.same()
        visited.append('planner')

    def order(*_):
        assert o.lib.w2d_prepareComputerHeroOrder(ct.byref(s))
        if o.edition=='2.2.5-demo':
            callback=ct.CFUNCTYPE(ct.c_int,ct.c_void_p)
            bind=o.lib.w2d_bindArmyMissionScratch
            bind.argtypes=[ct.POINTER(SavedSession),callback,ct.c_void_p]
            bind.restype=None
            seeds=iter(group_scratch)
            consumed=[]
            def choose_slot(_):
                value=next(seeds,-1)
                consumed.append(value)
                return value
            read_slot=callback(choose_slot)
            bind(ct.byref(s),read_slot,None)
            try:
                assert o.lib.w2d_orderComputerHeroToSite(ct.byref(s))
            finally:
                bind(ct.byref(s),callback(),None)
            assert consumed==group_scratch
        else:
            assert o.lib.w2d_orderComputerHeroToSite(ct.byref(s))
        assert [s.map.armies[i].kind for i in range(163,169)]==[24,24,25,25,25,25]
        for army,x,y in ((2,85,46),(81,64,144)):
            hero=s.map.armies[army]
            assert (hero.position.x,hero.position.y,hero.points)==(x,y,0)
        o.same()
        visited.append('order')

    def standing(*_):
        assert o.lib.w2d_processStandingArmyOrders(ct.byref(s))
        plan=ct.string_at(o.player.plans+1068,1068)
        assert struct.unpack_from('<3h',plan,0x304)==(2,5,33)
        for army in (82,83):
            escort=s.map.armies[army]
            assert (escort.position.x,escort.position.y,escort.points)==(56,140,6)
        o.same()
        visited.append('standing')

    def cities(*_):
        assert o.lib.w2d_evaluateComputerCities(ct.byref(s))
        assert s.map.armies[153].owner==-1 and s.map.armies[114].owner==1
        o.same()
        visited.append('cities')

    def neutral(*_):
        pending=NeutralOrder()
        assert o.lib.w2d_beginNeutralCityOrder(ct.byref(s),ct.byref(pending))
        assert (pending.army,pending.origin,pending.target)==(91,43,39)
        assert o.lib.w2d_finishNeutralCityOrders(ct.byref(s),ct.byref(pending))
        o.same()
        visited.append('neutral')

    def production(*_):
        assert o.lib.w2d_processComputerProduction(ct.byref(s))
        assert s.game.gold[1]==2725
        plan=ct.string_at(o.player.plans+1068,1068)
        assert struct.unpack_from('<8h',plan,0x360)==(1,0,4,73,66,65,64,1)
        assert struct.unpack_from('<2h',plan,0x3b8)==(12,34)
        for army in (13,60,98):
            a=s.map.armies[army]
            assert (a.position.x,a.position.y,a.order.x,a.order.y)==(103,81,103,65)
            assert a.bytes14[3]==s.map.armies[13].bytes14[3]!=0
        o.same()
        visited.append('production')

    def banner(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert s.world.side==2 and s.turn==11 and s.game.gold[2]==323
        o.same()
        visited.append('banner')

    with ExitStack() as o.computer_checks:
        if o.edition=='2.2.5-demo':
            o.watch_computer(d.location('allocateMission',7),remember_group_scratch)
        for name,offset,callback in (
            ('computerMain',0,computer),('armyAI',0,planner),
            ('prepareNewArmy',0,lambda *_:gather_recruitment_scratch(o,scratch)),
            ('armyAI',0x121,order),('armyAI',0x258,standing),('armyAI',0x2b5,cities),
            ('armyAI',0x2e7,neutral),('armyAI',0x424,production),('humanStart',0x2d7,banner),
        ):
            o.watch_computer(d.location(name,offset),callback)
        d.run('endTurn',instruction_limit=120000000)
    assert visited==['computer','planner','order','standing','cities','neutral','production','banner']

    twelfth_computer_opening(o)


def watch_local_defeat(o,defeats):
    d=o.d
    # A local elimination notification waits for a human acknowledgement.
    # Observe the real packet receiver and leave its state changes running.
    net,switch=d.entries['commandSwitch']
    header=bytes(d.cpu.mem_read(net*16+switch,96))
    table=struct.unpack_from('<H',header,header.index(b'\x2e\xff\xa7')+3)[0]
    d.entries['defeatPacket']=net,d.word(net*16+table+2*(0x54-4))
    d.entries['retireSide']=far(d,'defeatPacket',0x15)

    def notify_defeat(*_):
        body=next(body for code,body in reversed(o.local_packets) if code==0x54)
        defeats.append(struct.unpack('<h',body)[0])

    _,_,hook=d.patch_call('retireSide',0x1e3,notify_defeat)
    formatter=d.location('retireSide',0x1b8)
    if d.cpu.mem_read(formatter,1)==b'\x9a' and far(d,'retireSide',0x1b8)==(0,0x5506):
        # The original formats the modal text from a SAGE string handle. The
        # headless fixture has no handle for that resource, so omit this one
        # formatting call along with the prompt that displays its buffer.
        original=bytes(d.cpu.mem_read(formatter,5))
        d.cpu.mem_write(formatter,b'\x90'*5)
        o.computer_checks.callback(d.cpu.mem_write,formatter,original)
    d.cpu.ctl_flush_tb()
    o.computer_checks.callback(d.cpu.hook_del,hook)


def twelfth_computer_opening(o):
    d,s=o.d,o.session
    advance_quiet_human_round(o)
    visited=[]
    scratch=[]
    attacks=[]
    defeats=[]
    mission_scratch=[]
    from unicorn.x86_const import UC_X86_REG_BP,UC_X86_REG_SS

    def remember_mission(cpu,*_):
        at=16*cpu.reg_read(UC_X86_REG_SS)+((cpu.reg_read(UC_X86_REG_BP)-0xff)&0xffff)
        mission_scratch.append(bytes(cpu.mem_read(at,1))[0])

    def replay_missions(*calls):
        if o.edition!='2.2.5-demo':
            return all(fn(ct.byref(s)) for fn in calls)
        callback=ct.CFUNCTYPE(ct.c_int,ct.c_void_p)
        bind=o.lib.w2d_bindArmyMissionScratch
        bind.argtypes=[ct.POINTER(SavedSession),callback,ct.c_void_p]
        bind.restype=None
        seeds=iter(mission_scratch)
        read_slot=callback(lambda _: next(seeds,-1))
        bind(ct.byref(s),read_slot,None)
        try:
            return all(fn(ct.byref(s)) for fn in calls)
        finally:
            bind(ct.byref(s),callback(),None)
            mission_scratch.clear()

    def same(phase):
        o.same()
        visited.append(phase)

    def computer(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert s.world.side==1 and s.turn==12 and s.game.gold[1]==2725
        same('computer')

    def planner(*_):
        assert compare_recruitment_scratch(o,scratch)
        assert s.game.gold[1]==3479
        for army,x,y in ((130,83,60),(132,88,86)):
            a=s.map.armies[army]
            assert (a.position.x,a.position.y)==(x,y)
        same('planner')

    def order(*_):
        assert replay_missions(o.lib.w2d_prepareComputerHeroOrder,o.lib.w2d_orderComputerHeroToSite)
        assert s.game.gold[1]==5044
        a=s.map.armies[81]
        assert (a.position.x,a.position.y,a.points)==(72,150,2)
        same('order')

    def standing(*_):
        assert replay_missions(o.lib.w2d_processStandingArmyOrders)
        for i in (125,132,179):
            a=s.map.armies[i]
            assert (a.position.x,a.position.y,a.order.x,a.order.y)==(86,72,86,71)
        same('standing')

    def cities(*_):
        assert o.lib.w2d_evaluateComputerCities(ct.byref(s))
        same('cities')

    def neutral(*_):
        pending=NeutralOrder()
        assert o.lib.w2d_beginNeutralCityOrder(ct.byref(s),ct.byref(pending))
        assert o.lib.w2d_finishNeutralCityOrders(ct.byref(s),ct.byref(pending))
        same('neutral')

    def attack(*_):
        args=struct.unpack('<3h',d.args(6))
        if args[0]==74:
            attacks.append(args)
            assert d.word(o.gs+0x199)==5044

    def production(*_):
        assert replay_missions(o.lib.w2d_processComputerProduction)
        assert attacks==[(74,14,137)]
        assert s.game.cities[74].data[21]==1 and s.map.armies[5].owner==-1
        assert s.game.gold[1]==4687 and s.game.gold[3]==1
        for i in (82,83):
            a=s.map.armies[i]
            assert (a.position.x,a.position.y,a.points)==(59,137,2)
        same('production')

    def banner(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert s.world.side==2 and s.turn==12 and s.game.gold[2]==325
        assert defeats==[3] and s.game.gold[3]==0
        same('banner')

    o.battle_prompt=True
    with ExitStack() as o.computer_checks:
        watch_local_defeat(o,defeats)
        if o.edition=='2.2.5-demo':
            o.watch_computer(d.location('allocateMission',7),remember_mission)
        for name,offset,callback in (
            ('computerMain',0,computer),('armyAI',0,planner),
            ('prepareNewArmy',0,lambda *_:gather_recruitment_scratch(o,scratch)),
            ('armyAI',0x121,order),('armyAI',0x258,standing),('armyAI',0x2b5,cities),
            ('armyAI',0x2e7,neutral),('neutralAttack',0,attack),
            ('armyAI',0x424,production),('humanStart',0x2d7,banner),
        ):
            o.watch_computer(d.location(name,offset),callback)
        d.run('endTurn',instruction_limit=120000000)
    o.battle_prompt=False
    assert visited==['computer','planner','order','standing','cities','neutral','production','banner']

    thirteenth_computer_opening(o)


def replay_late_orders(o,slots,*calls):
    s=o.session
    if o.edition!='2.2.5-demo':
        return all(fn(ct.byref(s)) for fn in calls)
    callback=ct.CFUNCTYPE(ct.c_int,ct.c_void_p)
    bind=o.lib.w2d_bindArmyMissionScratch
    bind.argtypes=[ct.POINTER(SavedSession),callback,ct.c_void_p]
    bind.restype=None
    seeds=iter(slots)
    read_slot=callback(lambda _: next(seeds,-1))
    bind(ct.byref(s),read_slot,None)
    try:
        return all(fn(ct.byref(s)) for fn in calls)
    finally:
        bind(ct.byref(s),callback(),None)
        slots.clear()



def thirteenth_computer_opening(o):
    d,s=o.d,o.session
    advance_quiet_human_round(o)
    visited=[]
    scratch=[]
    attacks=[]
    defeats=[]
    slots=[]
    from unicorn.x86_const import UC_X86_REG_BP,UC_X86_REG_SS

    def remember_group(cpu,*_):
        at=16*cpu.reg_read(UC_X86_REG_SS)+((cpu.reg_read(UC_X86_REG_BP)-0xff)&0xffff)
        slots.append(bytes(cpu.mem_read(at,1))[0])

    def same(phase):
        o.same()
        visited.append(phase)

    def computer(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert s.world.side==1 and s.turn==13 and s.game.gold[1]==4687
        same('computer')

    def planner(*_):
        assert compare_recruitment_scratch(o,scratch)
        assert s.game.gold[1]==5511
        hero=s.map.armies[81]
        assert (hero.bytes8[0],hero.byte6,hero.points)==(6,18,20)
        assert ct.string_at(o.player.state+0x5e3+hero.bytes8[2],1)==b'='
        same('planner')

    def order(*_):
        assert replay_late_orders(o,slots,o.lib.w2d_prepareComputerHeroOrder,o.lib.w2d_orderComputerHeroToSite)
        hero=s.map.armies[2]
        assert (hero.position.x,hero.position.y,hero.points)==(80,31,1)
        same('order')

    def attack(*_):
        attacks.append(struct.unpack('<3h',d.args(6)))

    def standing(*_):
        assert replay_late_orders(o,slots,o.lib.w2d_processStandingArmyOrders)
        assert attacks[:2]==[(41,86,71),(36,103,65)]
        assert all(s.map.armies[i].owner==-1 for i in (125,132,179,60,98))
        assert s.game.cities[41].data[21]==6 and s.game.cities[36].data[21]==1
        assert s.game.gold[1]==5735 and s.game.gold[4]==1
        same('standing')

    def cities(*_):
        assert o.lib.w2d_evaluateComputerCities(ct.byref(s))
        same('cities')

    def neutral(*_):
        pending=NeutralOrder()
        assert o.lib.w2d_beginNeutralCityOrder(ct.byref(s),ct.byref(pending))
        assert o.lib.w2d_finishNeutralCityOrders(ct.byref(s),ct.byref(pending))
        same('neutral')

    def production(*_):
        assert replay_late_orders(o,slots,o.lib.w2d_processComputerProduction)
        assert s.game.gold[1]==5335 and s.game.cities[36].data[44]==26
        hero=s.map.armies[81]
        for i in (81,167):
            a=s.map.armies[i]
            assert (a.position.x,a.position.y,a.order.x,a.order.y)==(76,141,89,87)
            assert a.bytes14[3]==hero.bytes14[3]!=0
        same('production')

    def banner(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert defeats==[4] and s.game.gold[4]==0
        assert (s.world.side,s.turn,s.game.gold[2])==(2,13,327)
        same('banner')

    o.battle_prompt=True
    with ExitStack() as o.computer_checks:
        watch_local_defeat(o,defeats)
        if o.edition=='2.2.5-demo':
            o.watch_computer(d.location('allocateMission',7),remember_group)
        for name,offset,callback in (
            ('computerMain',0,computer),('armyAI',0,planner),
            ('prepareNewArmy',0,lambda *_:gather_recruitment_scratch(o,scratch)),
            ('armyAI',0x121,order),('armyAI',0x258,standing),('armyAI',0x2b5,cities),
            ('armyAI',0x2e7,neutral),('neutralAttack',0,attack),('armyAI',0x424,production),
            ('humanStart',0x2d7,banner),
        ):
            o.watch_computer(d.location(name,offset),callback)
        d.run('endTurn',instruction_limit=120000000)
    o.battle_prompt=False
    assert visited==['computer','planner','order','standing','cities','neutral','production','banner']

    fourteenth_computer_opening(o)


def compare_paid_hero_acceptance(o):
    d,s,p=o.d,o.session,o.player
    banks=((ct.addressof(s),ct.sizeof(s)),(ct.addressof(p),ct.sizeof(p)),
           (p.state,12003),(p.roads,17472),(p.visibility,17472),(p.plans,8*1068),
           (ct.addressof(s.map.tiles.contents),34944),(ct.addressof(s.map.armies.contents),22000))
    native=[(address,ct.string_at(address,size)) for address,size in banks]
    original=bytes(d.cpu.mem_read(0,1<<20))
    registers=d.cpu.context_save()
    packets=len(o.local_packets)
    d.entries['paidHeroAllies']=(d.entries['recruitHero'][0],0x227)
    # The ally-count message is painted with a SAGE string table. Skip its
    # renderer and leave the fee, dice and placement loop running.
    draw=d.location('paidHeroAllies',0x2af-0x227)
    assert d.cpu.mem_read(draw,1)==b'\x9a'
    d.cpu.mem_write(draw,b'\xe9'+struct.pack('<h',0x30f-0x2b2))
    _,_,hook=d.patch_call('paidHeroAllies',0x23c-0x227,lambda *_:None)
    d.cpu.ctl_flush_tb()
    try:
        d.run('acceptHero',instruction_limit=40000000)
        assert o.lib.w2d_answerLaterHero(ct.byref(s),1)
        assert not p.hero_offer_price and s.game.gold[7]==116
        assert [(s.map.armies[i].owner,s.map.armies[i].kind) for i in (43,60)]==[(7,28),(7,25)]
        o.same()
    finally:
        for address,data in native:
            ct.memmove(address,data,len(data))
        d.cpu.hook_del(hook)
        d.cpu.mem_write(0,original)
        d.cpu.context_restore(registers)
        d.cpu.ctl_flush_tb()
        del o.local_packets[packets:]


def compare_paid_hero_offer(o, expected):
    d,s,p=o.d,o.session,o.player
    o.lib.w2d_beginInstalledSavedTurn.argtypes=[ct.POINTER(SavedSession),ct.c_char_p]
    o.lib.w2d_answerLaterHero.argtypes=[ct.POINTER(SavedSession),ct.c_int]
    assert o.lib.w2d_beginInstalledSavedTurn(ct.byref(s),os.fsencode(o.install))==2
    assert d.cpu.mem_read(d.location('recruitHero',7),1)==b'\xa1'
    city=d.word(o.ds+d.word(d.location('recruitHero',8)))
    gate=16*d.entries['recruitHero'][0]
    assert d.cpu.mem_read(gate+0x12,2)==b'\xc7\x06'
    price=d.word(o.ds+d.word(gate+0x14))
    name=bytes(d.cpu.mem_read(o.name_addr,20)).split(b'\0')[0]
    assert (city,price,name)==(p.city,p.hero_offer_price,p.name)==expected
    assert d.cpu.mem_read(o.sex_addr,1)[0]==p.female
    o.same()


def decline_paid_hero(o):
    o.d.run('declineHero',instruction_limit=40000000)
    assert o.lib.w2d_answerLaterHero(ct.byref(o.session),0)
    assert not o.player.hero_offer_price


def fourteenth_computer_opening(o):
    d,s=o.d,o.session

    def offer(o):
        compare_paid_hero_offer(o,(9,341,b'Janus Ebon'))
        compare_paid_hero_acceptance(o)
        decline_paid_hero(o)
        assert s.game.gold[7]==457

    advance_quiet_human_round(o,7,offer)
    visited=[]
    scratch=[]
    defeats=[]
    slots=[]
    from unicorn.x86_const import UC_X86_REG_BP,UC_X86_REG_SS

    def remember_group(cpu,*_):
        at=16*cpu.reg_read(UC_X86_REG_SS)+((cpu.reg_read(UC_X86_REG_BP)-0xff)&0xffff)
        slots.append(bytes(cpu.mem_read(at,1))[0])

    def same(phase):
        o.same()
        visited.append(phase)

    def computer(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert (s.world.side,s.turn,s.game.gold[1])==(1,14,5335)
        same('computer')

    def planner(*_):
        assert compare_recruitment_scratch(o,scratch)
        assert s.game.gold[1]==6129
        same('planner')

    def order(*_):
        assert replay_late_orders(o,slots,o.lib.w2d_prepareComputerHeroOrder,o.lib.w2d_orderComputerHeroToSite)
        same('order')

    def standing(*_):
        assert replay_late_orders(o,slots,o.lib.w2d_processStandingArmyOrders)
        same('standing')

    def cities(*_):
        assert o.lib.w2d_evaluateComputerCities(ct.byref(s))
        assert s.map.armies[27].owner==-1
        assert all(s.map.armies[i].position.x==84 for i in (130,145,159,160,184,185))
        same('cities')

    def neutral(*_):
        pending=NeutralOrder()
        assert o.lib.w2d_beginNeutralCityOrder(ct.byref(s),ct.byref(pending))
        assert (pending.army,pending.origin,pending.target)==(217,39,28)
        assert o.lib.w2d_finishNeutralCityOrders(ct.byref(s),ct.byref(pending))
        assert all(s.game.cities[i].data[21]==1 for i in (14,25,28))
        same('neutral')

    def production(*_):
        assert replay_late_orders(o,slots,o.lib.w2d_processComputerProduction)
        assert s.game.gold[1]==5709
        same('production')

    def banner(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert defeats==[6] and s.game.gold[6]==0
        assert (s.world.side,s.turn,s.game.gold[2])==(2,14,322)
        same('banner')

    o.battle_prompt=True
    with ExitStack() as o.computer_checks:
        watch_local_defeat(o,defeats)
        if o.edition=='2.2.5-demo':
            o.watch_computer(d.location('allocateMission',7),remember_group)
        for name,offset,callback in (
            ('computerMain',0,computer),('armyAI',0,planner),
            ('prepareNewArmy',0,lambda *_:gather_recruitment_scratch(o,scratch)),
            ('armyAI',0x121,order),('armyAI',0x258,standing),('armyAI',0x2b5,cities),
            ('armyAI',0x2e7,neutral),('armyAI',0x424,production),('humanStart',0x2d7,banner),
        ):
            o.watch_computer(d.location(name,offset),callback)
        d.run('endTurn',instruction_limit=120000000)
    o.battle_prompt=False
    assert visited==['computer','planner','order','standing','cities','neutral','production','banner']


    fifteenth_computer_opening(o)


def fifteenth_computer_opening(o):
    d,s=o.d,o.session

    def offer(o):
        compare_paid_hero_offer(o,(22,338,b'Brandegoris'))
        decline_paid_hero(o)
        assert s.game.gold[5]==459

    advance_quiet_human_round(o,5,offer)
    visited=[]
    scratch=[]
    defeats=[]
    slots=[]
    from unicorn.x86_const import UC_X86_REG_BP,UC_X86_REG_SS

    def remember_group(cpu,*_):
        at=16*cpu.reg_read(UC_X86_REG_SS)+((cpu.reg_read(UC_X86_REG_BP)-0xff)&0xffff)
        slots.append(bytes(cpu.mem_read(at,1))[0])

    def same(phase):
        o.same()
        visited.append(phase)

    def computer(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert (s.world.side,s.turn,s.game.gold[1])==(1,15,5709)
        same('computer')

    def planner(*_):
        assert compare_recruitment_scratch(o,scratch)
        assert s.game.gold[1]==5525
        same('planner')

    def order(*_):
        assert replay_late_orders(o,slots,o.lib.w2d_prepareComputerHeroOrder,o.lib.w2d_orderComputerHeroToSite)
        assert s.game.gold[1]==6821
        a=s.map.armies[213]
        assert (a.position.x,a.position.y)==(89,27)
        same('order')

    def standing(*_):
        assert replay_late_orders(o,slots,o.lib.w2d_processStandingArmyOrders)
        plan=o.player.plans+1068
        assert struct.unpack('<3h',ct.string_at(plan+0x24c,6))==(0,-1,-1)
        assert struct.unpack('<h',ct.string_at(plan+0x3a4,2))==(-1,)
        assert s.map.armies[186].owner==-1
        same('standing')

    def cities(*_):
        assert o.lib.w2d_evaluateComputerCities(ct.byref(s))
        assert s.map.armies[197].owner==-1 and s.map.armies[238].owner==1
        same('cities')

    def neutral(*_):
        pending=NeutralOrder()
        assert o.lib.w2d_beginNeutralCityOrder(ct.byref(s),ct.byref(pending))
        assert (pending.army,pending.target)==(0,7)
        assert o.lib.w2d_finishNeutralCityOrders(ct.byref(s),ct.byref(pending))
        same('neutral')

    def production(*_):
        assert replay_late_orders(o,slots,o.lib.w2d_processComputerProduction)
        assert s.game.gold[1]==5918 and s.game.cities[1].data[21]==1
        same('production')

    def banner(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert defeats==[0] and s.game.gold[0]==0 and s.map.armies[80].owner==-1
        assert struct.unpack('<B3h',ct.string_at(o.player.state+0xce9+22,7))==(1,0,85,8)
        assert (s.world.side,s.turn,s.game.gold[2])==(2,15,317)
        same('banner')

    o.battle_prompt=True
    with ExitStack() as o.computer_checks:
        watch_local_defeat(o,defeats)
        if o.edition=='2.2.5-demo':
            o.watch_computer(d.location('allocateMission',7),remember_group)
        for name,offset,callback in (
            ('computerMain',0,computer),('armyAI',0,planner),
            ('prepareNewArmy',0,lambda *_:gather_recruitment_scratch(o,scratch)),
            ('armyAI',0x121,order),('armyAI',0x258,standing),('armyAI',0x2b5,cities),
            ('armyAI',0x2e7,neutral),('armyAI',0x424,production),('humanStart',0x2d7,banner),
        ):
            o.watch_computer(d.location(name,offset),callback)
        d.run('endTurn',instruction_limit=120000000)
    o.battle_prompt=False
    assert visited==['computer','planner','order','standing','cities','neutral','production','banner']


    sixteenth_computer_opening(o)


def sixteenth_computer_opening(o):
    d,s=o.d,o.session
    advance_quiet_human_round(o)
    visited=[]
    scratch=[]
    defeats=[]
    slots=[]
    from unicorn.x86_const import UC_X86_REG_BP,UC_X86_REG_SS

    def remember_group(cpu,*_):
        at=16*cpu.reg_read(UC_X86_REG_SS)+((cpu.reg_read(UC_X86_REG_BP)-0xff)&0xffff)
        slots.append(bytes(cpu.mem_read(at,1))[0])

    def same(phase):
        o.same()
        visited.append(phase)

    def computer(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert (s.world.side,s.turn,s.game.gold[1])==(1,16,5918)
        same('computer')

    def planner(*_):
        assert compare_recruitment_scratch(o,scratch)
        assert s.game.gold[1]==5776 and s.map.armies[20].kind==28
        same('planner')

    def order(*_):
        assert replay_late_orders(o,slots,o.lib.w2d_prepareComputerHeroOrder,o.lib.w2d_orderComputerHeroToSite)
        assert s.map.armies[20].owner==-1 and s.game.gold[1]==5776
        assert ct.string_at(o.player.state+0x1167+0x5a,2)==b'\x01\0'
        assert all(s.map.armies[i].owner==1 for i in (258,259))
        same('order')

    def standing(*_):
        assert replay_late_orders(o,slots,o.lib.w2d_processStandingArmyOrders)
        calm=s.game.cities[22].data
        assert s.game.gold[1]==7068 and calm[21]==1
        assert tuple(calm[22:26])==(1,255,255,255)
        assert ct.string_at(o.player.plans+1068+0x304,2)==b'\0\0'
        same('standing')

    def cities(*_):
        assert o.lib.w2d_evaluateComputerCities(ct.byref(s))
        assert sum(city.data[21]==1 for city in s.game.cities[:s.game.n])==78
        same('cities')

    def neutral(*_):
        pending=NeutralOrder()
        assert o.lib.w2d_beginNeutralCityOrder(ct.byref(s),ct.byref(pending))==2
        same('neutral')

    def production(*_):
        assert replay_late_orders(o,slots,o.lib.w2d_processComputerProduction)
        assert s.game.gold[1]==6568
        same('production')

    def banner(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert defeats==[5] and s.game.gold[5]==0
        assert (s.world.side,s.turn,s.game.gold[2])==(2,16,312)
        same('banner')

    o.battle_prompt=True
    with ExitStack() as o.computer_checks:
        watch_local_defeat(o,defeats)
        if o.edition=='2.2.5-demo':
            o.watch_computer(d.location('allocateMission',7),remember_group)
        for name,offset,callback in (
            ('computerMain',0,computer),('armyAI',0,planner),
            ('prepareNewArmy',0,lambda *_:gather_recruitment_scratch(o,scratch)),
            ('armyAI',0x121,order),('armyAI',0x258,standing),('armyAI',0x2b5,cities),
            ('armyAI',0x2e7,neutral),('armyAI',0x424,production),('humanStart',0x2d7,banner),
        ):
            o.watch_computer(d.location(name,offset),callback)
        d.run('endTurn',instruction_limit=120000000)
    o.battle_prompt=False
    assert visited==['computer','planner','order','standing','cities','neutral','production','banner']


    seventeenth_computer_opening(o)


def seventeenth_computer_opening(o):
    def separate_ruins(s):
        assert (s.map.armies[2].bytes14[1]>>1)==13
        assert all((s.map.armies[i].bytes14[1]>>1)==8 for i in (19,213,258,259))

    quiet_computer_round(o,(17,6568,7703,7103,300),separate_ruins)
    quiet_computer_round(o,(18,7103,8177,7577,288))


def quiet_computer_round(o,expected,check_order=None):
    turn,start_gold,opening_gold,finish_gold,dwarf_gold=expected
    d,s=o.d,o.session
    advance_quiet_human_round(o)
    visited=[]
    scratch=[]
    slots=[]
    from unicorn.x86_const import UC_X86_REG_BP,UC_X86_REG_SS

    def remember_group(cpu,*_):
        at=16*cpu.reg_read(UC_X86_REG_SS)+((cpu.reg_read(UC_X86_REG_BP)-0xff)&0xffff)
        slots.append(bytes(cpu.mem_read(at,1))[0])

    def same(phase):
        o.same()
        visited.append(phase)

    def computer(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert (s.world.side,s.turn,s.game.gold[1])==(1,turn,start_gold)
        same('computer')

    def planner(*_):
        assert compare_recruitment_scratch(o,scratch)
        assert s.game.gold[1]==opening_gold
        same('planner')

    def order(*_):
        assert replay_late_orders(o,slots,o.lib.w2d_prepareComputerHeroOrder,o.lib.w2d_orderComputerHeroToSite)
        if check_order: check_order(s)
        same('order')

    def standing(*_):
        assert replay_late_orders(o,slots,o.lib.w2d_processStandingArmyOrders)
        assert s.game.gold[1]==opening_gold
        same('standing')

    def cities(*_):
        assert o.lib.w2d_evaluateComputerCities(ct.byref(s))
        assert sum(city.data[21]==1 for city in s.game.cities[:s.game.n])==78
        same('cities')

    def neutral(*_):
        pending=NeutralOrder()
        assert o.lib.w2d_beginNeutralCityOrder(ct.byref(s),ct.byref(pending))==2
        same('neutral')

    def production(*_):
        assert replay_late_orders(o,slots,o.lib.w2d_processComputerProduction)
        assert s.game.gold[1]==finish_gold
        same('production')

    def banner(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert (s.world.side,s.turn,s.game.gold[2])==(2,turn,dwarf_gold)
        same('banner')

    o.battle_prompt=True
    with ExitStack() as o.computer_checks:
        if o.edition=='2.2.5-demo':
            o.watch_computer(d.location('allocateMission',7),remember_group)
        for name,offset,callback in (
            ('computerMain',0,computer),('armyAI',0,planner),
            ('prepareNewArmy',0,lambda *_:gather_recruitment_scratch(o,scratch)),
            ('armyAI',0x121,order),('armyAI',0x258,standing),('armyAI',0x2b5,cities),
            ('armyAI',0x2e7,neutral),('armyAI',0x424,production),('humanStart',0x2d7,banner),
        ):
            o.watch_computer(d.location(name,offset),callback)
        d.run('endTurn',instruction_limit=120000000)
    o.battle_prompt=False
    assert visited==['computer','planner','order','standing','cities','neutral','production','banner']


def verify_second_strategy(o,cleared):
    d,s=o.d,o.session
    later_entries(d)
    visited=[]
    def computer(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))==1
        assert s.world.side==1 and s.turn==2 and o.player.dialog==4
        o.same()
        visited.append('computer')
    o.watch_computer(d.location('computerMain'),computer)
    def planner(*_):
        assert o.lib.w2d_beginComputerOpening(ct.byref(s),os.fsencode(o.install))
        assert s.game.gold[1]==147
        assert (s.map.armies[13].points,s.map.armies[81].points)==(12,16)
        assert all(bytes(s.game.cities[i])[45]==1 for i in (64,66))
        o.same()
        visited.append('planner')
    o.watch_computer(d.location('armyAI'),planner)
    def searched(*_):
        assert o.lib.w2d_prepareComputerHeroOrder(ct.byref(s))==1
        o.same()
        visited.append('site')
    o.watch_computer(d.location('rankSites'),searched)
    def ordered(*_):
        assert o.lib.w2d_orderComputerHeroToSite(ct.byref(s))==1
        o.same()
        visited.append('ordered')
    o.watch_computer(d.location('armyAI',0x121),ordered)
    predictions=[]
    if not cleared:
        def predicted(*_):
            predictions.append(struct.unpack('<2h',d.args(4)))
        o.watch_computer(d.location('rescueOdds'),predicted)
    def standing(*_):
        assert o.lib.w2d_processStandingArmyOrders(ct.byref(s))
        o.same()
        assert s.game.cities[58].data[21]==1 and s.map.armies[13].points==2
        if not cleared:
            ally=s.map.armies[82]
            assert (ally.position.x,ally.position.y,ally.points,ally.bytes14[1]>>1)==(51,117,0,65)
            assert (ally.order.x,ally.order.y)==(45,121)
            assert predictions==[(26,125),(44,121),(33,115),(31,109),(62,94),(40,93),(30,92)]
        visited.append('standing')
    o.watch_computer(d.location('armyAI',0x258),standing)
    def cities(*_):
        assert o.lib.w2d_evaluateComputerCities(ct.byref(s))
        o.same()
        visited.append('cities')
    o.watch_computer(d.location('armyAI',0x2b5),cities)
    def neutral(*_):
        order=NeutralOrder()
        assert o.lib.w2d_beginNeutralCityOrder(ct.byref(s),ct.byref(order)), (o.player.dialog,order.army,order.origin,order.target)
        assert (order.army,order.origin,order.target)==(13,58,54) and o.player.dialog==13,(order.army,order.origin,order.target,o.player.dialog)
        assert o.lib.w2d_finishNeutralCityOrders(ct.byref(s),ct.byref(order)), o.player.dialog
        o.same()
        visited.append('neutral')
    o.watch_computer(d.location('armyAI',0x2e7),neutral)
    def production(*_):
        assert o.lib.w2d_processComputerProduction(ct.byref(s))
        o.same()
        assert [s.game.cities[i].data[45] for i in (58,64,66)]==[2,1,1]
        visited.append('production')
    o.watch_computer(d.location('armyAI',0x424),production)
    d.entries['progress']=far(d,'computerMain',0xc)
    progress=[]
    o.watch_computer(d.location('progress'),lambda *_:progress.append(d.args(2)[0]))
    def human(*_):
        assert d.word(o.gs+0x110)==2 and d.word(o.gs+0x135)==2
        visited.append('human')
    o.watch_computer(d.location('humanStart'),human)
    def banner(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s)) and o.player.dialog==1
        assert s.world.side==2 and s.turn==2 and not s.map.selected and not any(s.map.group)
        o.same()
        visited.append('banner')
    o.watch_computer(d.location('humanStart',0x2d7),banner)
    d.run('endTurn',instruction_limit=45000000)
    assert visited==['computer','planner','site','ordered','standing','cities','neutral','production','human','banner']
    assert progress==[5,10,15,20,25,30,40,45,50,55,60,65,70,75,80,85,90,100]
