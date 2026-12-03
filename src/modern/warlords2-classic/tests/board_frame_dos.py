"""Compare the four-plane native board with DOS raster routines on a tournament save."""
from collections import Counter
import csv
import argparse
import ctypes as ct
import struct
import random
from pathlib import Path
from board_graphics_dos import Graphics
from map_display_dos import Board, Display, Painter, I16, check_save
from map_picture_dos import Machine, HEAP, SRC, VERSIONS

def board_drivers(board, version):
    """Resolve the actual targets from the callers and the EGA mode initializer."""
    draw = board.at("drawMapDisplay")
    fog_site = draw + {"1.02": 0xAA5, "1.02a": 0xAE5, "1.11": 0xB04}[version]
    army = board.at("paintArmyStack")
    line_site = army + (0xC1 if version == "1.11" else 0xBB)

    def far_call(site):
        assert board.cpu.mem_read(site, 1) == b"\x9a"
        return board.word(site + 3), board.word(site + 1)

    targets = {"fog": far_call(fog_site), "line": far_call(line_site)}
    # The game stores a far pointer as two MOV instructions. Match the
    # destination against the variable used by each caller's indirect CALL.
    setup = {"1.02": 0x10236, "1.02a": 0x1022D, "1.11": 0x110CB}[version]
    for key, site, pair in (
        ("scroll", board.at("scrollMapDisplay") + 0x341, setup),
        ("overlay", draw + (0x489 if version == "1.02" else 0x4B9), setup + 12),
    ):
        assert board.cpu.mem_read(site, 2) == b"\xff\x1e"
        field = board.word(site + 2)
        for i, offset in enumerate((field + 2, field)):
            assert board.cpu.mem_read(pair + 6*i, 4) == struct.pack("<HH", 0x06C7, offset)
        targets[key] = board.word(pair + 4), board.word(pair + 10)
    path = Path(__file__).resolve().parents[1] / "graphics-labels.tsv"
    with path.open() as stream:
        expected = {r["driver"]: r["address"] for r in csv.DictReader(stream, delimiter="\t")
                    if r["edition"] == version}
    outer = {k:v for k,v in expected.items() if not k.startswith("rows")}
    assert outer == {k: f"{seg+0x1000:04x}:{off:04x}" for k, (seg, off) in targets.items()}
    for key,address in expected.items():
        if key.startswith("rows"):
            segment,offset = (int(x,16) for x in address.split(":"))
            targets[key] = segment-0x1000, offset
    return targets


