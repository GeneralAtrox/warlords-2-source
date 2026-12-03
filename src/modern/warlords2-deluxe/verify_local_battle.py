"""Compare a selected army's live attack, battle result and player decisions in DOS."""
import ctypes as ct
import struct
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_AX

from verify_armies import Army
from verify_assaults import far
from verify_originals import U8, I16, BYTES
from verify_combat import Combat, Battle, Roster, PA
from verify_originals import STACK
from verify_strategic import compare_saved_plans, install_saved_plans, PLAN_BASE, PLAN_BYTES
from verify_production import SavedSession


def install_local_packets(opening):
    if hasattr(opening,"local_packets"):
        return opening.local_packets
    d=opening.d
    seg,off=d.entries["runFight"]
    d.entries["apply"]=(seg,off+472)
    packets=[]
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
        packets.append((msg,body))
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
    opening.army_receiver_calls=[]
    for cmd,offset in ((6,0),(7,0x21),(8,0x30)):
        case='localArmyCommand'+str(cmd)
        d.entries[case]=(net,d.word(16*net+table+2*(cmd-4)))
        seg,ip=far(d,case,offset)
        address=16*seg+ip
        def received(*_,cmd=cmd): opening.army_receiver_calls.append(cmd)
        d.cpu.hook_add(UC_HOOK_CODE,received,begin=address,end=address)
    for cmd,size in [(0x22,48),(0x14,95),(0x1d,150)]:
        addr=d.word(16*net+table+2*(cmd-4))
        label='packet'+str(cmd)
        d.entries[label]=(net,addr)
        code=bytes(d.cpu.mem_read(16*net+addr,size))
        if cmd==0x14: calls=[code.index(b'\xb9\x41\x00\x9a')+8]
        elif cmd==0x1d: calls=[code.index(b'\x9a',code.index(b'\x85\x01\x00\x00')+4)]
        else: calls=[code.index(b'\x9a'),code.index(b'\x9a',code.index(b'\x9a')+5)]
        for offset in calls: d.patch_call(label,offset,lambda *_:None)
    opening.local_packets=packets
    d.cpu.ctl_flush_tb()
    return packets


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
        # the original game. The strategy observer runs on the persistent side banks. Presentation services stay headless.
        quiet=lambda *_:None
        for label,offsets in [('unitdef',(5,0x46)),('manager',(0x1c4,0x326,0x32c,0x338,0x4c5,0x521,0x547,0x54c)),
                              ('apply',(0x326,0x384,0x396,0x487,0x493,0x5ec)),('menu',(0xa1,0x167,0x173,0x18f,0x238)),
                              ('chooseOccupy',(3,0xe)),('victoryEvent',(0x7c9-0x694,0x7d3-0x694))]:
            for delta in offsets: d.patch_call(label,delta,quiet)
        for label,delta,value in [('manager',0x2ba,0),('manager',0x539,1),('menu',0x22a,0)]:
            d.patch_call(label,delta,lambda cpu,*_,v=value:cpu.reg_write(UC_X86_REG_AX,v))
        # Skip the pixel-only caption writes but execute both random wording choices
        # and the original tutorial page gate after painting.
        d.cpu.mem_write(d.location('menu',0x17b),b'\xe9'+struct.pack('<h',0x1ee-0x17e))
        d.entries['observeBattle']=far(d,'manager',0x31c)
        if hasattr(opening,'payload'): install_saved_plans(opening)
        self.packets=[]
        self.link_packets()
        self.battle_messages=[]
        if 'lookupPage' in d.entries:
            # Earlier headless setup can temporarily replace the shared string copy.
            sg,ip=far(d,'lookupPage',0x33d-0x141)
            loc=16*sg+ip
            d.cpu.mem_write(loc,opening.flat[opening.header+loc:opening.header+loc+1])
        else:
            # The tournament save and its army set ship independently of STRING.TEX.
            # This field battle requests fixed entries 146:0 (won) or 147:0 (lost).
            def text_lookup(cpu,*_):
                handle,group,index=struct.unpack('<3H',d.args(6))
                self.battle_messages.append((group,index))
                cpu.reg_write(UC_X86_REG_AX,0)
            d.patch_call('manager',0x486,text_lookup)
            d.patch_call('manager',0x490,quiet)
            # Run the original encounter-history formatter up to its out-of-bank writer.
            at=d.location('apply',0xf)
            assert d.cpu.mem_read(at,1)==b'\xe8'
            sg,ip=d.entries['apply']
            d.entries['fieldHistory']=(sg,ip+0xf+3+struct.unpack('<h',d.cpu.mem_read(at+1,2))[0])
            d.patch_call('fieldHistory',0x255f-0x2436,quiet)
        d.cpu.ctl_flush_tb()

    def link_packets(self):
        self.packets=install_local_packets(self.opening)
        self.packets.clear()

    def compare_battle(self):
        o,core=self.opening,self.core
        d=o.d
        b=o.player.last_battle
        for i,side in enumerate((b.attackers,b.defenders)):
            count=d.cpu.mem_read(core.base+0xcb4+i,1)[0]
            assert side.count==count
            # DOS retains unused array tails between encounters; only staged slots participate.
            for addr,key in [(0xbec,'alive'),(0xc3c,'types'),(0xc64,'hits'),(0xc8c,'strength')]:
                assert d.cpu.mem_read(core.base+addr+8*i,count)==bytes(getattr(side,key))[:count],key
        n=b.casualties
        assert d.cpu.mem_read(core.base+0xb7c,n+1)==bytes([n])+bytes(b.losses)[:n]
        assert d.word(core.base+0xb7a)==b.unopposed

    def field_attack(self, runtime_seed):
        o=self.opening
        s,d=o.s,o.d
        o.lib.w2d_attackSelectedSquare.argtypes=[ct.POINTER(SavedSession),I16,I16]
        if runtime_seed is not None:
            # The save omits the process RNG. Replay a second valid process state
            # to cover the other outcome with the same unmodified armies and map.
            o.player.seed=runtime_seed
            d.cpu.mem_write(o.seed,struct.pack('<I',runtime_seed))
        d.entries['stepAttack']=(d.entries['playerDestination'][0],0x4e2)
        assert far(d,'stepAttack',0x534-0x4e2)==d.entries['manager']
        received=len(o.army_receiver_calls)
        d.run('stepAttack',4,instruction_limit=12000000)
        result=o.lib.w2d_attackSelectedSquare(ct.byref(s),55,79)
        assert result==(runtime_seed==34)
        self.compare_battle()
        o.compare_saved_state()
        if result:
            assert 7 in o.army_receiver_calls[received:] and (7, struct.pack('<hh',14,0)) in self.packets
            assert s.map.group_mode==0 and not any(s.map.group[1:])
            assert ct.addressof(s.map.selected.contents)==ct.addressof(s.map.group[0].contents)==ct.addressof(s.map.armies[14])
        assert o.player.seed==struct.unpack('<I',d.cpu.mem_read(o.seed,4))[0]
        assert self.battle_messages==[(146 if result else 147,0)]
        lost=[struct.unpack('<h',body)[0] for tag,body in self.packets if tag==0x12]
        assert lost==([23,45,200,111,272,201,64,9,1] if result else [23,45,14,200,111])
        tables=[body for tag,body in self.packets if tag==0x2c]
        assert [int.from_bytes(b[:2],'little') for b in tables]==[4,0]
        g=ct.string_at(o.player.state,12003)
        for table in tables:
            base=0x1163+80*int.from_bytes(table[:2],'little')
            assert table[2:]==g[base:base+80]
        compare_saved_plans(o)
        changes=[b for tag,b in self.packets if tag==0x2d]
        assert len(changes)==1 and int.from_bytes(changes[0][:2],'little')==4
        assert changes[0][2:]==ct.string_at(o.player.plans+1068*4+0x3bc,112)
        assert not s.world.active
        return len(lost)

    def statistics_cases(self):
        o=self.opening
        d,core=o.d,self.core
        call=d.location('apply',0xa)
        assert d.cpu.mem_read(call,1)==b'\xe8'
        sg,ip=d.entries['apply']
        dest=ip+0xa+3+struct.unpack('<h',d.cpu.mem_read(call+1,2))[0]
        assert d.entries['recordBattleCasualties']==(sg,dest)
        emit=ct.CFUNCTYPE(None,ct.c_void_p,I16,BYTES)
        fn=o.lib.w2d_recordBattleCasualties
        fn.argtypes=[BYTES,PA,ct.POINTER(Battle),ct.POINTER(Roster),BYTES,emit,ct.c_void_p]
        original=bytes(d.cpu.mem_read(o.gs,12003))
        for sides in [(0,7),(7,0),(2,15),(15,4)]:
            for winner in (0,1):
                for cls in (2,7):
                    state=(U8*12003).from_buffer_copy(original)
                    state[0x1163:0x13e3]=bytes([255])*640
                    flags=(U8*29)()
                    flags[2]=1
                    d.cpu.mem_write(o.c.transport,bytes(174))
                    d.cpu.mem_write(o.c.transport+6*2+4,bytes([1]))
                    army=(Army*6)()
                    battle=Battle()
                    roster=Roster()
                    roster.side,battle.defender_side=sides
                    roster.tile_class=cls
                    for team in (0,1):
                        unit=battle.defenders if team else battle.attackers
                        pointers=roster.defenders if team else roster.attackers
                        unit.count=3
                        for i,kind in enumerate((1,2,28)):
                            idx=team*3+i
                            army[idx].kind=kind
                            army[idx].flags=0x1000 if i==0 else 0
                            unit.types[i]=kind
                            unit.alive[i]=int(team==winner and i==2)
                            pointers[i]=ct.pointer(army[idx])
                            d.cpu.mem_write(o.c.armies+22*idx,bytes(army[idx]))
                            d.cpu.mem_write(core.base+(0xcd6 if team else 0xcb6)+4*i,o.c.ptr(idx))
                        d.cpu.mem_write(core.base+0xbc4+8*team,bytes([int(cls==2),0,0]))
                    for i in range(22):
                        at=0xce9+i*29
                        state[at:at+29]=bytes(29)
                        state[at+22:at+25]=struct.pack('<Bh',3 if i%3 else 2,(2,5)[i%2])
                    d.cpu.mem_write(o.gs,bytes(state))
                    core.stage(battle,sides[0])
                    # Staging the precomputed fight changes the optional game flags.
                    # Use the original state of these flags on both sides.
                    d.cpu.mem_write(o.gs,bytes(state))
                    self.packets.clear()
                    d.run('recordBattleCasualties')
                    sent=[]
                    capture=emit(lambda _,side,table:sent.append(struct.pack('<h',side)+ct.string_at(table,80)))
                    fn(state,army,ct.byref(battle),ct.byref(roster),flags,capture,None)
                    assert bytes(state)==d.cpu.mem_read(o.gs,12003)
                    assert sent==[body for tag,body in self.packets if tag==0x2c]
                    assert len(sent)==2

    def strategic_statistics_cases(self):
        o=self.opening
        d=o.d
        emit=ct.CFUNCTYPE(None,ct.c_void_p,I16,BYTES)
        fn=o.lib.w2d_recordStrategicBattle
        fn.argtypes=[BYTES,ct.POINTER(Battle),ct.POINTER(Roster),emit,ct.c_void_p]
        ref=bytes([255])*8*PLAN_BYTES
        units=(Army*4)()
        roster=Roster()
        units[0].owner=3
        roster.attackers[0]=ct.pointer(units[0])
        for i,kind in enumerate((28,12,28)):
            units[i+1].kind=kind
            roster.defenders[i]=ct.pointer(units[i+1])
        for i in range(4): d.cpu.mem_write(o.c.armies+22*i,bytes(units[i]))
        d.cpu.mem_write(STACK+0x5000,b''.join(o.c.ptr(i) for i in range(1,4)))
        d.cpu.mem_write(STACK+0x5010,o.c.ptr(0))
        for side in (0,7,15):
            for tile_class in (0,10):
                for count,alive in ((0,()),(3,(0,0,0)),(3,(1,0,1)),(3,(1,1,1))):
                    battle=Battle()
                    battle.defender_side,roster.tile_class=side,tile_class
                    battle.defenders.count=count
                    for i,a in enumerate(alive): battle.defenders.alive[i]=a
                    self.core.stage(battle,3)
                    d.cpu.mem_write(d.map_base,bytes((0,side)))
                    d.cpu.mem_write(o.gs+0x710,bytes([tile_class]))
                    d.cpu.mem_write(PLAN_BASE,ref)
                    rebuilt=(U8*len(ref)).from_buffer_copy(ref)
                    self.packets.clear()
                    d.run('observeBattle',0,0,0x5000,STACK>>4,0x5010,STACK>>4)
                    sent=[]
                    callback=emit(lambda _,n,p: sent.append(struct.pack('<h',n)+ct.string_at(p,112)))
                    fn(rebuilt,ct.byref(battle),ct.byref(roster),callback,None)
                    assert bytes(rebuilt)==d.cpu.mem_read(PLAN_BASE,len(ref)),(side,tile_class,alive)
                    assert sent==[b for tag,b in self.packets if tag==0x2d]
                    assert len(sent)==int(side!=15)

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
        self.compare_battle()
        assert s.world.active and s.world.city==3
        assert o.tutorial.expected[-1]==10
        d.cpu.mem_write(STACK+0x6000,struct.pack('<2h',9,choice))
        d.run('victoryEvent',0x6000,STACK>>4,instruction_limit=5000000)
        assert o.lib.w2d_finishLocalConquest(ct.byref(s),choice)
        o.same()
        if choice==1: assert o.tutorial.expected[-1]==6 and s.world.panel.city==3
