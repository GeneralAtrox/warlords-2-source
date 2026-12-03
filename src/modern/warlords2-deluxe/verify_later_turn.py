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
    if not cleared:
        # Different residual order-class bits leave one fresh ally behind.
        # The original rescues it after its standing order. The portable
        # planner guards that unported prediction before changing its army bank.
        def guarded(*_):
            assert o.lib.w2d_processStandingArmyOrders(ct.byref(s))==0
            o.same()
            visited.append('guarded')
        o.watch_computer(d.location('armyAI',0x121),guarded)
        def rescued(*_):
            raw=d.cpu.mem_read(o.tile_ptr+34944+22*82,22)
            assert tuple(raw[i] for i in (0,2,5,7))==(51,117,1,0)
            visited.append('original-rescue')
        o.watch_computer(d.location('armyAI',0x258),rescued)
        d.run('endTurn',instruction_limit=45000000)
        assert d.word(o.gs+0x110)==2 and d.word(o.gs+0x135)==2
        assert visited==['computer','planner','site','ordered','guarded','original-rescue']
        return
    def standing(*_):
        assert o.lib.w2d_processStandingArmyOrders(ct.byref(s))
        o.same()
        assert s.game.cities[58].data[21]==1 and s.map.armies[13].points==2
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
