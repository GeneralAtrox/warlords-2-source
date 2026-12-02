"""Compare the ordinary route executor and selected-army order entry with all six DOS editions."""
import argparse
import ctypes as ct
import itertools
from pathlib import Path
import struct

from verify_armies import Army, Armies, ArmyMap, PA, configure_army
from verify_gameplay import CELLS, DATA, EDITIONS, Gameplay, I16, M, Move, PATH, Point, STACK, U8, configure, native_library


ORDER=ct.CFUNCTYPE(None,ct.c_void_p,ct.c_int,I16,I16,PA)


class Orders(ct.Structure):
    _fields_=[("map",ct.POINTER(ArmyMap)),("levels",ct.POINTER(I16)),("modes",ct.POINTER(I16)),
              ("priority",ct.POINTER(ct.c_int8)),("relations",ct.POINTER(U8)),("occupants",PA*8),
              ("count",I16),("points",I16),("affordable",I16),("bonus",I16),("status",I16),
              ("announce_ai",I16),("announce_all",I16),("encounter",Point),("missing",ct.c_int8),
              ("tail",U8),("context",ct.c_void_p),("event",ORDER)]


def configure_orders(lib):
    P=ct.POINTER(Orders)
    for key,(ret,args) in {"executeArmyRoute":(I16,[P,ct.POINTER(Move)]),
        "dispatchArmyRouteSteps":(None,[P,ct.POINTER(Move),I16]),
        "syncSelectedArmyGroup":(None,[P]),"orderSelectedArmy":(I16,[P,I16,I16,I16]),
        "collectArmiesAt":(PA,[P,I16,I16,ct.POINTER(I16)])}.items():
        fn=getattr(lib,"w2d_"+key);fn.argtypes,fn.restype=args,ret


