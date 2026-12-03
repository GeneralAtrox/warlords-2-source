"""Follow a local Erythea end-turn through the first computer's opening actions."""
import ctypes as ct
from contextlib import ExitStack
import os
import struct
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_AX
from verify_assaults import far, CityRecord
from verify_originals import END, STACK
from verify_player import entry
from verify_production import SavedSession


def computer_opening(o):
    with ExitStack() as o.computer_checks:
        compare_computer_opening(o)


def prepare_computer_replay(o):
    d=o.d
    demo=o.edition=='2.2.5-demo'
    entry(d,o.rows,'endTurn',0x2a49 if demo else 0x2b14,304)
    for delta in (0x1f,0x32,0x6c): d.patch_call('endTurn',delta,lambda *_:None)
    code=bytes(d.cpu.mem_read(d.location('incomingSide'),646))
    cursor=code.index(b'\x6a\x02\x9a')
    d.patch_call('incomingSide',cursor+2,lambda *_:None)
    side_arg=b'\x26\xff\x36\x10\x01\x9a'
    first=code.index(side_arg,cursor)+5
    second=code.index(side_arg,first+5)+5
    d.entries['computerStart']=far(d,'incomingSide',first)
    d.entries['computerMain']=far(d,'incomingSide',second)
    d.entries['armyAI']=far(d,'computerMain',0xdb)
    assert far(d,'computerStart',0x1ca)==d.entries['countCitiesBySide']
    # Toolbar, progress dialog and event polling are external presentation services.
    for delta in (0x17,0x24,0x169,0x17d,0x185,0x1b8,0x1c0):
        d.patch_call('computerStart',delta,lambda *_:None)
    def connect_receivers(*_):
        from verify_local_battle import install_local_packets
        seg,off=d.entries['runFight']
        d.entries['apply']=(seg,off+472)
        d.entries['humanManager']=(seg,0)
        d.entries['unitstage']=far(d,'humanManager',0x2e2)
        d.entries['unitdef']=far(d,'unitstage',0x9a5-0x8d)
        d.cpu.mem_write(STACK+0x4000,o.army_set_bytes)
        d.cpu.mem_write(o.ds+d.word(d.location('unitdef',0x13)),struct.pack('<HH',0x4000,STACK>>4))
        for pos in (5,0x46): d.patch_call('unitdef',pos,lambda *_:None)
        active=d.location('xDice',-0x23)
        assert d.cpu.mem_read(active,7)==bytes.fromhex('55 8b ec 8a 46 06 a2')
        assert d.cpu.mem_read(o.ds+d.word(active+7),1)==bytes([1])
        o.outgoing_reputation=d.word(o.gs+0x10e3)
        install_local_packets(o)
        d.cpu.ctl_flush_tb()
    before=d.location('endTurn')
    o.watch_computer(before,connect_receivers)
    progress=[]
    def allow(cpu,*_):
        progress.append(struct.unpack('<h',d.args(2))[0])
        cpu.reg_write(UC_X86_REG_AX,1)
    d.patch_call('computerMain',0x227-0x21b,allow)
    d.patch_call('computerMain',0x239-0x21b,lambda *_:None)
    o.lib.w2d_endScenarioTurn.argtypes=[ct.POINTER(SavedSession)]
    o.lib.w2d_beginComputerOpening.argtypes=[ct.POINTER(SavedSession),ct.c_char_p]
    return progress


def compare_computer_opening(o):
    d,s=o.d,o.session
    progress=prepare_computer_replay(o)
    visited=[]
    def entered(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert s.world.side==1 and o.player.dialog==4
        penalties=[struct.unpack('<2h',body) for code,body in o.local_packets if code==0x1e]
        assert len(penalties)==7 and all(side==0 and 11<=value<=20 for side,value in penalties)
        assert d.word(o.gs+0x10e3)==s.world.penalties[0]==o.outgoing_reputation+sum(n for _,n in penalties)
        o.same()
        visited.append('computer')
    o.watch_computer(d.location('computerMain'),entered)
    from verify_computer_hero import trace_computer_hero
    at=d.location('armyAI')
    assert d.cpu.mem_read(at,3)==b'\x55\x8b\xec'
    final=d.location('armyAI',0x44d)
    original_end=bytes(d.cpu.mem_read(final,8))
    trace_computer_hero(o,visited)
    if o.return_to_human:
        from verify_computer_handoff import trace_return
        trace_return(o,visited,original_end)
    def reached(*_):
        assert d.args(2)==b'\x01\x00'
        assert o.lib.w2d_beginComputerOpening(ct.byref(s),os.fsencode(o.install))
        assert o.player.dialog==5
        o.same()
        visited.append('planner')
    o.watch_computer(at,reached)
    d.cpu.ctl_flush_tb()
    d.run('endTurn',instruction_limit=35000000)
    expected=['computer','planner','hero','ordered','standing','cities','neutral_order','neutral_battle','neutral_end','production','vectors']
    if o.return_to_human: expected+=['diplomacy','strategy-sent','human','banner']
    assert visited==expected and progress==[5,10,15,20,25,30,40,45,50,55,60,65,70,75,80,85,90,100]
    count_cities(o)


def count_cities(o):
    d,s=o.d,o.session
    fn=o.lib.w2d_countCitiesBySide
    fn.argtypes=[ct.POINTER(CityRecord),ct.c_int16,ct.POINTER(ct.c_int16)]
    out=o.ds+d.word(d.location('countCitiesBySide',0x433+2-0x428))
    before=bytes(d.cpu.mem_read(o.gs+0x157b,6502))
    for n in (0,1,s.game.n,100):
        cities=(CityRecord*100)()
        for i in range(n):
            if n==s.game.n: cities[i]=s.game.cities[i]
            else: cities[i].data[21]=(0,7,15,5)[i%4]
        totals=(ct.c_int16*8)(*([-99]*8))
        d.cpu.mem_write(o.gs+0x157b,struct.pack('<h',n)+bytes(cities))
        d.cpu.mem_write(out-2,b'AB'+bytes(totals)+b'CD')
        d.run('countCitiesBySide')
        fn(cities,n,totals)
        assert d.cpu.mem_read(out-2,20)==b'AB'+bytes(totals)+b'CD'
    d.cpu.mem_write(o.gs+0x157b,before)