class Raster(Machine):
    def __init__(self, research, version, graphics, targets):
        super().__init__(research, version)
        self.graphics = graphics
        self.entries.update(targets)
        seg,off = self.entries["copyMapTile"]
        self.entries["installTileCopier"] = seg,off+0x248
        self.run("installTileCopier")
        shift = self.word(self.at("copyMapTile")+0x64)
        self.cpu.mem_write(self.ds*16+shift,struct.pack("<HH",3,4))
        # Install the three forward-copy variants from the original EGA
        # mode initializer. Each pair stores a segment then an offset.
        setup = {"1.02":0x1026a, "1.02a":0x1025d, "1.11":0x110ff}[version]
        for slot, width in enumerate((1,2,4 if version == "1.02" else 2)):
            pair = setup + 12*slot
            assert self.entries[f"rows{width}"] == (self.word(pair+4),self.word(pair+10))
        for n in range(6):
            addr = setup + 6*n
            assert self.cpu.mem_read(addr,2) == bytes.fromhex("c706")
            self.cpu.mem_write(self.ds*16+self.word(addr+2),bytes(self.cpu.mem_read(addr+4,2)))
        line = self.at("line")
        code = bytes(self.cpu.mem_read(line,32))
        mode = code.index(bytes.fromhex("833e"))+2
        self.cpu.mem_write(self.ds*16+self.word(line+mode),bytes([1,0]))
        self.dest = SRC+0x2000
        self.set_picture(64,360,360,self.dest,0x500)

    def check_row_copies(self):
        # Forward MOVS reads each unit after all preceding writes. This
        # distinguishes the three implementations on overlapping ranges.
        for unit in (1, 2, 4):
            name = f"rows{unit}"
            if name not in self.entries:
                continue
            for width in (1, 2, 3, 4, 7, 16, 45):
                for displacement in (-3, 0, 1, 2, 5, 96):
                    reference = bytearray((i * 37 + 11) & 255 for i in range(512))
                    self.cpu.mem_write(SRC*16, bytes(reference))
                    start, dest = 16, 16 + displacement
                    self.run(name, start, SRC, dest, SRC, 4, width, 3, 5)
                    for _ in range(4):
                        for _ in range(width // unit):
                            reference[dest:dest+unit] = reference[start:start+unit]
                            start += unit
                            dest += unit
                        start += 3
                        dest += 5
                    assert self.cpu.mem_read(SRC*16,len(reference)) == reference, (
                        name, width, displacement)

    def set_picture(self, off, width, height, base, step):
        address = HEAP*16+off
        self.descriptor(address,width,height)
        self.cpu.mem_write(address+10,bytes(16))
        for i in range(4):
            self.cpu.mem_write(address+26+4*i,struct.pack("<HH",0,base+step*i))

    def render(self, events):
        for name,*args in events:
            if name == "prepare":
                continue
            if name == "scroll":
                sx,sy,width,height,x,y = args
                self.run("scroll",64,HEAP,sx,sy,width,height,64,HEAP,x,y)
                continue
            if name == "line":
                self.run(name,64,HEAP,*args)
                continue
            if name == "fog":
                x,y,mx,my = args
                pic,sx,sy,mask = 0,0,0,9
            elif name == "overlay":
                pic,sx,sy,w,h,x,y,mask,mx,my = args
            elif name == "copy":
                pic,sx,sy,x,y = args
            else:
                raise ValueError(name)
            source = self.graphics.pictures[pic]
            self.set_picture(0,source.width,source.height,SRC,0x800)
            for i in range(4):
                assert source.height*source.stride <= 0x8000
                self.cpu.mem_write((SRC+0x800*i)*16,ct.string_at(source.planes[i],source.height*source.stride))
            if name == "copy":
                self.run("copyMapTile",0,HEAP,sx,sy,64,HEAP,x,y)
                continue
            m = self.graphics.masks[mask]
            self.set_picture(128,m.stride*8,m.height,HEAP+0x100,0)
            self.cpu.mem_write((HEAP+0x100)*16,ct.string_at(m.bits,m.stride*m.height))
            if name == "fog":
                self.run("fog",0,HEAP,sx,sy,64,HEAP,x,y,128,HEAP,mx,my)
            else:
                self.run("overlay",0,HEAP,sx,sy,w,h,64,HEAP,x,y,128,HEAP,mx,my)


def compare(lib, research, install, save, version):
    board = Board(research,version,draw_armies=True)
    g = Graphics()
    assert lib.w2c_loadBoardGraphics(ct.byref(g),str(install).encode(),0,board.edition)
    try:
        raster = Raster(research,version,g,board_drivers(board,version))
        raster.check_row_copies()
        lib.w2c_boardPainter.restype = Painter
        painter = lib.w2c_boardPainter(ct.byref(g))
        calls = Counter()
        def check_frame(d,display,hidden):
            d.cpu.mem_write(d.refresh,struct.pack("<H",1))
            d.events.clear()
            d.run("drawMapDisplay")
            calls.update(e[0] for e in d.events)
            raster.render(d.events)
            flag = I16(1)
            lib.w2c_drawMapDisplay(d.edition,display,hidden,ct.byref(flag),ct.byref(painter))
            for i in range(4):
                size = g.view.stride*g.view.height
                actual = ct.string_at(g.view.planes[i],size)
                expected = bytes(raster.cpu.mem_read((raster.dest+i*0x500)*16,size))
                assert actual == expected,(version,i,next(j for j in range(size) if actual[j]!=expected[j]))
        boards,_ = check_save(board,lib,save,check_frame)
        # The tournament game is fully explored. Exercise every resident fog
        # stamp on the last real board, including the rightmost padded column.
        display = Display.from_buffer_copy(board.cpu.mem_read(board.current,678))
        mask = g.masks[9]
        variants = min(32, (mask.height + 1)//41 * 7)
        for cell in range(81):
            display[22 + 8*cell + 3] |= 128
            display[22 + 8*cell + 4] = cell % variants
        board.cpu.mem_write(board.current,bytes(display))
        board.cpu.mem_write(board.game+0x124,struct.pack("<H",1))
        check_frame(board,display,1)
        assert all(calls[name] for name in ("copy","overlay","line","fog")), calls
        rng = random.Random(1993)
        for direction in range(8):
            for plane in range(4):
                data = rng.randbytes(g.view.stride*g.view.height)
                ct.memmove(g.view.planes[plane],data,len(data))
                raster.cpu.mem_write((raster.dest+plane*0x500)*16,data)
            previous = Display.from_buffer_copy(display)
            previous[670] |= 1
            d = board
            d.cpu.mem_write(d.previous,bytes(previous))
            d.events.clear()
            d.run("scrollMapDisplay",direction)
            assert d.events and all(e[0] == "scroll" for e in d.events)
            raster.render(d.events)
            lib.w2c_scrollMapDisplay(previous,direction,ct.byref(painter))
            for i in range(4):
                actual = ct.string_at(g.view.planes[i],g.view.stride*g.view.height)
                expected = bytes(raster.cpu.mem_read((raster.dest+i*0x500)*16,len(actual)))
                assert actual == expected,(version,direction,i,next(j for j in range(len(actual)) if actual[j]!=expected[j]))
        print(version,dict(calls),boards,"saved-game boards, one fog board and eight scroll directions matched all four original planes")
    finally:
        lib.w2c_freeBoardGraphics(ct.byref(g))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("library","research","install","save"):
        parser.add_argument(name,type=Path)
    args = parser.parse_args()
    for v in VERSIONS:
        compare(ct.CDLL(str(args.library.resolve())),args.research,args.install,args.save,v)
