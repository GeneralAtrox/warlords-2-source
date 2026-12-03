"""Follow a local Erythea end-turn through the first computer's opening actions."""
import ctypes as ct
import os
import struct
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_AX
from verify_assaults import far, CityRecord
from verify_originals import END
from verify_player import entry
from verify_production import SavedSession


def computer_opening(o):
    d,s=o.d,o.session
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
    progress=[]
    def allow(cpu,*_):
        progress.append(struct.unpack('<h',d.args(2))[0])
        cpu.reg_write(UC_X86_REG_AX,1)
    d.patch_call('computerMain',0x227-0x21b,allow)
    d.patch_call('computerMain',0x239-0x21b,lambda *_:None)
    o.lib.w2d_endScenarioTurn.argtypes=[ct.POINTER(SavedSession)]
    o.lib.w2d_beginComputerOpening.argtypes=[ct.POINTER(SavedSession),ct.c_char_p]
    visited=[]
    def entered(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s))
        assert s.world.side==1 and o.player.dialog==4
        o.same()
        visited.append('computer')
    d.cpu.hook_add(UC_HOOK_CODE,entered,begin=d.location('computerMain'),end=d.location('computerMain'))
    # Stop before the strategic planner's first instruction and preserve every game bank.
    at=d.location('armyAI')
    assert d.cpu.mem_read(at,3)==b'\x55\x8b\xec'
    d.cpu.mem_write(at,b'\xbc\x04\xfe\xea'+struct.pack('<HH',0,END>>4))
    def reached(*_):
        assert d.args(2)==b'\x01\x00'
        assert o.lib.w2d_beginComputerOpening(ct.byref(s),os.fsencode(o.install))
        assert o.player.dialog==5
        o.same()
        visited.append('planner')
    d.cpu.hook_add(UC_HOOK_CODE,reached,begin=at,end=at)
    d.cpu.ctl_flush_tb()
    d.run('endTurn',instruction_limit=35000000)
    assert visited==['computer','planner'] and progress==[5]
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
