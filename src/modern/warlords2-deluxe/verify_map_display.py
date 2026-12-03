"""Compare the Deluxe viewport and its terrain-picture calls with six original DOS games."""
import argparse
import ctypes as ct
import itertools
from pathlib import Path
import random
import struct

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_DS, UC_X86_REG_SP, UC_X86_REG_AX, UC_X86_REG_DX
from verify_gameplay import Bounds, Point
from verify_armies import Army, ArmyMap
from verify_originals import Original, BYTES, DATA, EDITIONS, I16, STACK, U8

CELLS = 112 * 156
Display = U8 * 669
BLIT = ct.CFUNCTYPE(None, ct.c_void_p, *([I16] * 8))


class View(ct.Structure):
    _fields_ = [("bounds", Bounds), ("tiles", BYTES), ("roads", BYTES),
                ("hidden", U8), ("bit", U8), ("count", U8), ("fog", U8 * 81)]


class DisplayGame(Original):
    def __init__(self, research, version):
        super().__init__(research, version)
        ds = self.cpu.reg_read(UC_X86_REG_DS) * 16

        def word(name, delta):
            seg, off = self.entries[name]
            return struct.unpack("<H", self.cpu.mem_read(seg * 16 + off + delta, 2))[0]

        self.show_route = ds + word("constructRouteDisplayData", 9)
        self.selected = ds + word("constructRouteDisplayData", 0x17)
        self.route_length = ds + word("constructRouteDisplayData", 0x1e)
        self.route_points = ds + word("constructRouteDisplayData", 0x6b)
        self.route_end = ds + word("constructRouteDisplayData", 0xf3)
        self.game = word("constructTerrainData", 9) * 16
        self.tiles = word("constructTerrainData", 0x51) * 16
        self.roads = word("constructTerrainData", 0x110) * 16
        self.fog = ds + word("constructTerrainData", 0x180)
        self.count = ds + word("updateFogTiles", 0x20)
        self.flags = [ds + word("hiddenNeighborMask", pos) for pos in (12, 19)]
        self.previous = ds + word("rememberMapDisplay", 6)
        self.current = ds + word("rememberMapDisplay", 10)
        assert self.previous - self.current == 669 and self.fog == self.count + 1
        self.draws = []
        seg, off = self.entries["drawTerrainTile"]
        for field, argc in ((0x33, 7), (0x62, 8)):
            op, ip, cs = struct.unpack("<BHH", self.cpu.mem_read(seg * 16 + off + field, 5))
            assert op == 0x9a
            address = cs * 16 + ip
            self.cpu.mem_write(address, b"\xcb")
            self.cpu.hook_add(UC_HOOK_CODE, self.blit, argc, begin=address, end=address)

    def blit(self, cpu, _, size, argc):
        address = STACK + cpu.reg_read(UC_X86_REG_SP) + 4
        args = list(struct.unpack("<" + "h" * argc, cpu.mem_read(address, argc * 2)))
        if argc == 7:
            args.insert(5, 0)
        self.draws.append(tuple(args))

    def set_view(self, view, second_flag=False):
        b = view.bounds
        self.cpu.mem_write(self.game + 0x124, struct.pack("<H", view.hidden))
        self.cpu.mem_write(self.game + 0x175, struct.pack("<4h", b.low.y, b.low.x, b.high.y, b.high.x))
        self.cpu.mem_write(self.flags[0], bytes([int(view.bit == 128 and not second_flag)]))
        self.cpu.mem_write(self.flags[1], bytes([int(view.bit == 128 and second_flag)]))
        self.cpu.mem_write(self.fog, bytes(view.fog))
        self.cpu.mem_write(self.count, bytes([view.count]))

    def check_view(self, view):
        assert self.cpu.mem_read(self.fog, 81) == bytes(view.fog)
        assert self.cpu.mem_read(self.count, 1)[0] == view.count


