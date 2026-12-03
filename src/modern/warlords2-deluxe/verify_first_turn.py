"""Continue a genuine fresh Deluxe world through the human's opening hero decision."""
import argparse
import ctypes as ct
import hashlib
import os
from pathlib import Path
import struct

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX, UC_X86_REG_CS, UC_X86_REG_IP
from verify_gameplay import Frame, Point, U8, BYTES, EDITIONS
from verify_originals import DATA, STACK, END, HERE
from verify_player import SavedPlayer, entry
from verify_production import SavedSession, setup_library
from verify_scenario_garrisons import GarrisonOracle, Position, Scenario, far, read_rows
from verify_tutorial import TutorialTrace, verify_welcome
from verify_local_battle import LocalCombat
from verify_strategic import StrategicOpening


class Opening(GarrisonOracle):
    def __init__(self,research,edition,install,lib,clock_seconds=1):
        super().__init__(research,edition,install)
        self.lib,self.edition=lib,edition
        self.rows=read_rows(research/'decompilation'/('deluxe-'+edition)/'functions.tsv')
        d=self.d
        self.clock_seconds=clock_seconds
        self.computer_side=False
        self.return_to_human=False
        assert d.entries['xInitDice']==(d.entries['xDice'][0],d.entries['xDice'][1]+133)
        assert far(d,'xInitDice',23)==d.entries['srand']
        assert far(d,'xInitDice',11)==(0,0x31c6)
        def clock(cpu,*_):
            offset,segment=struct.unpack('<2H',d.args(4))
            cpu.mem_write(16*segment+offset,struct.pack('<I',clock_seconds))
            cpu.reg_write(UC_X86_REG_AX,clock_seconds&65535)
            cpu.reg_write(UC_X86_REG_DX,clock_seconds>>16)
        d.patch_call('xInitDice',11,clock)
        d.run('xInitDice')
        self.strategy=StrategicOpening(self)
        self.session=SavedSession()
        self.tutorial=None
        self.flat=(research/'decompilation'/('deluxe-'+edition)/'flat-analysis.exe').read_bytes()
        self.header=struct.unpack_from('<H',self.flat,8)[0]*16
        at=d.location('mainMap',0x3a)
        def remember(cpu,*_):
            self.cpu_state=cpu.context_save()
            self.stack=bytes(cpu.mem_read(STACK,65536))
        d.cpu.hook_add(UC_HOOK_CODE,remember,begin=at,end=at)

    def watch_computer(self, address, callback):
        hook=self.d.cpu.hook_add(UC_HOOK_CODE,callback,begin=address,end=address)
        self.computer_checks.callback(self.d.cpu.hook_del,hook)

    def finish_world(self,lib,s,armies,seed):
        pos=super().finish_world(lib,s,armies,seed)
        self.prefix=s.prefix
        self.army_set_bytes=ct.string_at(s.units,1798)
        self.strategy.compare(s.plans)
        if not lib.w2d_openScenarioSession(ct.byref(s),armies,ct.byref(pos),ct.byref(self.session)):
            # The console stops at a tutorial, CPU opening side or unsupported map boundary.
            assert not self.session.player
            return
        self.player=ct.cast(self.session.player,ct.POINTER(SavedPlayer)).contents
        if s.prefix==b'TUTORIA':
            self.tutorial=TutorialTrace(self)
            self.player.tutorial_page=self.tutorial.callback

    def configure_scenario(self,s,options,seed):
        super().configure_scenario(s,options,seed)
        # Let the next active side play locally, as selecting 'human 1' in Setup does.
        if s.prefix==b'ERYTHEA':
            for field,value in ((0xc2,2),(0xd2,int(self.computer_side))):
                buf=struct.pack('<H',value)
                self.d.cpu.mem_write(self.gs+field,buf)
                ct.memmove(ct.addressof(s.state.contents)+field,buf,2)

    def prepare_strategy(self, lib, scenario):
        assert lib.w2d_initializeScenarioStrategy(ct.byref(scenario),self.clock_seconds)

    def same(self):
        d,s,p=self.d,self.session,self.player
        state=bytearray(ct.string_at(p.state,12003))
        for i in range(s.game.n):
            state[0x157d+65*i:0x157d+65*(i+1)]=bytes(s.game.cities[i])
        for tag,original,actual in [('state',self.gs,state),('roads',self.road_ptr,ct.string_at(p.roads,17472)),
                                   ('visibility',STACK+0x7000,ct.string_at(p.visibility,17472)),
                                   ('tiles',self.tile_ptr,ct.string_at(s.map.tiles,34944)),
                                   ('armies',self.tile_ptr+34944,ct.string_at(s.map.armies,22000))]:
            observed=d.cpu.mem_read(original,len(actual))
            assert observed==actual,(tag,[(hex(i),a,b) for i,(a,b) in enumerate(zip(observed,actual)) if a!=b][:18])
        assert p.seed==struct.unpack('<I',d.cpu.mem_read(self.ds+d.word(d.location('rand',6)),4))[0]
        self.strategy.compare(p.plans)
        if self.tutorial: self.tutorial.compare()

    def resume_to_banner(self):
        d=self.d
        def near(name,base,offset):
            addr=d.location(base,offset)
            assert d.cpu.mem_read(addr,1)==b'\xe8'
            seg,off=d.entries[base]
            d.entries[name]=seg,off+offset+3+struct.unpack('<h',d.cpu.mem_read(addr+1,2))[0]
        near('incomingSide','mainMap',0x115)
        d.entries['humanStart']=far(d,'incomingSide',0x132 if self.edition=='2.2.5-demo' else 0x290)
        at=d.location('mainMap',0x3a)
        d.cpu.mem_write(at,self.flat[self.header+at:self.header+at+4])
        d.cpu.ctl_remove_cache(at,at+16)
        d.cpu.context_restore(self.cpu_state)
        d.cpu.mem_write(STACK,self.stack)
        d.cpu.mem_write(STACK+0x7000,bytes(d.cpu.mem_read(DATA,17472)))
        def pointer(label,delta,off,seg):
            d.cpu.mem_write(self.ds+d.word(d.location(label,delta)),struct.pack('<HH',off,seg))
        pointer('visibility',0x1820-0x180c,0x7000,STACK>>4)
        pointer('terrainCost',0x18,0,DATA>>4)
        d.cpu.mem_write(DATA,bytes(ct.sizeof(Frame)))
        d.cpu.mem_write(self.ds+d.word(d.location('clearStorePaths',6)),b'\1\0')
        for label,offsets in [
            ('mainMap',[0x5d,0x74,0x7e,0x83,0x86,0x96,0xae,0x11d]),
            ('humanStart',[0x653-0x43d,0x696-0x43d,0x69e-0x43d,0x6a3-0x43d,0x6cd-0x43d,0x702-0x43d]),
            ('setTerrain',[8])]:
            for delta in offsets:
                if self.return_to_human and label=='mainMap' and delta==0x5d:
                    from verify_computer_handoff import bind_main_page
                    bind_main_page(self)
                else: d.patch_call(label,delta,lambda *_:None)
        # Read the real human-start instructions up to banner painting.
        human=d.location('humanStart')
        assert d.cpu.mem_read(human+0x2d7,3)==bytes.fromhex('168d46')
        d.cpu.mem_write(human+0x2d7,bytes.fromhex('8b7ebe8b76c0c9cb'))
        banners=[]
        d.cpu.hook_add(UC_HOOK_CODE,lambda *_: banners.append(1),begin=human+0x2d7,end=human+0x2d7)
        d.cpu.emu_start(at,END,count=35000000)
        assert (d.cpu.reg_read(UC_X86_REG_CS),d.cpu.reg_read(UC_X86_REG_IP))==(END>>4,0)
        assert banners==[1],banners
        self.same()

    def offer(self):
        d,s,p=self.d,self.session,self.player
        seg=d.entries['humanStart'][0]
        d.entries['dismiss']=(seg,0x9b3)
        d.entries['heroDialog']=far(d,'dismiss',0xa36-0x9b3)
        hero=d.entries['heroDialog'][0]
        for name,off in [('nameHero',0x979),('acceptHero',0xe96),('declineHero',0xeca),('recruitHero',0x349)]:
            d.entries[name]=hero,off
        def file_size(cpu,*_):
            handle=struct.unpack('<H',d.args(2))[0]
            cpu.reg_write(UC_X86_REG_AX,len(self.handles[handle][0]))
        def alloc(cpu,*_):
            assert struct.unpack('<H',d.args(2))[0]<0x5000
            cpu.reg_write(UC_X86_REG_AX,0x1800)
            cpu.reg_write(UC_X86_REG_DX,STACK>>4)
        for name,off,fn in [('dismiss',0xa30-0x9b3,lambda *_:None),
                            ('nameHero',0x9f5-0x979,file_size),('nameHero',0x9fe-0x979,alloc),
                            ('nameHero',0xadf-0x979,lambda *_:None)]:
            d.patch_call(name,off,fn)
        # The original dialog has chosen and copied its hero's name and sex at this point.
        if self.tutorial:
            # Skip offer painting, then execute the tutorial checks after the last redraw.
            d.cpu.mem_write(d.location('heroDialog',0xafe-0xaeb),b'\xe9'+struct.pack('<h',0xe50-0xb01))
        else:
            d.cpu.mem_write(d.location('heroDialog',0xafe-0xaeb),bytes.fromhex('c9cb'))
        d.run('dismiss',0)
        self.name_addr=self.ds+d.word(d.location('nameHero',0xac5-0x979))
        self.sex_addr=self.ds+d.word(d.location('nameHero',0xa9a-0x979))
        hero_name=bytes(d.cpu.mem_read(self.name_addr,20)).split(b'\0')[0]
        assert hero_name
        assert self.lib.w2d_offerInstalledStartingHero(ct.byref(s),os.fsencode(self.install))
        assert (hero_name,d.cpu.mem_read(self.sex_addr,1)[0])==(p.name,p.female),(hero_name,d.cpu.mem_read(self.sex_addr,1),p.name,p.female)
        self.same()

    def answer(self,accept,rename=True):
        d,s=self.d,self.session
        if accept and rename and self.prefix==b'ERYTHEA':
            d.entries['renameHero']=(d.entries['heroDialog'][0],0xeef)
            assert d.entries['renameHero']==d.entries['setOfferedHeroName']
            for text in (b'',b'A'*19,b'Sir Test'):
                d.cpu.mem_write(STACK+0x2000,text+b'\0')
                d.run('renameHero',0x2000,STACK>>4)
                assert self.lib.w2d_setOfferedHeroName(ct.byref(s),text)
                assert bytes(d.cpu.mem_read(self.name_addr,20)).split(b'\0')[0]==self.player.name==text
            assert not self.lib.w2d_setOfferedHeroName(ct.byref(s),b'A'*20)
        for name,delta in [('acceptHero',0xe9e-0xe96),('acceptHero',0xeb8-0xe96)]:
            d.patch_call(name,delta,lambda *_:None)
        d.entries['firstPanel']=far(d,'dismiss',0xa96-0x9b3)
        # The city lookup and panel activation run. Painting the panel is external.
        for delta in [0x157,0x15d]:
            d.patch_call('firstPanel',delta,lambda *_:None)
        d.run('acceptHero' if accept else 'declineHero',instruction_limit=7000000)
        assert self.lib.w2d_answerStartingHero(ct.byref(s),int(accept))
        self.same()
        panel_addr=self.ds+d.word(d.location('firstPanel',0x2f))
        assert s.world.panel.city==d.word(panel_addr+6)

    def choose_second_production(self):
        d,s=self.d,self.session
        d.entries['panelEvent']=(d.entries['firstPanel'][0],0x249d)
        assert far(d,'panelEvent',0x25ca-0x249d)==d.entries['chooseCityProduction']
        def hit(cpu,*_):
            assert struct.unpack('<hh',d.args(4))==(260,142)
            cpu.reg_write(UC_X86_REG_AX,7)  # second production slot
        d.patch_call('panelEvent',0x2567-0x249d,hit)
        for offset in (0x5f,0x65,0x6a):
            d.patch_call('applyCityProduction',offset,lambda *_:None)
        event=bytearray(18)
        struct.pack_into('<h',event,0,11)
        struct.pack_into('<I',event,6,1)
        struct.pack_into('<hh',event,14,260,142)
        d.cpu.mem_write(STACK+0x6000,bytes(event))
        before=len(self.local_packets)
        assert d.run('panelEvent',0x6000,STACK>>4)[0]==0
        assert self.lib.w2d_cityProductionInput(ct.byref(s.p),11,7,1)==1
        assert self.local_packets[before:]==[(0x14,struct.pack('<h',47)+bytes(s.game.cities[47]))]
        assert s.world.panel.city==47 and bytes(s.game.cities[47])[44:46]==bytes((9,3))
        self.same()

    def play_order(self, destination=(85,8)):
        d,s=self.d,self.session
        from verify_local_battle import install_local_packets
        install_local_packets(self)
        entry(d,self.rows,'selectArmy',0x703,583)
        entry(d,self.rows,'setDestination',0xc3d,67)
        d.entries['applyDestination']=(d.entries['setDestination'][0],0x24c)
        d.entries['closePanel']=(d.entries['firstPanel'][0],0x1f9)
        d.run('closePanel')
        self.lib.w2d_tutorialPage(ct.byref(s),2,4)
        if self.tutorial:
            self.same()
            d.run('closePanel')
            self.lib.w2d_tutorialPage(ct.byref(s),2,4)
            self.same()
        # Use the same local command receivers as the independently tested saved-game route.
        for delta,target in [(0x84,'relocateSelectedArmies'),(0xa0,'finishArmyMoveTile')]:
            send,off=far(d,'dispatchArmyRouteSteps',delta)
            sg,ip=d.entries[target]
            d.cpu.mem_write(16*send+off,b'\xea'+struct.pack('<HH',ip,sg))
        for label,offsets in [('selectArmy',[0x8d0-0x703,0x8d5-0x703,0x936-0x703,0x93b-0x703]),
                              ('setDestination',[0x2c]),('orderSelectedArmy',[0x61,0x82,0xf2,0xf8,0xfd]),
                              ('dispatchArmyRouteSteps',[0x51]),('executeArmyRoute',[0x227]),
                              ('relocateSelectedArmies',[0x37,0x9a,0xc3,0xe0,0xea,0xfa,0x109])]:
            for delta in offsets:d.patch_call(label,delta,lambda cpu,*_:cpu.reg_write(UC_X86_REG_AX,0))
        d.patch_call('selectArmy',0x8f1-0x703,lambda cpu,*_:cpu.reg_write(UC_X86_REG_AX,0))
        d.cpu.mem_write(d.location('applyDestination',0x34d-0x24c),b'\x90'*5)
        idx=next(i for i in range(s.map.army_count) if s.map.armies[i].owner==s.world.side and s.map.armies[i].kind==28)
        expected=d.run('selectArmy',0x8880+22*idx,self.tile_ptr>>4)[0]
        actual=self.lib.w2d_selectSavedArmy(ct.byref(s),idx)
        assert expected==actual==1,(s.world.side,idx,expected,actual,self.player.dialog,bytes(s.map.armies[idx]).hex())
        if self.tutorial:
            self.tutorial.selected()
            self.same()
            assert d.run('selectArmy',0x8880+22*idx,self.tile_ptr>>4)[0]==self.lib.w2d_selectSavedArmy(ct.byref(s),idx)==1
            self.tutorial.selected()
        self.same()
        before=len(self.local_packets)
        received=len(self.army_receiver_calls)
        result=d.run('setDestination',*destination,instruction_limit=22000000)[0]
        assert result==self.lib.w2d_moveSavedArmy(ct.byref(s),*destination)
        if result==2:
            assert [code for code,_ in self.local_packets[before:] if code in (8,6)]==[8,6]
            assert self.army_receiver_calls[received:][-2:]==[8,6]
            selected=self.ds+d.word(d.location('relocateSelectedArmies',0x1b))
            assert not s.map.selected and d.cpu.mem_read(selected,4)==bytes(4)
            assert s.map.armies[idx].flags&0x40 and s.map.route.length==0
        if not self.tutorial: assert (s.map.armies[idx].position.x,s.map.armies[idx].position.y)==destination
        self.same()

    def end_turn(self):
        d,s=self.d,self.session
        entry(d,self.rows,'endTurn',0x2a49 if self.edition=='2.2.5-demo' else 0x2b14,304)
        for delta in [0x1f,0x32,0x6c]: d.patch_call('endTurn',delta,lambda *_:None)
        from verify_local_battle import install_local_packets
        install_local_packets(self)
        d.run('endTurn',instruction_limit=26000000)
        assert self.lib.w2d_endSavedTurn(ct.byref(s))==1
        self.same()
        assert s.world.side==1


