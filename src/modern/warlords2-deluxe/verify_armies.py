"""Compare selected-army coordinates, occupancy, embarkation and route preview with Deluxe DOS."""
import argparse
import ctypes as ct
import itertools
from pathlib import Path
import struct

from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DS
from verify_gameplay import CELLS, EDITIONS, Finder, Frame, Gameplay, I16, Point, STACK, Table, U8, U16, configure, native_library
from verify_legality import WorldOracle


class Army(ct.Structure):
    _fields_ = [("position",Point),("kind",ct.c_int8),("owner",ct.c_int8),("byte6",U8),("points",ct.c_int8),
                ("bytes8",U8*4),("flags",U16),("bytes14",U8*4),("order",Point)]


class Ruin(ct.Structure):
    _fields_=[("position",Point),("kind",ct.c_int8)]


class Preview(ct.Structure):
    _fields_=[("points",Point*200),("end",Point),("length",I16),("index",I16)]


PA=ct.POINTER(Army)
VISIT=ct.CFUNCTYPE(I16,ct.c_void_p,ct.c_int,I16,I16,I16)


class ArmyMap(ct.Structure):
    _fields_=[("finder",ct.POINTER(Finder)),("tiles",ct.POINTER(U8)),("armies",PA),("selected",PA),
              ("group",PA*8),("ruins",ct.POINTER(Ruin)),("types",ct.POINTER(U8)),("army_count",I16),
              ("ruin_count",I16),("group_mode",I16),("update",I16),("change",I16),("route",Preview),
              ("context",ct.c_void_p),("visit",VISIT)]


def configure_army(lib):
    P=ct.POINTER(ArmyMap)
    for key, (result,parameters) in {
        "buildArmyRoutePreview":(None,[ct.POINTER(Preview),Point,ct.POINTER(U8)]),
        "getRuinAt":(I16,[ct.POINTER(Ruin),I16,I16,I16]), "clearVacatedArmyTile":(PA,[P,I16,I16]),
        "relocateSelectedArmies":(None,[P,I16,I16]), "finishArmyMoveTile":(None,[P,I16,I16]),
        "canUseLastArmyMove":(I16,[P,I16])}.items():
        fn=getattr(lib,"w2d_"+key);fn.restype,fn.argtypes=result,parameters