def configure(lib):
    pv = ct.POINTER(View)
    for name, args, result in (
        ("hiddenNeighborMask", [pv, I16, I16], U8),
        ("updateFogTiles", [pv, I16, I16], None), ("clearFogTiles", [pv], None),
        ("constructTerrainData", [pv, BYTES], None),
        ("rememberMapDisplay", [BYTES, BYTES], None), ("invalidateMapDisplay", [BYTES], None),
        ("skipUnchangedMapSquares", [BYTES, BYTES], None),
        ("drawTerrainTile", [BLIT, ct.c_void_p] + [I16] * 4, None),
    ):
        fn = getattr(lib, "w2d_" + name)
        fn.argtypes, fn.restype = args, result


def compare_drawing(d, lib):
    results = []
    sink = BLIT(lambda _, *args: results.append(args))
    for tile, dest in itertools.product([*range(256), -32768, -17, -1, 32767], (0, 148)):
        d.run("drawTerrainTile", tile, dest, -17, 360)
        lib.w2d_drawTerrainTile(sink, None, tile, dest, -17, 360)
    assert results == d.draws
    return len(results)


def compare_neighbors(d, lib):
    roads = (U8 * CELLS)()
    view = View(Bounds(Point(0, 0), Point(8, 8)), None, roads, 1, 32, 0)
    count = 0
    neighbors = [(0,-1),(1,-1),(1,0),(1,1),(0,1),(-1,1),(-1,0),(-1,-1)]
    for bit, alternate in ((32, False), (128, False), (128, True)):
        view.bit = bit
        d.set_view(view, alternate)
        for pattern in range(256):
            for i,(dx,dy) in enumerate(neighbors):
                pos = (4 + dy)*112 + 4 + dx
                roads[pos] = bit if pattern & (1 << i) else 0
                d.cpu.mem_write(d.roads + pos, bytes([roads[pos]]))
            assert d.run("hiddenNeighborMask", 4, 4)[0] == lib.w2d_hiddenNeighborMask(ct.byref(view), 4, 4)
            d.run("updateFogTiles", 4, 4)
            lib.w2d_updateFogTiles(ct.byref(view), 4, 4)
            d.check_view(view)
            count += 1
    return count


def compare_viewports(d, lib, tiles, roads):
    native_tiles = (U8 * (2 * CELLS)).from_buffer_copy(tiles)
    native_roads = (U8 * CELLS).from_buffer_copy(roads)
    view = View(Bounds(), native_tiles, native_roads, 1, 32, 129)
    d.cpu.mem_write(d.tiles, tiles)
    d.cpu.mem_write(d.roads, roads)
    randomizer = random.Random(147)
    checks = 0
    for x,y in ((0,0),(103,0),(0,147),(103,147),(104,148),(41,65)):
        view.bounds = Bounds(Point(x,y), Point(min(111,x+8),min(155,y+8)))
        for hidden,bit in ((0,32),(1,32),(1,128)):
            view.hidden,view.bit = hidden,bit
            view.fog[:] = randomizer.randbytes(81)
            d.set_view(view)
            d.run("clearFogTiles")
            lib.w2d_clearFogTiles(ct.byref(view))
            d.check_view(view)
            for cx,cy in ((-1,y),(x,-1),(x,y),(-1,-1)):
                d.run("updateFogTiles",cx,cy)
                lib.w2d_updateFogTiles(ct.byref(view),cx,cy)
                d.check_view(view)
            before = randomizer.randbytes(669)
            native = Display.from_buffer_copy(before)
            d.cpu.mem_write(DATA, before)
            d.run("constructTerrainData",0,DATA >> 4)
            lib.w2d_constructTerrainData(ct.byref(view),native)
            assert bytes(native) == d.cpu.mem_read(DATA,669), (x,y,hidden,bit)
            d.check_view(view)
            checks += 1
    return checks