def opening_library(path):
    lib=setup_library(path)
    S,session,seed=ct.POINTER(Scenario),ct.POINTER(SavedSession),ct.POINTER(ct.c_uint32)
    for n,types in [('openScenario',[ct.c_char_p,ct.c_char_p,S]),('freeScenario',[S]),('acceptScenarioSides',[S,BYTES]),
                    ('beginScenarioWorld',[S,BYTES,ct.c_size_t,seed,BYTES]),('completeScenarioWorld',[S,BYTES,ct.POINTER(Position),seed]),
                    ('readScenarioRoutes',[ct.c_char_p,S,BYTES]),('findNearestCityInRegion',[S,Point,ct.c_uint]),
                    ('chooseGarrisonProduction',[BYTES,ct.c_int,BYTES,ct.c_int]),('buildArmyMovementAttributes',[BYTES,BYTES]),
                    ('initializeScenarioStrategy',[S,ct.c_uint32]),('openScenarioSession',[S,BYTES,ct.POINTER(Position),session]),('offerInstalledStartingHero',[session,ct.c_char_p]),
                    ('answerStartingHero',[session,ct.c_int]),('setOfferedHeroName',[session,ct.c_char_p])]:
        getattr(lib,'w2d_'+n).argtypes=types
    lib.w2d_endSavedTurn.argtypes=[session]
    lib.w2d_selectSavedArmy.argtypes=[session,ct.c_int16]
    lib.w2d_moveSavedArmy.argtypes=[session,ct.c_int16,ct.c_int16]
    lib.w2d_tutorialPage.argtypes=[session,ct.c_int,U8]
    return lib


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('library',type=Path)
    p.add_argument('--research',type=Path,required=True)
    p.add_argument('--install',type=Path,required=True)
    p.add_argument('--edition',choices=EDITIONS)
    p.add_argument('--scenario',default='ERYTHEA')
    p.add_argument('--all',action='store_true',help='Check every scenario in the matching installation.')
    args=p.parse_args()
    if not __debug__: raise SystemExit('Enable Python assertions.')
    lib=opening_library(args.library)
    donor_dir=args.research/'references/local-builds/deluxe-dos-2.2.4-gog'
    donor=(donor_dir/'W2GEO.EXE').read_bytes()
    symbols={r['symbol']:r for r in read_rows(args.research/'decompilation/symbols/deluxe-dos-2.2.4-gog-W2GEO.tsv')}
    donor_start=int(symbols['_xInitDice']['static_image_file_offset'],16)
    donor_init=donor[donor_start:donor_start+31]
    for offset,symbol in [(11,'_time'),(23,'_srand')]:
        assert donor_init[offset]==0x9a
        assert struct.unpack_from('<HH',donor_init,offset+1)==(int(symbols[symbol]['offset'],16),0)
    for version in ([args.edition] if args.edition else EDITIONS):
        demo=version=='2.2.5-demo'
        install=args.research/'w2demo' if demo else args.install
        raw=(args.research/'references/local-builds'/EDITIONS[version]/'W2.EXE').read_bytes()
        index={r['ghidra_entry']:r for r in read_rows(args.research/'decompilation'/('deluxe-'+version)/'functions.tsv')}
        mapped=next(r for r in read_rows(HERE/'name-map.tsv') if r['edition']==version and r['name']=='w2d_xInitDice')
        at=int(index[mapped['address']]['input_file_offset'],16)
        assert [j for j in range(31) if raw[at+j]!=donor_init[j]]==[12,13,24,25]
        coverage=[r for r in read_rows(HERE/'combat-coverage.tsv') if r['edition']==version]
        assert sum('verify_first_turn.py' in r['comparison'] for r in coverage)==15
        assert sum('verify_tutorial.py' in r['comparison'] for r in coverage)==8
        assert sum('verify_local_battle.py' in r['comparison'] for r in coverage)==5
        assert sum('verify_computer_turn.py' in r['comparison'] for r in coverage)==4
        assert sum('verify_computer_hero.py' in r['comparison'] for r in coverage)==10
        assert sum('verify_computer_cities.py' in r['comparison'] for r in coverage)==7
        assert sum('verify_neutral_orders.py' in r['comparison'] for r in coverage)==11
        assert sum('verify_computer_handoff.py' in r['comparison'] for r in coverage)==12
        assert sum('verify_later_turn.py' in r['comparison'] for r in coverage)==94
        ranges=[r for r in coverage if any(name in r['comparison'] for name in
                ('verify_first_turn.py','verify_tutorial.py','verify_local_battle.py','verify_computer_turn.py','verify_strategic.py','verify_computer_hero.py','verify_computer_cities.py','verify_neutral_orders.py','verify_computer_handoff.py','verify_later_turn.py'))]
        for r in ranges:
            addr=int(r['original_file_offset'],16)
            assert addr==int(index[r['full_routine_entry']]['input_file_offset'],16)
            assert hashlib.sha256(raw[addr:addr+int(r['full_routine_bytes'])]).hexdigest()==r['full_routine_sha256']
        catalog=(install/('data/demoscen.dat' if demo else 'DATA/SCENARIO.ALL')).read_bytes()
        checked, guarded = [], []
        for i in range(len(catalog)//84):
            name=catalog[84*i+60:84*i+68].split(b'\0')[0].decode().upper()
            if not args.all and name!=args.scenario.upper(): continue
            fixtures=[(False,1,None),(True,1,None)]
            if name=='TUTORIA':
                verify_welcome(args.research,version,install,lib,i,catalog[84*i:84*i+84])
                fixtures=[(False,1,None),(True,1,((50,70),4,1)),(True,1,((54,58),5,0)),(True,1,((56,66),9,0))]
                fixtures.extend((True,1,((50,70),4,choice)) for choice in (2,3,4))
            if name=='ERYTHEA': fixtures.append((True,0x51f12345,None))
            for accepted,clock_seconds,tutorial_order in fixtures:
                o=Opening(args.research,version,install,lib,clock_seconds)
                assert o.compare_world(lib,i,catalog[84*i:84*i+84],0)
                if not o.session.player:
                    guarded.append(name)
                    break
                try:
                    o.resume_to_banner()
                    o.offer()
                    o.answer(accepted)
                    if accepted and o.prefix==b'ERYTHEA':
                        o.play_order()
                        o.end_turn()
                        o.offer()
                        o.answer(False)
                    if tutorial_order:
                        destination,last_page,choice=tutorial_order
                        o.play_order(destination)
                        assert o.tutorial.expected==[0,1,2,3,last_page]
                        if choice:
                            battle=LocalCombat(o)
                            if choice==1: battle.hero_helpers()
                            battle.tutorial_attack(choice)
                except Exception as exc: raise AssertionError((version,name,accepted)) from exc
                finally: lib.w2d_freeSavedCitySession(ct.byref(o.session))
            else:
                checked.append(name)
                if name=='ERYTHEA':
                    from verify_computer_turn import computer_opening
                    for clock,returning,cleared in ((1,False,False),(1,True,True),(1,True,False),(0x51f12345,True,False)):
                        o=Opening(args.research,version,install,lib,clock)
                        o.computer_side=True
                        o.return_to_human=returning
                        if cleared:
                            # Match the public scenario entry, which allocates a cleared army bank.
                            o.initial_army_bytes=lambda: bytes(22000)
                        assert o.compare_world(lib,i,catalog[84*i:84*i+84],0)
                        try:
                            o.resume_to_banner()
                            o.offer()
                            o.answer(True)
                            o.play_order()
                            computer_opening(o)
                            if returning:
                                o.offer()
                                if clock==1: assert o.player.name==b'Steve the Dwarf'
                                o.answer(True,rename=False)
                                o.choose_second_production()
                                assert o.session.map.armies[15].kind==28 and o.session.map.armies[15].owner==2
                                o.play_order((41,86))
                                if clock==1:
                                    from verify_later_turn import second_erythea_turn
                                    second_erythea_turn(o,cleared)
                            else:
                                from verify_computer_hero import direct_hero_checks
                                from verify_computer_cities import direct_city_checks
                                from verify_neutral_orders import direct_neutral_checks
                                direct_neutral_checks(o)
                                direct_city_checks(o)
                                direct_hero_checks(o)
                                o.strategy.compare_reset_inputs()
                        finally: lib.w2d_freeSavedCitySession(ct.byref(o.session))
                    print(version,'first-turn clocks, eighteenth-turn return to the Dwarves and alternate-roster ally rescue matched',flush=True)
        assert checked,(version,guarded)
        print(f'{version}: {len(checked)} first human starts with both hero decisions matched; '
              f'{len(guarded)} guarded scenarios {guarded}.',flush=True)


if __name__=='__main__': main()
