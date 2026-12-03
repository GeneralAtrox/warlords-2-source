"""Check the DOS map event registration and the computer's actual return to a human."""
import ctypes as ct
import struct
from unicorn import UC_HOOK_CODE
from verify_assaults import far


def bind_main_page(o):
    d=o.d
    d.entries['setMainPage']=far(d,'mainMap',0x5d)
    d.entries['setPageActions']=far(d,'setMainPage',0xd3-0xf)
    at=d.location('setMainPage')
    raw=o.flat[o.header+at:o.header+at+0x146]
    assert raw[:4]==bytes.fromhex('55 8b ec 56') and raw[0xbf-0xf:0xbf-0xf+4]==bytes.fromhex('66 ff 76 18')
    # Use the original control registration instructions and their parameters.
    # Resource loading, drawing and the page's on-open presentation are external.
    d.cpu.mem_write(at,raw[:4])
    d.cpu.mem_write(at+4,b'\xe9'+struct.pack('<h',0xbf-0x16))
    d.cpu.mem_write(at+0xd8-0xf,bytes.fromhex('83 c4 12 5e 5d cb'))
    at=d.location('setPageActions')
    original=o.flat[o.header+at:o.header+at+0x2b]
    assert original[0x21-0xa:0x21-0xa+2]==bytes.fromhex('66 a3')
    d.cpu.mem_write(at,original)
    d.cpu.mem_write(at+0x35-0xa,bytes.fromhex('31 c0 c9 cb'))
    callback=o.ds+d.word(at+0x23-0xa)
    def bound(*_):
        action=bytes(d.cpu.mem_read(callback,4))
        page=d.location('mainMap')
        assert d.cpu.mem_read(page+0x4e,1)==b'\x68' and d.cpu.mem_read(page+0x4b,1)==b'\x68'
        assert action==d.cpu.mem_read(page+0x4f,2)+d.cpu.mem_read(page+0x4c,2)
        assert action!=bytes(4)
        o.map_callback=callback
    after=d.location('mainMap',0x62)
    d.cpu.hook_add(UC_HOOK_CODE,bound,begin=after,end=after)
    d.cpu.ctl_flush_tb()


def keyboard_input(o,entry,exit_):
    # The test CPU loads the DOS image at address zero. The BIOS modifier byte
    # overlaps the resident image at 0040:0017, so supply no keys only during
    # the game's two BIOS reads and then restore the exact resident byte.
    d=o.d
    resident=bytes(d.cpu.mem_read(0x417,1))
    d.cpu.hook_add(UC_HOOK_CODE,lambda cpu,*_:cpu.mem_write(0x417,bytes(1)),begin=entry,end=entry)
    d.cpu.hook_add(UC_HOOK_CODE,lambda cpu,*_:cpu.mem_write(0x417,resident),begin=exit_,end=exit_)


def trace_return(o,visited,original_end):
    d,s,p=o.d,o.session,o.player
    final=d.location('armyAI',0x44d)
    d.cpu.mem_write(final,original_end)
    keyboard_input(o,d.location('armyAI',0x141),d.location('armyAI',0x145))
    keyboard_input(o,d.location('armyAI',0x46e),d.location('armyAI',0x471))
    d.entries['closeSender']=far(d,'computerMain',0x304-0x21b)
    d.entries['closeComputer']=far(d,'closeSender',3)
    assert far(d,'closeComputer',0x42f-0x313)==d.entries['incomingSide']
    assert far(d,'armyAI',0x462)[1]==0x105e
    marks={}
    close_calls=[]
    def closing(*_):
        close_calls.append(d.word(o.gs+0x110))
    close=d.location('closeComputer')
    d.cpu.hook_add(UC_HOOK_CODE,closing,begin=close,end=close)
    def before(*_):
        marks['packets']=len(o.local_packets)
        marks['reputation']=d.word(o.gs+0x10e3+2*s.world.side)
    d.cpu.hook_add(UC_HOOK_CODE,before,begin=final,end=final)
    def diplomacy(*_):
        penalties=[struct.unpack('<2h',body) for code,body in o.local_packets[marks['packets']:] if code==0x1e]
        assert len(penalties)==6 and all(side==1 and 11<=amount<=20 for side,amount in penalties)
        assert d.word(o.gs+0x10e5)==marks['reputation']+sum(amount for side,amount in penalties)
        marks['packets']=len(o.local_packets)
        visited.append('diplomacy')
    after=d.location('armyAI',0x467)
    d.cpu.hook_add(UC_HOOK_CODE,diplomacy,begin=after,end=after)
    def strategy(*_):
        packets=o.local_packets[marks['packets']:]
        assert [code for code,_ in packets]==[0x2a]+[0x2b]*6
        assert struct.unpack('<h',packets[0][1])==(1,)
        chunks=[]
        for i,(_,body) in enumerate(packets[1:]):
            node,size,index=struct.unpack_from('<3h',body)
            assert index==i and node==0 and size==(200 if i<5 else 68) and len(body)==206
            chunks.append(body[6:6+size])
        assert b''.join(chunks)==ct.string_at(p.plans+1068,1068)
        marks['packets']=len(o.local_packets)
        visited.append('strategy-sent')
    after=d.location('armyAI',0x488)
    d.cpu.hook_add(UC_HOOK_CODE,strategy,begin=after,end=after)
    human=d.location('humanStart')
    def human_start(*_):
        assert d.word(o.gs+0x110)==2 and d.word(o.gs+0x173)==3
        assert [code for code,_ in o.local_packets[marks['packets']:]]==[0x29]
        assert close_calls and close_calls[0]==1
        assert d.cpu.mem_read(o.map_callback,4)!=bytes(4)
        visited.append('human')
    d.cpu.hook_add(UC_HOOK_CODE,human_start,begin=human,end=human)
    def banner(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(s)) and p.dialog==1
        assert s.world.side==2 and s.turn==1 and not s.map.selected and not any(s.map.group)
        assert s.game.gold[2]==177 and s.map.armies[32].owner==2 and s.map.armies[32].points==24
        o.same()
        visited.append('banner')
    after=human+0x2d7
    d.cpu.hook_add(UC_HOOK_CODE,banner,begin=after,end=after)
