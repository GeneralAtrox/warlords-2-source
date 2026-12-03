"""Run real Deluxe army selection and orders on an independently distributed tournament save."""
import argparse
import ctypes as ct
import hashlib
from pathlib import Path
import struct

from unicorn.x86_const import UC_X86_REG_AX
from verify_armies import Ruin, configure_army
from verify_gameplay import DATA, EDITIONS, Gameplay, I16, Finder, Frame, STACK, configure
from verify_orders import Controller, Orders, configure_orders
from verify_originals import read_rows
from verify_local_battle import LocalCombat, install_local_packets
from verify_assaults import Bonuses
from verify_combat import Battle
from verify_production import SavedSession, far, setup_library


class SavedPlayer(ct.Structure):
    _fields_=[("state",ct.c_void_p),("roads",ct.c_void_p),("visibility",ct.c_void_p),
              ("ruins",Ruin*40),("attributes",(ct.c_uint8*6)*29),("transport",ct.c_uint8*29),
              ("modes",I16*8),("orders",Orders),("finder",Finder),("seed",ct.c_uint32),
              ("ready",ct.c_int),("dialog",ct.c_int),
              ('hero_move',ct.c_uint8),('hero_strength',ct.c_uint8),('female',ct.c_uint8),('city',I16),('name',ct.c_char*20),
              ('tutorial_page',ct.CFUNCTYPE(None,ct.c_void_p,ct.c_int)),('tutorial_context',ct.c_void_p),
              ('battle_units',Bonuses*29),('production_costs',I16*29),('last_battle',Battle),('seen_city_victory',ct.c_int),('plans',ct.c_void_p),('postures',I16*8),('computer_heroes',I16*32),('cursor',I16*2),('city_routes',ct.c_uint8*1200),('unit_movement',ct.c_uint8*29),('unit_strength',ct.c_uint8*29),('income_exceeds_upkeep',ct.c_int),
              ('unit_training_turns',I16*29),('unit_production_upkeep',I16*29),('income_balance',I16),
              ('mission_scratch_context',ct.c_void_p),('mission_slot_one_scratch',ct.c_void_p),('hero_offer_price',I16)]


def entry(d, rows, name, off, size):
    row, = [r for r in rows if r["ghidra_entry"].endswith(f":{off:04x}")
            and int(r["body_bytes"]) == size]
    seg, addr = (int(x, 16) for x in row["ghidra_entry"].split(":"))
    d.entries[name] = (seg - 4096, addr)