class Armies(WorldOracle):
    def __init__(self,dos):
        super().__init__(dos)
        self.ds=dos.cpu.reg_read(UC_X86_REG_DS)*16
        word=lambda who,off:dos.word(dos.location(who,off))
        self.selected=self.ds+word("relocateSelectedArmies",0x1b)
        self.group=self.ds+word("relocateSelectedArmies",0x53)
        self.group_mode=self.ds+word("relocateSelectedArmies",0x3f)
        self.display=self.ds+word("relocateSelectedArmies",0x30)
        self.change=self.ds+word("finishArmyMoveTile",0xad)
        self.transport=self.ds+word("finishArmyMoveTile",0x104)
        self.armies=dos.map_base+word("clearVacatedArmyTile",0x34)
        gs=word("clearVacatedArmyTile",0x1c)*16
        self.army_count=gs+word("clearVacatedArmyTile",0x23)
        self.ruins=gs+word("getRuinAt",0x14)
        self.ruin_count=self.ruins-2
        self.preview=self.ds+word("buildArmyRoutePreview",0x39)
        self.endpoint=self.ds+word("buildArmyRoutePreview",0x62)
        self.length=self.ds+word("buildArmyRoutePreview",0x5e)
        self.index=self.ds+word("buildArmyRoutePreview",0x58)
        for kind,off,argc in ((0,0x37,1),(1,0x9a,2),(2,0xc3,2),(3,0xe0,3),
                               (4,0xea,2),(5,0xfa,3),(6,0x109,0)):
            def service(cpu,*unused,k=kind,n=argc):
                args=tuple(struct.unpack("<"+"h"*n,dos.args(2*n))) if n else ()
                self.events.append((k,*(args if n>=2 else (0,0)),*(args if n==1 else (() if n==3 else (0,)))))
                if k in (2,4):cpu.reg_write(UC_X86_REG_AX,(self.draw>>(k//2-1))&1)
            dos.patch_call("relocateSelectedArmies",off,service)

    def ptr(self,army_id):
        return struct.pack("<HH",self.armies-self.dos.map_base+army_id*22,self.dos.map_base>>4)

    def fixture(self,options=0,x=10,y=12):
        m,f,frame=ArmyMap(),Finder(),Frame()
        self.frame=frame
        f.frame=ct.pointer(frame)
        flags=(U8*CELLS)()
        tiles=(U8*(2*CELLS))()
        classes=(ct.c_int8*256)(*(i%12 for i in range(256)))
        f.table=Table(tiles,classes,None);f.world.flags=flags
        f.world.side=3; f.world.computer=int(bool(options&4))
        m.finder,m.tiles=ct.pointer(f),tiles
        a=(Army*7)()
        for i,r in enumerate(a):
            r.position=Point(x+(0 if i<4 else 1),y)
            r.kind,r.owner,r.flags,r.points=(28 if i==2 else i),3,0x31|(0x1000 if i==0 else 0),17+i
        m.armies,m.army_count=a,len(a)
        m.selected=ct.pointer(a[1])
        m.change=9;m.group_mode=int(bool(options&1));m.update=int(bool(options&2))
        m.route.index=32767
        ruins=(Ruin*4)(Ruin(Point(x-1,y),0),Ruin(Point(x,y),0),Ruin(Point(x,y),1),Ruin(Point(39,41),1))
        m.ruins,m.ruin_count=ruins,4
        self.write(self.ruin_count,4)
        for i,r in enumerate(ruins):
            self.dos.cpu.mem_write(self.ruins+i*31,bytes(r.position))
            self.dos.cpu.mem_write(self.ruins+i*31+24,bytes([r.kind]))
        types=(U8*29)()
        types[3]=int(bool(options&8));m.types=types
        for i,t in enumerate(types): self.dos.cpu.mem_write(self.transport+6*i,bytes([t]))
        for i,n in enumerate((0,1,2,3,None,6,None,None)):
            self.dos.cpu.mem_write(self.group+4*i,self.ptr(n) if n is not None else bytes(4))
            if n is not None:m.group[i]=ct.pointer(a[n])
        self.write(self.army_count,len(a))
        self.dos.cpu.mem_write(self.selected,self.ptr(1))
        self.dos.cpu.mem_write(self.group_mode,bytes([m.group_mode]))
        self.dos.cpu.mem_write(self.display,bytes([m.update]))
        self.write(self.change,m.change);self.write(self.index,m.route.index)
        self.write(self.level_at+2*f.world.side,f.world.computer)
        self.write(self.override_at,0);self.write(self.side_at,f.world.side)
        self.draw=(options>>3)&3
        self.events,self.native=[],[]
        def service(ctx,k,x,y,val):
            self.native.append((k,x,y,val))
            return (self.draw>>(k//2-1))&1 if k in (2,4) else 0
        m.visit=VISIT(service)
        self.dos.cpu.mem_write(self.dos.classes,bytes(classes))
        return m,a

    def sync(self,m,a):
        self.dos.cpu.mem_write(self.armies,bytes(a))
        self.dos.cpu.mem_write(self.dos.map_base,ct.string_at(m.tiles,2*CELLS))
        self.dos.cpu.mem_write(self.flags_at,ct.string_at(m.finder.contents.world.flags,CELLS))
        from verify_gameplay import DATA
        self.dos.cpu.mem_write(DATA,bytes(m.finder.contents.frame.contents))

    def compare(self,m,a):
        assert self.events==self.native,(self.events,self.native)
        assert bytes(a)==self.dos.cpu.mem_read(self.armies,ct.sizeof(a))
        assert ct.string_at(m.tiles,2*CELLS)==self.dos.cpu.mem_read(self.dos.map_base,2*CELLS)
        assert self.dos.word(self.change)==m.change and I16(self.dos.word(self.index)).value==m.route.index


def run(o,lib):
    dos=o.dos
    count=0
    for length,start in itertools.product((0,1,7,199,200),((0,0),(32767,-32768),(15,17))):
        path=(U8*200)(*(([i%8 for i in range(length)]+[255]*200)[:200]))
        preview=Preview();ct.memset(ct.byref(preview),0xa5,ct.sizeof(preview))
        dos.cpu.mem_write(o.preview,bytes(preview.points));dos.cpu.mem_write(STACK+512,bytes(path))
        dos.run("buildArmyRoutePreview",*start,512,STACK>>4)
        lib.w2d_buildArmyRoutePreview(ct.byref(preview),Point(*start),path)
        assert bytes(preview.points)==dos.cpu.mem_read(o.preview,800)
        assert bytes(preview.end)==dos.cpu.mem_read(o.endpoint,4)
        assert dos.word(o.length)==preview.length and dos.word(o.index)==preview.index==0
        count+=1
    for flags in range(32):
        m,a=o.fixture(flags)
        if flags==31:
            m.selected=None;dos.cpu.mem_write(o.selected,bytes(4))
        m.tiles[2*(12*112+10)+1]=0xf3
        o.sync(m,a)
        dos.run("relocateSelectedArmies",11,14)
        lib.w2d_relocateSelectedArmies(ct.byref(m),11,14)
        o.compare(m,a);count+=1
    for medium,bonus,status,transport in itertools.product((0,8,16,24),(0,8,32,40),(1,2),(0,8)):
        m,a=o.fixture(transport)
        m.finder.contents.frame.contents.terrain[10*156+12]=medium|3
        m.tiles[2*(12*112+10)+1]=0xa4
        o.sync(m,a)
        dos.run("finishArmyMoveTile",status,bonus)
        lib.w2d_finishArmyMoveTile(ct.byref(m),status,bonus)
        o.compare(m,a);count+=1
    for x,y in ((10,12),(11,12),(13,12),(0,0)):
        m,a=o.fixture()
        m.tiles[2*(y*112+x)+1]=255;o.sync(m,a)
        ax,dx=dos.run("clearVacatedArmyTile",x,y)
        out=lib.w2d_clearVacatedArmyTile(ct.byref(m),x,y)
        idx=(ct.addressof(out.contents)-ct.addressof(a))//22 if out else None
        assert struct.pack("<HH",ax,dx)==(o.ptr(idx) if out else bytes(4))
        o.compare(m,a);count+=1
    for start,case,points in itertools.product(((10,12),(0,0),(111,155)),range(10),(0,1,2)):
        x,y=start;m,a=o.fixture(x=x,y=y);i=y*112+x
        if case in (0,1,2):
            m.tiles[2*i]=11;m.tiles[2*i+1]=64 if case else 0
            if case==2:
                m.ruins[1].kind=1;dos.cpu.mem_write(o.ruins+31+24,b"\x01")
        elif case==3:m.tiles[2*i]=10
        elif case==4:m.tiles[2*i+1]=0x12
        elif case==5:m.tiles[2*i+1]=0x13
        elif case==6:m.finder.contents.world.flags[i]=1
        elif case==7:m.finder.contents.world.flags[i]=32
        elif case==8:m.selected=None;dos.cpu.mem_write(o.selected,bytes(4))
        o.sync(m,a)
        ax,_=dos.run("canUseLastArmyMove",points)
        assert ax==lib.w2d_canUseLastArmyMove(ct.byref(m),points),(start,case,points)
        rx=x+int(case%2);ax,_=dos.run("getRuinAt",rx,y)
        assert I16(ax).value==lib.w2d_getRuinAt(m.ruins,m.ruin_count,rx,y)
        o.compare(m,a);count+=2
    return count


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("library",type=Path);parser.add_argument("--research",type=Path,required=True)
    args=parser.parse_args()
    if not __debug__:raise SystemExit("Run Python without -O to enable the comparisons.")
    assert ct.sizeof(Army)==22
    lib=native_library(args.library);configure(lib);configure_army(lib)
    for version in EDITIONS:
        dos=Gameplay(args.research,version);dos.setup()
        n=run(Armies(dos),lib)
        print(f"{version}: {n} army record, move, occupancy and route preview comparisons passed.")