class Controller(Armies):
    def __init__(self,dos,lib):
        super().__init__(dos)
        self.lib=lib
        word=lambda name,off:dos.word(dos.location(name,off))
        ds=self.ds
        gs=16*word("executeArmyRoute",0xe6)
        self.count=ds+word("executeArmyRoute",0x34)
        self.points=ds+word("executeArmyRoute",0x46)
        self.affordable=ds+word("executeArmyRoute",0x79)
        self.enc_x=ds+word("executeArmyRoute",0x2c2)
        self.enc_y=ds+word("executeArmyRoute",0x2c8)
        self.modes=gs+word("executeArmyRoute",0x12c)
        self.relations=gs+word("executeArmyRoute",0x14b)
        self.priority=gs+word("collectArmiesAt",0xda)
        self.occupants=ds+word("collectArmiesAt",0x2f)
        self.announce_ai=ds+word("dispatchArmyRouteSteps",0x35)
        self.announce_all=ds+word("dispatchArmyRouteSteps",0x3c)
        self.bonus=ds+word("setMoveData",0x57)
        self.status=ds+word("setMoveData",0x4d)
        def register(name,delta,kind,n,receiver=None):
            def handler(cpu,*unused):
                a=b=0;idx=None
                words=struct.unpack("<"+"H"*n,dos.args(n*2)) if n else ()
                if kind==0: a=I16(words[0]).value;idx=(words[1]+16*words[2]-self.armies)//22
                if kind in (1,2):a,b=map(lambda w:I16(w).value,words)
                if kind==3:idx=(words[0]+16*words[1]-self.armies)//22
                if kind in (4,6):a=I16(words[0]).value
                self.dos_commands.append((kind,a,b,idx))
            dos.patch_call(name,delta,handler)
            if receiver:
                where=dos.location(name,delta)
                off,seg=struct.unpack("<HH",dos.cpu.mem_read(where+1,4))
                rseg,roff=dos.entries[receiver]
                # Deliver the two movement commands synchronously to the original game receivers.
                dos.cpu.mem_write(off+16*seg,b"\xea"+struct.pack("<HH",roff,rseg))
        register("dispatchArmyRouteSteps",0x51,0,5)
        register("dispatchArmyRouteSteps",0x84,1,2,"relocateSelectedArmies")
        register("dispatchArmyRouteSteps",0xa0,2,2,"finishArmyMoveTile")
        register("orderSelectedArmy",0x82,3,2)
        register("executeArmyRoute",0x227,4,1)
        register("orderSelectedArmy",0x61,5,0)
        register("orderSelectedArmy",0xf2,6,1)
        register("orderSelectedArmy",0xf8,7,0)
        register("orderSelectedArmy",0xfd,8,0)

    def order_fixture(self,group,ai,layout,budget):
        m,small=self.fixture(group|28)
        o=Orders();o.map=ct.pointer(m)
        all_armies=(Army*13)()
        ct.memmove(all_armies,small,ct.sizeof(small))
        for i,r in enumerate(all_armies):
            if i>=len(small):r.position=Point(5,3);r.kind=i%4;r.owner=i%4;r.points=23
        m.armies=all_armies;m.army_count=len(all_armies)
        m.selected=ct.pointer(all_armies[1])
        for i,n in enumerate((0,1,2,3,None,6,None,None)):
            m.group[i]=ct.pointer(all_armies[n]) if n is not None else None
        all_armies[1].points=budget
        for i in (0,2,3,6):all_armies[i].points=budget+i-2
        f=m.finder.contents
        f.world.computer=ai;f.world.city_count=0;f.world.hidden=0;f.ready=1;f.world.side=3
        f.table.costs=self.costs
        self.write(self.dos.ready,1);self.write(self.latch,0);self.write(self.count_at,0)
        self.write(self.random,0);self.write(self.phase,0);self.write(self.random+2,0)
        self.write(self.army_count,len(all_armies))
        o.levels=(I16*8)(0,0,0,ai,0,0,0,0)
        o.modes=(I16*8)(0,0,0,2,0,0,0,0)
        o.priority=(ct.c_int8*261)(*((7*i+3)%127 for i in range(261)))
        o.relations=(U8*72)()
        o.count,o.points,o.affordable=(5 if group else 1),budget,27
        o.bonus,o.status=0,1
        o.announce_ai,o.announce_all=1,int(layout==3)
        o.encounter=Point(-8,-7);o.tail=41
        o.missing=-1
        self.dos.cpu.mem_write(self.ruins-31+24,b"\xff")
        move=Move(Point(10,12),Point(17,12),0,1)
        move.path[:]=[2]*7+[255]*193
        f.frame.contents.terrain[:]=[17]*CELLS
        for x in range(10,18):m.tiles[2*(12*112+x)+1]=15
        target=2*(12*112+14)
        if layout in (1,8):m.tiles[target]=10;m.tiles[target+1]=2
        if layout==2:
            for r in all_armies[5:]:r.position=Point(13,12)
        if layout in (3,4,5):
            m.tiles[target+1]=0x12
            if layout!=4:o.relations[3*8+2]=1
            if layout==5:m.tiles[target+1]=0x13
        if layout==6:
            m.tiles[target]=11;m.tiles[target+1]=2
            m.ruins[0].position=Point(14,12)
            self.dos.cpu.mem_write(self.ruins,bytes(m.ruins[0].position))
        if layout==7:
            f.frame.contents.terrain[14*156+12]=9
            o.bonus=move.bonus=32
        if layout==8:move.to=Point(-1,12)
        if layout==9:
            move.path[:]=[2]*100+[255]*100;move.to=Point(110,12)
        if layout==10:
            move.path[:]=[255]*200
        if layout==11:
            for r in all_armies[5:]:r.position=Point(17,12)
        if layout==12:
            move.path[:]=[8,0,7,6,255]+[255]*195
        if layout==13:
            all_armies[2].owner=-1
        self.write(self.count,o.count);self.write(self.points,o.points);self.write(self.affordable,o.affordable)
        self.write(self.bonus,o.bonus);self.write(self.status,o.status)
        self.write(self.enc_x,o.encounter.x);self.write(self.enc_y,o.encounter.y)
        self.dos.cpu.mem_write(self.announce_ai,bytes([o.announce_ai]))
        self.dos.cpu.mem_write(self.announce_all,bytes([o.announce_all]))
        self.dos.cpu.mem_write(self.level_at,ct.string_at(o.levels,16))
        self.dos.cpu.mem_write(self.modes,ct.string_at(o.modes,16))
        self.dos.cpu.mem_write(self.relations,ct.string_at(o.relations,72))
        # The diplomacy table borders the city-count word. Only its first 64 bytes are owned.
        self.write(self.count_at,0)
        self.dos.cpu.mem_write(self.priority,ct.string_at(o.priority,261))
        self.dos.cpu.mem_write(self.occupants,bytes(32))
        self.dos.cpu.mem_write(self.preview,bytes(m.route.points))
        self.dos.cpu.mem_write(self.endpoint,bytes(m.route.end))
        self.write(self.length,m.route.length)
        self.sync(m,all_armies)
        self.dos.write_move(move)
        self.dos.cpu.mem_write(STACK+0xfde6,bytes([o.tail]))
        self.dos_commands,self.c_commands=[],[]
        def record(context,kind,a,b,army):
            idx=(ct.addressof(army.contents)-ct.addressof(all_armies))//22 if army else None
            self.c_commands.append((kind,a,b,idx))
            if kind==1:self.lib.w2d_relocateSelectedArmies(ct.byref(m),a,b)
            if kind==2:self.lib.w2d_finishArmyMoveTile(ct.byref(m),a,b)
        o.event=ORDER(record)
        return o,m,move,all_armies

    def compare_order(self,o,m,all_armies):
        self.compare(m,all_armies)
        assert self.dos_commands==self.c_commands,(self.dos_commands,self.c_commands)
        assert self.dos.word(self.points)==o.points and self.dos.word(self.affordable)==o.affordable
        assert (I16(self.dos.word(self.enc_x)).value,I16(self.dos.word(self.enc_y)).value)==(o.encounter.x,o.encounter.y)
        assert bytes(self.dos.cpu.mem_read(self.relations,64))==ct.string_at(o.relations,64)
        assert bytes(m.route.points)==self.dos.cpu.mem_read(self.preview,800)
        assert bytes(m.route.end)==self.dos.cpu.mem_read(self.endpoint,4)
        assert self.dos.word(self.length)==m.route.length
        for i,r in enumerate(o.occupants):
            idx=(ct.addressof(r.contents)-ct.addressof(all_armies))//22 if r else None
            assert self.dos.cpu.mem_read(self.occupants+4*i,4)==(self.ptr(idx) if r else bytes(4))
        assert bytes(m.finder.contents.frame.contents)==self.dos.cpu.mem_read(DATA,ct.sizeof(m.finder.contents.frame.contents))