def compare_cache(d, lib):
    randomizer = random.Random(1979)
    checks = 0
    for x,y in itertools.product((0,1,-1,2,-2,-32768,32767),repeat=2):
        previous = Display.from_buffer_copy(randomizer.randbytes(669))
        current = Display.from_buffer_copy(previous)
        # Change alternating squares and sometimes only their last byte.
        for cell in range(0,81,3):
            current[13 + 8 * cell + cell % 8] ^= 0x80
        for valid in (False,True):
            previous[661] = (previous[661] & 0xfe) | valid
            old = bytes(previous)
            s = bytearray(current)
            s[:4] = struct.pack("<hh",0,0)
            previous[:4] = struct.pack("<hh",x,y)
            native = Display.from_buffer_copy(s)
            d.cpu.mem_write(d.previous,bytes(previous))
            d.cpu.mem_write(d.current,bytes(native))
            d.run("skipUnchangedMapSquares")
            lib.w2d_skipUnchangedMapSquares(native,previous)
            assert bytes(native) == d.cpu.mem_read(d.current,669), (x,y,valid)
            d.run("rememberMapDisplay")
            lib.w2d_rememberMapDisplay(previous,native)
            assert bytes(previous) == d.cpu.mem_read(d.previous,669)
            d.run("invalidateMapDisplay")
            lib.w2d_invalidateMapDisplay(previous)
            assert bytes(previous) == d.cpu.mem_read(d.previous,669)
            previous[:] = old
            checks += 1
    return checks



FILL = ct.CFUNCTYPE(None, ct.c_void_p, *([I16] * 6))
ARMY = ct.CFUNCTYPE(None, ct.c_void_p, *([I16] * 6))


class Painter(ct.Structure):
    _fields_ = [("context", ct.c_void_p), ("copy", BLIT), ("overlay", BLIT),
                ("fill", FILL), ("army", ARMY)]


