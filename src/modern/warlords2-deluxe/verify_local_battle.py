"""Compare a selected army's live attack, battle result and player decisions in DOS."""
import ctypes as ct
import struct
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_AX

from verify_armies import Army
from verify_assaults import far
from verify_originals import U8, I16, BYTES
from verify_combat import Combat
from verify_originals import STACK
from verify_production import SavedSession


class LocalCombat:
    def __init__(self,opening):
        self.opening=opening
        d=opening.d
        self.core=Combat(d)
        seg,off=d.entries['runFight']
        d.entries['manager']=(seg,0)
        d.entries['apply']=(seg,off+472)
        d.entries['stage']=far(d,'manager',0x2e2)
        d.entries['menu']=far(d,'manager',0x583)
        d.entries['unitdef']=far(d,'stage',0x9a5-0x8d)
        lookup=opening.ds+d.word(d.location('unitdef',0x13))
        army_set=opening.army_set_bytes
        d.cpu.mem_write(STACK+0x4000,army_set)
        d.cpu.mem_write(lookup,struct.pack('<HH',0x4000,STACK>>4))
        assert struct.unpack('<10h',d.cpu.mem_read(opening.ds+d.word(d.location('stage',0xae8+2-0x8d)),20))==(0,0,0,0,1,1,1,2,2,3)
        # The selected army, descriptors, dice, strength, upkeep and outcome run in
        # the original game. Painting, sound, the battle flyover and modal wait are services.
        quiet=lambda *_:None
        for label,offsets in [('unitdef',(5,0x46)),('manager',(0x1c4,0x31c,0x326,0x32c,0x338,0x4c5,0x521,0x547,0x54c)),
                              ('apply',(0x326,0x384,0x396,0x487,0x493,0x5ec)),('menu',(0xa1,0x167,0x173,0x18f,0x238)),
                              ('chooseOccupy',(3,0xe)),('victoryEvent',(0x7c9-0x694,0x7d3-0x694))]:
            for delta in offsets: d.patch_call(label,delta,quiet)
        for label,delta,value in [('manager',0x2ba,0),('manager',0x539,1),('menu',0x22a,0)]:
            d.patch_call(label,delta,lambda cpu,*_,v=value:cpu.reg_write(UC_X86_REG_AX,v))
        # Skip the pixel-only caption writes but execute both random wording choices
        # and the original tutorial page gate after painting.
        d.cpu.mem_write(d.location('menu',0x17b),b'\xe9'+struct.pack('<h',0x1ee-0x17e))
        self.packets=[]
        self.link_packets()
        # Some earlier headless setup calls temporarily stub the shared string copy.
        sg,ip=far(d,'lookupPage',0x33d-0x141)
        loc=16*sg+ip
        d.cpu.mem_write(loc,opening.flat[opening.header+loc:opening.header+loc+1])
        d.cpu.ctl_flush_tb()

    def link_packets(self):
        d=self.opening.d
        d.entries['killSender']=far(d,'apply',0x1d2)
        net=d.entries['killSender'][0]
        switch=bytes(d.cpu.mem_read(net*16,32)).index(b'\x55\x8b\xec')
        d.entries['commandSwitch']=(net,switch)
        tx_seg,tx_off=far(d,'killSender',0x34)
        tx=16*tx_seg+tx_off
        def packet(cpu,*_):
            msg,off,sg,n=struct.unpack('<4H',d.args(8))
            if msg==0x4a: return
            assert n<=1024
            body=bytes(cpu.mem_read(16*sg+off,n))
            self.packets.append((msg,body))
            cpu.mem_write(STACK+0x6400,struct.pack('<BBHH',0,0,msg,n)+body)
        d.cpu.hook_add(UC_HOOK_CODE,packet,begin=tx,end=tx)
        # Feed each packet straight back into the real receiver while preserving the
        # active visibility plane and the game-side packet format and ordering.
        loop=(b'\x55\x89\xe5\x83\x7e\x06\x4a\x74\x0e\x68'+struct.pack('<H',STACK>>4)+
              b'\x68\x00\x64\x9a'+struct.pack('<HH',switch,net)+b'\x83\xc4\x04\x5d\xcb')
        d.cpu.mem_write(tx,loop)
        d.patch_call('killSender',0x4c,lambda *_:None)
        head=bytes(d.cpu.mem_read(d.location('commandSwitch'),96))
        table=struct.unpack_from('<H',head,head.index(b'\x2e\xff\xa7')+3)[0]
        for cmd,size in [(7,48),(0x22,48),(0x14,95),(0x1d,150)]:
            addr=d.word(16*net+table+2*(cmd-4))
            label='packet'+str(cmd)
            d.entries[label]=(net,addr)
            code=bytes(d.cpu.mem_read(16*net+addr,size))
            if cmd==0x14: calls=[code.index(b'\xb9\x41\x00\x9a')+8]
            elif cmd==0x1d: calls=[code.index(b'\x9a',code.index(b'\x85\x01\x00\x00')+4)]
            elif cmd==7: calls=[code.index(b'\x9a')]
            else: calls=[code.index(b'\x9a'),code.index(b'\x9a',code.index(b'\x9a')+5)]
            for offset in calls: d.patch_call(label,offset,lambda *_:None)

    def hero_helpers(self):
        o=self.opening
        d=o.d
        lib=o.lib
        for name,ip in [('heroItemStrength',0x1081),('heroItemCommand',0x10df)]:
            assert d.entries[name]==(d.entries['stage'][0],ip)
            fn=getattr(lib,'w2d_'+name)
            fn.argtypes=[BYTES,I16]
            fn.restype=I16
        assert d.entries['awardHeroExperience']==(d.entries['heroDialog'][0],0x587)
        lib.w2d_awardHeroExperience.argtypes=[BYTES,ct.POINTER(Army),I16]
        original=bytes(d.cpu.mem_read(o.gs,12003))
        state=(U8*len(original)).from_buffer_copy(original)
        # Exercise first/last inventory slots, signed modifiers, foreign holders,
        # inactive items and the fixed +1 effect. DOS performs its original
        # far-pointer-to-army-index lookup and populates its inventory scratch list.
        for i in range(22):
            base=0xce9+29*i
            state[base:base+29]=bytes(29)
            state[base+20:base+25]=struct.pack('<BbBh',(1,2,8,4)[i%4],
                                                (-3,7,-1,2)[i%4],2 if i==12 else 3,1 if i%5==0 else 6)
        d.cpu.mem_write(o.gs,bytes(state))
        for army in (0,1,6):
            for name in ('heroItemStrength','heroItemCommand'):
                raw=d.run(name,0x8880+22*army,o.tile_ptr>>4)[0]
                assert I16(raw).value==getattr(lib,'w2d_'+name)(state,army)
        army=o.tile_ptr+0x8880+22*6
        prior=bytes(d.cpu.mem_read(army,22))
        record=Army.from_buffer_copy(prior)
        for kind,index,initial,delta in [(28,0,3,2),(28,39,5,-1),(28,15,2,-2),(28,1,234,2),
                                           (28,0,239,3),(28,2,253,32767),(5,0,1,20)]:
            record.kind=kind
            record.bytes8[2]=index
            state[0x5e3+index]=initial
            d.cpu.mem_write(o.gs,bytes(state))
            d.cpu.mem_write(army,bytes(record))
            d.run('awardHeroExperience',0x8880+22*6,o.tile_ptr>>4,delta&0xffff)
            lib.w2d_awardHeroExperience(state,ct.byref(record),delta)
            assert d.cpu.mem_read(o.gs,len(state))==bytes(state)
        d.cpu.mem_write(army,prior)
        d.cpu.mem_write(o.gs,original)

    def tutorial_attack(self,choice):
        o=self.opening
        d,s=o.d,o.session
        o.lib.w2d_attackSelectedSquare.argtypes=[ct.POINTER(SavedSession),ct.c_int16,ct.c_int16]
        o.lib.w2d_finishLocalConquest.argtypes=[ct.POINTER(SavedSession),ct.c_int]
        x,y=o.player.orders.encounter.x,o.player.orders.encounter.y
        assert (x,y)==(50,69)
        # The real directional input handler derives the neighboring square,
        # calls the destination handler, and dispatches 3/5 to the battle controller.
        d.entries['stepAttack']=(d.entries['setDestination'][0],0x4e2)
        assert far(d,'stepAttack',0x534-0x4e2)==d.entries['manager']
        d.run('stepAttack',5,instruction_limit=22000000)
        assert o.lib.w2d_attackSelectedSquare(ct.byref(s),x,y)==1
        o.same()
        assert s.world.active and s.world.city==3
        assert o.tutorial.expected[-1]==10
        d.cpu.mem_write(STACK+0x6000,struct.pack('<2h',9,choice))
        d.run('victoryEvent',0x6000,STACK>>4,instruction_limit=5000000)
        assert o.lib.w2d_finishLocalConquest(ct.byref(s),choice)
        o.same()
        if choice==1: assert o.tutorial.expected[-1]==6 and s.world.panel.city==3