class PlayerOracle:
    def __init__(self, lib, root, edition, save, armyset):
        self.lib, self.s = lib, SavedSession()
        assert lib.w2d_openSavedCitySession(bytes(save), ct.byref(self.s))
        assert lib.w2d_loadArmySet(ct.byref(self.s), bytes(armyset))
        self.player=ct.cast(self.s.player,ct.POINTER(SavedPlayer)).contents
        d = self.d = Gameplay(root, edition)
        d.setup()
        costs = bytes(d.cpu.mem_read(d.cost_table, 24))
        self.c = c = Controller(d, lib)
        self.seed=c.ds+d.word(d.location("rand",6))
        assert struct.unpack("<I",d.cpu.mem_read(self.seed,4))[0]==self.player.seed==1
        gs = c.side_at - 0x110
        payload = save.read_bytes()
        self.gs = gs
        state = payload[86:12089]
        d.cpu.mem_write(gs, state)
        d.cpu.mem_write(d.map_base, payload[12089:69033])
        d.cpu.mem_write(c.flags_at, payload[69033:86505])
        d.cpu.mem_write(d.cost_table, costs)
        # CPU execution starts after DOS has mapped the movement workspace.
        d.cpu.mem_write(DATA, bytes(ct.sizeof(Frame)))
        for addr, val in [(d.ready,1),(c.random+2,20),(c.latch,0),(c.phase,0),(c.old_player,-1)]:
            c.write(addr, val)
        c.events = []
        c.draw = 0
        c.dos_commands = []
        c.write(c.display, 0)
        self.ds = c.ds
        body = self.army_set_bytes = armyset.read_bytes()
        rows = read_rows(root / "decompilation" / ("deluxe-"+edition) / "functions.tsv")
        self.rows,self.payload,self.edition=rows,payload,edition
        raw=(root/"references/local-builds"/EDITIONS[edition]/"W2.EXE").read_bytes()
        by_address={row["ghidra_entry"]:row for row in rows}
        for row in read_rows(Path(__file__).with_name("combat-coverage.tsv")):
            if row["edition"]!=edition or "verify_player.py" not in row["comparison"]:continue
            start=int(row["original_file_offset"],16);size=int(row["full_routine_bytes"])
            assert start==int(by_address[row["full_routine_entry"]]["input_file_offset"],16)
            assert hashlib.sha256(raw[start:start+size]).hexdigest()==row["full_routine_sha256"]
        entry(d, rows, "selectPlayerArmy", 0x703, 583)
        entry(d, rows, "groupMovement", 0x61f, 1090)
        entry(d, rows, "playerDestination", 0xc3d, 67)
        d.entries["applyDestination"] = (d.entries["playerDestination"][0], 0x24c)
        # Original per-type initialization, including the game's own record lookup and copies.
        raw_entries=[int(r["ghidra_entry"][:4],16)-4096 for r in rows
                     if r["ghidra_entry"].endswith(":0000") and int(r["body_bytes"])==106]
        attr_seg,=[seg for seg in raw_entries if bytes(d.cpu.mem_read(16*seg+0x10,4))==b"\x56\x9a\xc0\x15"]
        d.entries["armyMovementAttributes"]=(attr_seg,0)
        assert d.entries["buildArmyMovementAttributes"]==(attr_seg,0)
        d.entries["unitLookup"] = far(d,"armyMovementAttributes",0x11)
        d.cpu.mem_write(STACK+0x4000,body)
        d.cpu.mem_write(c.ds+d.word(d.location("unitLookup",0x13)),struct.pack("<HH",0x4000,STACK>>4))
        d.patch_call("unitLookup",5,lambda *_:None)
        d.patch_call("unitLookup",0x46,lambda *_:None)
        d.run("armyMovementAttributes")
        attributes=ct.create_string_buffer(174)
        assert lib.w2d_buildArmyMovementAttributes(body,attributes)
        assert attributes.raw==d.cpu.mem_read(c.transport,174)
        for i in range(29):
            r = body[62*i:62*(i+1)]
            idx = struct.unpack_from("<H",r)[0]
            assert d.cpu.mem_read(c.transport + idx*6,6)==bytes(r[k] for k in (54,56,58,60,48,52))
        code=bytes(d.cpu.mem_read(d.location("groupMovement"),1092))
        marker=b"\x9a\x99\x09"
        assert code.count(marker)==1
        assert d.entries["countHeroFlightItems"]==far(d,"groupMovement",code.index(marker))
        for i in range(self.s.map.army_count):
            if self.s.map.armies[i].kind==28:
                original,_=d.run("countHeroFlightItems",*struct.unpack("<HH",c.ptr(i)))
                assert original==lib.w2d_countHeroFlightItems(state,i)
        # Text entry omits map/status painting and remote command delivery. Movement commands
        # are delivered to the real relocation/arrival receivers by Controller.
        install_local_packets(self)
        def none(*_): pass
        def false(cpu, *_): cpu.reg_write(UC_X86_REG_AX,0)
        for offset in (0x8d0,0x8d5,0x936,0x93b):
            d.patch_call("selectPlayerArmy", offset-0x703, none)
        d.patch_call("selectPlayerArmy",0x8f1-0x703,false)
        d.patch_call("playerDestination",0x2c,none)
        at=d.location("applyDestination",0x34d-0x24c)
        assert d.cpu.mem_read(at,1)==b"\x9a"
        d.cpu.mem_write(at,b"\x90"*5)  # the camera call site is also used by the route-view harness
        d.run("setTerrain",self.s.world.side,1,instruction_limit=9000000)
        assert bytes(self.s.map.finder.contents.frame.contents)==d.cpu.mem_read(DATA,ct.sizeof(Frame))

    def compare(self):
        d,c,s = self.d,self.c,self.s
        assert ct.string_at(s.map.tiles,34944)==d.cpu.mem_read(d.map_base,34944)
        armies = ct.string_at(s.map.armies,22000)
        original = bytes(d.cpu.mem_read(c.armies,22000))
        assert armies==original,[(i//22,i%22,armies[i],original[i]) for i in range(22000)
                                if armies[i]!=original[i]][:12]
        assert s.map.group_mode == d.cpu.mem_read(c.group_mode,1)[0]
        for idx,ptr in enumerate([s.map.selected, *s.map.group]):
            expected = c.ptr((ct.addressof(ptr.contents)-ct.addressof(s.map.armies.contents))//22) if ptr else bytes(4)
            assert expected==d.cpu.mem_read(c.selected if idx==0 else c.group+4*(idx-1),4)
        assert bytes(s.map.finder.contents.frame.contents)==d.cpu.mem_read(DATA,ct.sizeof(Frame))
        assert (s.map.route.length,s.map.route.index)==(d.word(c.length),d.word(c.index))
        assert bytes(s.map.route.points)==d.cpu.mem_read(c.preview,800)
        if s.map.selected:
            orders=self.player.orders
            for value,addr in [(orders.count,c.count),(orders.points,c.points),(orders.status,c.status),
                               (orders.bonus,c.bonus),(orders.affordable,c.affordable)]:
                assert value==I16(d.word(addr)).value

    def select(self,idx):
        d,c,s=self.d,self.c,self.s
        result,_=d.run("selectPlayerArmy",*struct.unpack("<HH",c.ptr(idx)),instruction_limit=22000000)
        assert result==self.lib.w2d_selectSavedArmy(ct.byref(s),idx)==1
        self.compare()

    def order(self, idx, x, y):
        d,s=self.d,self.s
        self.select(idx)
        result,_=d.run("playerDestination",x,y,instruction_limit=24000000)
        assert result==self.lib.w2d_moveSavedArmy(ct.byref(s),x,y)
        try: self.compare()
        except AssertionError as err: raise AssertionError((idx,x,y,result,err)) from err
        return result

    def end_turn(self):
        d,c,s = self.d,self.c,self.s
        off=0x2a49 if self.edition=="2.2.5-demo" else 0x2b14
        entry(d,self.rows,"endHumanTurn",off,304)
        def near(name,delta):
            at=d.location(name,delta)
            assert bytes(d.cpu.mem_read(at,1))==b"\xe8"
            return d.entries[name][0], d.entries[name][1]+delta+3+struct.unpack("<h",d.cpu.mem_read(at+1,2))[0]
        d.entries["scheduleSide"]=near("endHumanTurn",0xca)
        d.entries["incomingSide"]=near("endHumanTurn",0x129)
        demo=self.edition=="2.2.5-demo"
        d.entries["humanStart"]=far(d,"incomingSide",0x132 if demo else 0x290)
        human=d.location("humanStart")
        # Demo and 2.2.6 add five bytes below this common portion of the human-turn display.
        d.entries["readVisibility"]=far(d,"humanStart",0x5f9-0x43d)
        d.cpu.mem_write(c.ds+d.word(d.location("readVisibility",0x14)),struct.pack("<HH",0x7000,STACK>>4))
        d.cpu.mem_write(STACK+0x7000,self.payload[86505:103977])
        d.cpu.mem_write(c.ds+d.word(d.location("endHumanTurn",0x2c)),b"\x01")
        def noop(cpu,*_):pass
        # Renderer, local UI input, history-file writer and transient UI message buffer.
        # The end/schedule, visibility, readying armies, finances and main-map data run in DOS.
        for name,ds in [
            ("endHumanTurn",[0x1f,0x32,0x6c]),
            ("scheduleSide",[0x1a,0xa1 if demo else 0x60]),
            ("humanStart",[0x653-0x43d,0x696-0x43d,0x69e-0x43d,0x6a3-0x43d,0x6cd-0x43d,0x702-0x43d]),
        ]:
            for delta in ds:d.patch_call(name,delta,noop)
        # Return from the human-start entry at its first start-of-turn dialog drawing block.
        assert d.cpu.mem_read(human+0x2d7,3)==bytes.fromhex("168d46")
        d.cpu.mem_write(human+0x2d7,bytes.fromhex("8b7ebe8b76c0c9cb"))
        install_local_packets(self)
        d.run("endHumanTurn",instruction_limit=28000000)
        assert self.lib.w2d_endSavedTurn(ct.byref(s))==1
        self.compare_saved_state()
        assert self.player.seed==struct.unpack("<I",d.cpu.mem_read(self.seed,4))[0]
        return s.turn,s.world.side,s.game.gold[s.world.side]

    def compare_saved_state(self):
        d,c,s=self.d,self.c,self.s
        assert s.world.side==d.word(self.gs+0x110) and s.turn==d.word(self.gs+0x135)
        native=ct.cast(s.player,ct.POINTER(ct.c_void_p))
        g=bytearray(ct.string_at(native[0],12003))
        for i in range(s.game.n):
            g[0x157d+65*i:0x157d+65*(i+1)] = bytes(s.game.cities[i])
        original=bytes(d.cpu.mem_read(self.gs,12003))
        assert bytes(g)==original,[(hex(i),a,b) for i,(a,b) in enumerate(zip(g,original)) if a!=b][:50]
        assert ct.string_at(native[1],17472)==d.cpu.mem_read(c.flags_at,17472)
        assert ct.string_at(native[2],17472)==d.cpu.mem_read(STACK+0x7000,17472)
        self.compare()

    def begin_turn(self):
        d=self.d
        d.entries["dismissTurnDialog"]=(d.entries["humanStart"][0],0x9b3)
        d.patch_call("dismissTurnDialog",0x9c,lambda *_:None)  # select the main map toolbar
        d.run("dismissTurnDialog",0,instruction_limit=5000000)
        assert self.lib.w2d_beginSavedTurn(ct.byref(self.s))==1
        self.compare_saved_state()
        assert self.player.seed==struct.unpack("<I",d.cpu.mem_read(self.seed,4))[0]


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("library",type=Path);p.add_argument("--research",required=True,type=Path)
    p.add_argument("--army-set",required=True,type=Path)
    args=p.parse_args()
    if not __debug__:raise SystemExit("Enable Python assertions.")
    lib=setup_library(args.library);configure(lib);configure_army(lib);configure_orders(lib)
    S=ct.POINTER(SavedSession)
    lib.w2d_loadArmySet.argtypes=[S,ct.c_char_p];lib.w2d_selectSavedArmy.argtypes=[S,I16]
    lib.w2d_moveSavedArmy.argtypes=[S,I16,I16];lib.w2d_moveSavedArmy.restype=I16
    lib.w2d_endSavedTurn.argtypes=[S]
    lib.w2d_beginSavedTurn.argtypes=[S]
    lib.w2d_buildArmyMovementAttributes.argtypes=[ct.c_void_p,ct.c_void_p]
    lib.w2d_countHeroFlightItems.argtypes=[ct.c_void_p,I16]
    save=args.research/"references/tournament/A19T21S1.SAV"
    assert hashlib.sha256(save.read_bytes()).hexdigest()=="434e82c2cf2e7ddc6015f611883fa34c92636b5570705e1dbbda53045e463677"
    assert hashlib.sha256(args.army_set.read_bytes()).hexdigest()=="724160028ba855bfcb35fa74617ba55249ea6c9dcc9df7bbd1c38b6bfcb3973c"
    for ed in EDITIONS:
        o=PlayerOracle(lib,args.research,ed,save,args.army_set)
        try:
            print(ed,[o.order(*args) for args in [(12,48,110),(3,56,90),(15,37,83),(1,55,78),(30,28,24)]],flush=True)
            print(ed,"next turn",o.end_turn(),flush=True)
            o.begin_turn()
            print(ed,"incoming hero order",o.order(25,40,69),flush=True)
        finally:lib.w2d_freeSavedCitySession(ct.byref(o.s))
        o=PlayerOracle(lib,args.research,ed,save,args.army_set)
        try:
            selected=0
            for i in range(o.s.map.army_count):
                a=o.s.map.armies[i]
                if a.owner==o.s.world.side and a.position.y>=0:
                    o.select(i)
                    selected+=1
            print(ed,selected,"saved-side army selections matched",flush=True)
        finally:lib.w2d_freeSavedCitySession(ct.byref(o.s))
        for seed in (None,34):
            o=PlayerOracle(lib,args.research,ed,save,args.army_set)
            try:
                o.end_turn()
                o.begin_turn()
                assert o.order(14,55,79)==3
                assert (o.s.map.selected.contents.position.x,o.s.map.selected.contents.position.y)==(55,78)
                battle=LocalCombat(o)
                lost=battle.field_attack(seed)
                if seed==34:
                    battle.statistics_cases()
                    battle.strategic_statistics_cases()
                print(ed,'tournament field '+('victory' if seed else 'defeat'),lost,'casualties matched',flush=True)
            finally: lib.w2d_freeSavedCitySession(ct.byref(o.s))

if __name__=="__main__":main()