def cases(machine,lib):
    counts=[0,0,0]
    for group,ai,layout,budget in itertools.product((0,1),(0,1),range(14),(0,1,4,12,105)):
        o,m,move,armies=machine.order_fixture(group,ai,layout,budget)
        try:
            ax,_=machine.dos.run("executeArmyRoute",*M,instruction_limit=4000000)
            result=lib.w2d_executeArmyRoute(ct.byref(o),ct.byref(move))
            assert ax==result,(ax,result)
            machine.compare_order(o,m,armies)
        except AssertionError as e:raise AssertionError(("execute",group,ai,layout,budget,e.args)) from e
        counts[0]+=1
    for group,layout,quiet in itertools.product((0,1),(0,1,2,3,4,6,7,8,11,13),(0,1)):
        o,m,move,armies=machine.order_fixture(group,0,layout,12)
        try:
            ax,_=machine.dos.run("orderSelectedArmy",move.to.x,move.to.y,quiet,instruction_limit=8000000)
            result=lib.w2d_orderSelectedArmy(ct.byref(o),move.to.x,move.to.y,quiet)
            assert ax==result,(ax,result)
            machine.compare_order(o,m,armies)
        except AssertionError as e:raise AssertionError(("order",group,layout,quiet,e.args)) from e
        counts[1]+=1
    for size,location in itertools.product(range(14),((10,12),(40,50))):
        o,m,move,armies=machine.order_fixture(0,0,2,12)
        for i,a in enumerate(armies):
            a.position=Point(10,12) if i<size else Point(40,50)
            a.owner=(15,0,1,2)[i%4];a.kind=(i*7)%29
        machine.sync(m,armies)
        ax,dx=machine.dos.run("collectArmiesAt",*location,0x600,STACK>>4)
        count=I16();out=lib.w2d_collectArmiesAt(ct.byref(o),*location,ct.byref(count))
        idx=(ct.addressof(out.contents)-ct.addressof(armies))//22 if out else None
        assert struct.pack("<HH",ax,dx)==(machine.ptr(idx) if out else bytes(4))
        assert machine.dos.word(STACK+0x600)==count.value
        machine.compare_order(o,m,armies)
        counts[2]+=1
    # Exercise empty orders, rejected border steps, and explicit group notifications
    # independently of encounter decisions in the caller.
    counts.append(0)
    for group,steps in itertools.product((0,1),(-1,0,1,3)):
        o,m,move,armies=machine.order_fixture(group,1,13,12)
        move.start=Point(0,0)
        move.path[:3]=[6,0,2]
        machine.dos.write_move(move)
        machine.dos.run("dispatchArmyRouteSteps",*M,steps)
        lib.w2d_dispatchArmyRouteSteps(ct.byref(o),ct.byref(move),steps)
        machine.dos.run("syncSelectedArmyGroup")
        lib.w2d_syncSelectedArmyGroup(ct.byref(o))
        machine.compare_order(o,m,armies)
        counts[3]+=1
    return counts


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("library",type=Path);parser.add_argument("--research",type=Path,required=True)
    args=parser.parse_args()
    if not __debug__:raise SystemExit("Run Python without -O to enable the comparisons.")
    lib=native_library(args.library);configure(lib);configure_army(lib);configure_orders(lib)
    for version in EDITIONS:
        dos=Gameplay(args.research,version);dos.setup()
        n=cases(Controller(dos,lib),lib)
        print(f"{version}: {n[0]} budgets/encounters, {n[1]} complete orders, {n[2]} occupancy and {n[3]} direct dispatch cases passed.",flush=True)