def compare_painter(d, lib, rng):
    fn = lib.w2d_drawMapDisplay
    fn.argtypes, fn.restype = [BYTES, ct.c_int, ct.POINTER(Painter)], None
    events, wanted = [], []
    def record(name):
        return lambda _, *args: events.append((name, args))
    painter = Painter(None, BLIT(record("copy")), BLIT(record("overlay")),
                      FILL(record("fill")), ARMY(record("army")))
    seg, off = d.entries["drawMapDisplay"]
    start = seg * 16 + off
    color = 0

    def service(cpu, _, size, kind):
        nonlocal color
        sp = STACK + cpu.reg_read(UC_X86_REG_SP) + 4
        def args(n):
            return struct.unpack("<" + "h" * n, cpu.mem_read(sp, 2*n))
        if kind == "color":
            color, = args(1)
        elif kind == "fill":
            wanted.append((kind, (*args(5), color)))
        elif kind == "descriptor":
            picture, offset, segment = args(3)
            p = (segment & 0xffff)*16 + (offset & 0xffff)
            # Supply a 38-byte picture descriptor with unique simulated EMS handle.
            description = bytearray(38)
            struct.pack_into("<H",description,24,360 if 146<=picture<=154 else 640)
            struct.pack_into("<H",description,30,picture)
            cpu.mem_write(p,bytes(description))
        elif kind == "map-banks":
            pass
        elif kind == "pointer":
            cpu.reg_write(UC_X86_REG_AX,args(1)[0])
            cpu.reg_write(UC_X86_REG_DX,0)
        elif kind in ("copy","overlay"):
            src,ss,x,y,w,h,dest,ds,dx,dy,stride,out_stride = args(12)
            assert ss == ds == 0 and out_stride == 360 and stride in (360,640)
            wanted.append((kind,(src,x,y,w,h,dest,dx,dy)))
        elif kind == "picture-overlay":
            wanted.append(("overlay",args(8)))
        else:
            assert kind == "army"
            wanted.append((kind,args(6)))

    for site,kind in ((0x62,"color"),(0x82,"fill"),(0x130,"descriptor"),(0x155,"map-banks"),
                      (0x161,"pointer"),(0x171,"pointer"),(0x1a2,"copy"),(0x2c8,"overlay"),
                      (0x373,"picture-overlay"),(0x688,"army")):
        if kind == "army":
            op, disp = struct.unpack("<Bh",d.cpu.mem_read(start+site,3))
            assert op == 0xe8
            target = start+site+3+disp
        else:
            op, ip, cs = struct.unpack("<BHH",d.cpu.mem_read(start+site,5))
            assert op == 0x9a
            target = cs*16+ip
        d.cpu.mem_write(target,b"\xcb")
        d.cpu.hook_add(UC_HOOK_CODE,service,kind,begin=target,end=target)
    total = 0
    for layers, hidden in itertools.product((0,4,8,16,32,64,128,255), (0,1)):
        for dirty in ("none","all","mixed"):
            data = bytearray(rng.randbytes(669))
            data[661:663] = bytes([layers, 1])
            struct.pack_into("<hhh",data,663,3,7,28)
            for i in range(81):
                s = 13+8*i
                if dirty == "all":
                    data[s] |= 1
                elif dirty == "none":
                    data[s] &= 0xfe
                # Exercise the fill for fully hidden squares, nine sides and empty tiles.
                data[s+2] = (data[s+2]&15) | ((i%9)<<4)
                data[s+4] = (data[s+4]&0xe0) | (i%16)
            d.cpu.mem_write(d.current,bytes(data))
            d.cpu.mem_write(d.game+0x124,struct.pack("<h",hidden))
            events.clear()
            wanted.clear()
            d.run("drawMapDisplay",instruction_limit=4000000)
            fn(Display.from_buffer_copy(data),hidden,ct.byref(painter))
            if events != wanted:
                first=next((i for i,(a,b) in enumerate(zip(events,wanted)) if a!=b), min(len(events),len(wanted)))
                raise AssertionError((layers,hidden,dirty,first,events[first:first+2],wanted[first:first+2]))
            total += len(events)
    d.paint_trace, d.native_trace, d.painter = wanted, events, painter
    return total



class Contents(ct.Structure):
    _fields_ = [("state", BYTES), ("map", ct.POINTER(ArmyMap)), ("affordable", I16), ("show", I16)]


