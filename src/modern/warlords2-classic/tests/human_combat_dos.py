"""Compare all four human conquest decisions and a lost attack on stock Classic Zekond."""
import argparse
import ctypes as ct
import hashlib
import struct
from pathlib import Path

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_CS, UC_X86_REG_IP, UC_X86_REG_SP
from combat_dos import CombatDOS
from computer_dos import Player, equal
from compare_dos import Point, STACK, VERSIONS
from new_world_dos import check
from overlay_dos import load_overlay


CHOICES = ("occupy","pillage","sack","raze")


class HumanDOS(CombatDOS):
    def prepare_human(self):
        self.entries["humanAttack"] = self.entries["battle"][0],0
        assert len(self.edges_from("humanAttack")) == 45
        # Leave the movement, roster, combat, quest, selection and capture dialog callers in place.
        for i in (0,2,3,4,5,6,7,8,10,11,16,17,18,19,21,22,23,25,26,27,28,29,30,31,32,34,35,39,41,42):
            self.omit("humanAttack",i)
        self.alias("openCapture","humanAttack",44)
        self.alias("capture","openCapture",1)
        self.alias("selectHuman","humanAttack",37)
        self.alias("checkQuest","humanAttack",40)
        load_overlay(self,self.binary,self.folder,"selectHuman",full_segment=True)
        for i in (5,6,8,9):
            self.omit("selectHuman",i)
        # The no-quest epilogue lies beyond the disassembler's first body range.
        for n in ("checkQuest","capture"):
            load_overlay(self,self.binary,self.folder,n,full_segment=True)
        self.raze_button = []
        def inspect_raze(cpu, pc, size, _):
            button, state = struct.unpack("<HH",cpu.mem_read(STACK*16+cpu.reg_read(UC_X86_REG_SP),4))
            assert button == (0x11f if self.version=="1.11" else 0x11c)
            self.raze_button.append(state)
        # Rendering, strings, controls and tutorial popup, preserving the four original value queries.
        for i in range(len(self.edges_from("capture"))):
            if i not in (20,21,24,26):
                self.omit("capture",i,inspect_raze if i==28 else None)
        seg = self.entries["capture"][0]
        offsets = (0x44b,0x4b8,0x36e,0x2af) if self.version == "1.11" else (0x3fe,0x46b,0x35e,0x29f)
        for name,ip in zip(CHOICES,offsets):
            self.entries[name] = seg,ip
        self.alias("closeMenu","occupy",1)
        self.load("closeMenu")
        for i in range(len(self.edges_from("closeMenu"))):
            self.omit("closeMenu",i)
        for name,indices in (("occupy",(0,3)), ("pillage",(2,)), ("sack",(2,)), ("raze",(0,1,2,4))):
            for i in indices:
                self.omit(name,i)
        self.alias("ruins","raze",3)
        self.load("ruins")
        self.alias("valuePillage","pillage",0)
        self.alias("valueSack","sack",0)
        self.menu_entries = 0
        pc=self.location("capture")
        def see_capture(cpu,address,size,data):
            self.menu_entries += 1
        self.cpu.hook_add(UC_HOOK_CODE,see_capture,begin=pc,end=pc)

    def after_opening(self,d,lib,r,startup,w,rng):
        combat=self.connect_combat(lib,r,rng)
        if self.rich and self.version=="1.11":
            r.write_word(0x114,0)
            combat.allow_raze=0
        self.prepare_human()
        a=r.armies[3]
        r.s.leader=ct.pointer(a)
        for i in range(8):
            r.s.armies[i]=ct.pointer(a) if i==0 else None
        pointer=struct.pack("<HH",self.pool_off+3*22,self.pool_seg)
        self.cpu.mem_write(self.leader,pointer)
        self.cpu.mem_write(self.slots,pointer+bytes(28))
        self.run("stackMovementMode",instruction_limit=10000000)
        lib.w2c_stackMovementMode(ct.byref(r.turn))
        assert self.run("moveStack",50,69,1,instruction_limit=12000000)==5
        assert lib.w2c_moveStack(ct.byref(r.world),Point(50,69),1)==5
        assert (r.world.encounter.x,r.world.encounter.y,a.position.x,a.position.y)==(50,69,51,68)
        r.check("approach to Zekond")
        won=self.seed==22
        try:
            self.run("humanAttack",50,69,instruction_limit=15000000)
        except Exception:
            print("Original position",hex(self.cpu.reg_read(UC_X86_REG_CS)+0x1000),hex(self.cpu.reg_read(UC_X86_REG_IP)),flush=True)
            raise
        assert lib.w2c_attackNeutralCity(ct.byref(r.turn))
        assert self.menu_entries == combat.capture_pending == combat.won == won
        assert (combat.army,combat.city)==(3,3)
        def snapshot(label):
            for i in range(r.n):
                offset=0x157d+65*i
                r.source[offset+20]=startup.defence[i]
                r.source[offset+21]=r.cities[i].owner
                r.source[offset+22:offset+26]=bytes(r.queues[i].units)
                r.source[offset+47]=w.region[i]
            identity=self.version,self.seed,self.action,label
            r.check(identity)
            equal(identity,"casualties",combat.losses,self.cpu.mem_read(self.map_data+0x1163,640))
            equal(identity,"diplomacy scores",r.turn.score,self.cpu.mem_read(self.map_data+0x10e3,16))
            equal(identity,"random",rng,self.cpu.mem_read(self.rng_state,4))
            equal(identity,"AI players",self.ai.player,self.cpu.mem_read(self.AI_SEG*16,ct.sizeof(self.ai.player)))
            assert r.turn.after_ai == self.word(self.after_ai)
            equal(identity,"map center",w.viewport,self.cpu.mem_read(self.map_data+0x17d,4))
            assert (r.s.viewport.x,r.s.viewport.y) == (self.word(self.map_data+0x177),self.word(self.map_data+0x175))
        snapshot("battle")
        if won:
            assert a.points==1
            assert self.raze_button == [1 if combat.allow_raze else 2]
            if not combat.allow_raze:
                assert not lib.w2c_finishConquest(ct.byref(r.turn),3,CHOICES.index("raze"))
                assert combat.capture_pending
            price=self.run("valuePillage",3)
            sack=self.run("valueSack",3)
            assert (lib.w2c_cityPillageValue(ct.byref(r.turn),3),lib.w2c_citySackValue(ct.byref(r.turn),3))==(price,sack)
            if self.rich:
                r.turn.gold[0]=29999
                r.write_word(0x185,29999)
            self.run(self.action,instruction_limit=12000000)
            assert lib.w2c_finishConquest(ct.byref(r.turn),3,CHOICES.index(self.action))
            snapshot("city decision")
        self.run("endTurn",instruction_limit=100000000)
        lib.w2c_endTurn(ct.byref(r.turn))
        assert r.turn.round==self.word(self.map_data+0x135)==2 and r.rules.current_side==self.word(self.side)==0
        snapshot("human handoff")
        print(f"{self.version} seed {self.seed}: {'Zekond '+self.action if won else 'defeat at Zekond'}, "
              f"treasury {r.turn.gold[0]}, round 2 human handoff matched.",flush=True)


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    for n in ("library","research","install"):
        parser.add_argument(n,type=Path)
    parser.add_argument("--edition",choices=VERSIONS,action="append")
    parser.add_argument("--action",choices=CHOICES+("defeat",),action="append")
    args=parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    lib=ct.CDLL(str(args.library.resolve()))
    for edition in args.edition or VERSIONS:
        folder,digest=VERSIONS[edition]
        binary=(args.research/"references/local-builds"/folder/"WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(binary).hexdigest()==digest
        for action in args.action or CHOICES+("defeat",):
            for rich in ((False,True) if action in ("pillage","sack") else (False,)):
                d=HumanDOS(binary,edition,args.research/"decompilation"/("classic-"+edition),args.install)
                d.seed,d.action,d.rich=1 if action=="defeat" else 22,action,rich
                check(d,lib,args.install/"TUTORIA/TUTORIA.SCN",(args.install/"TERRAIN0/ARMYTYPE.DAT").read_bytes(),
                      d.seed,0,d.before_order,d.after_opening)