def compare_full_positions(d, lib, saved):
    game = bytearray(saved[86:12089])
    bank = saved[12089:69033]
    roads = saved[69033:86505]
    map_ = ArmyMap()
    army_count, = struct.unpack_from("<h",game,0x181)
    map_.army_count = army_count
    armies = (Army * 1000).from_buffer_copy(bank[2*CELLS:])
    tiles = (U8 * (2*CELLS)).from_buffer_copy(bank[:2*CELLS])
    native_roads = (U8 * CELLS).from_buffer_copy(roads)
    state = (U8 * 12003).from_buffer(game)
    map_.armies, map_.tiles = armies,tiles
    world = Contents(state,ct.pointer(map_),2,0)
    view = View(Bounds(),tiles,native_roads,0,32,12)
    d.cpu.mem_write(d.tiles,bank)
    d.cpu.mem_write(d.roads,roads)
    d.cpu.mem_write(d.game,bytes(game))
    redraw = lib.w2d_redrawMapDisplay
    redraw.argtypes,redraw.restype = [ct.POINTER(View),ct.POINTER(Contents),Point,BYTES,BYTES,ct.POINTER(Painter)],None
    previous = Display()
    d.cpu.mem_write(d.previous,bytes(previous))
    fn = lib.w2d_buildMapDisplay
    fn.argtypes,fn.restype = [ct.POINTER(View),ct.POINTER(Contents),BYTES,Point],None
    live = [i for i,a in enumerate(armies[:army_count]) if a.owner in range(8) and a.position.x>=0]
    locations = [(armies[i].position.x,armies[i].position.y,i) for i in live]
    locations += [(0,0,-1),(111,0,-1),(0,155,-1),(111,155,-1)]
    checks = 0
    randomizer = random.Random(1997)
    for x,y,selected in locations:
        center = Point(min(max(4,x),108),min(max(4,y),152))
        view.bounds = Bounds(Point(center.x-4,center.y-4),Point(min(center.x+4,111),min(center.y+4,155)))
        for hidden in (0,1):
            world.show = view.hidden = hidden
            view.bit = 128 if checks % 3 == 1 else 32
            d.set_view(view)
            d.cpu.mem_write(d.game+0x17d,bytes(center))
            d.cpu.mem_write(d.show_route,bytes([world.show]))
            if selected >= 0:
                map_.selected = ct.pointer(armies[selected])
                d.cpu.mem_write(d.selected,struct.pack("<HH",2*CELLS+22*selected,d.tiles>>4))
            else:
                map_.selected = ct.POINTER(Army)()
                d.cpu.mem_write(d.selected,bytes(4))
            map_.route.length = 4
            map_.route.index = checks%3
            for j in range(4):
                map_.route.points[j] = Point(min(x+j,111),min(y+1,155))
            map_.route.end = map_.route.points[3]
            d.cpu.mem_write(d.route_points,bytes(map_.route.points)[:16])
            d.cpu.mem_write(d.route_end,bytes(map_.route.end))
            d.cpu.mem_write(d.route_length,struct.pack("<hhh",map_.route.length,map_.route.index,world.affordable))
            start = randomizer.randbytes(669)
            display = Display.from_buffer_copy(start)
            d.cpu.mem_write(d.current,start)
            d.run("buildMapDisplay",instruction_limit=3000000)
            fn(ct.byref(view),ct.byref(world),display,center)
            expected = bytes(d.cpu.mem_read(d.current,669))
            if expected != bytes(display):
                diffs=[(i,a,b) for i,(a,b) in enumerate(zip(display,expected)) if a!=b]
                raise AssertionError((x,y,selected,hidden,diffs[:12]))
            d.check_view(view)
            if checks % 17 == 0:
                for _ in range(2):
                    d.paint_trace.clear()
                    d.native_trace.clear()
                    d.run("redrawMapDisplay",instruction_limit=5000000)
                    redraw(ct.byref(view),ct.byref(world),center,display,previous,ct.byref(d.painter))
                    assert d.paint_trace == d.native_trace
                    assert bytes(previous) == d.cpu.mem_read(d.previous,669)
                    assert bytes(display) == d.cpu.mem_read(d.current,669)
            checks += 1
    return checks


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("library", type=Path)
    p.add_argument("research", type=Path)
    p.add_argument("install", type=Path)
    args = p.parse_args()
    lib = ct.CDLL(str(args.library.resolve()))
    configure(lib)
    for version in EDITIONS:
        d = DisplayGame(args.research, version)
        blits = compare_drawing(d,lib)
        neighbors = compare_neighbors(d,lib)
        cache = compare_cache(d,lib)
        game = args.research / "w2demo" if version.endswith("demo") else args.install
        maps = 0
        for name in ("ERYTHEA","TUTORIA"):
            folder = game / "SCENARIO" / name
            maps += compare_viewports(d,lib,(folder/(name+".MAP")).read_bytes()[:2*CELLS],
                                      (folder/(name+".RD")).read_bytes()[:CELLS])
        saved = (args.research / "references/tournament/A19T21S1.SAV").read_bytes()
        paints = compare_painter(d,lib,random.Random(1995))
        positions = compare_full_positions(d,lib,saved)
        print(f"{version}: {positions} saved positions, {paints} ordered layer draws, {blits} drawing calls, {neighbors} fog patterns, {cache} cache comparisons, {maps} real map viewports matched",flush=True)


if __name__ == "__main__":
    main()
