"""Compare Classic sprite masks and masked drawing with their original DOS routines."""
import argparse
import ctypes as ct
import random
import struct
from pathlib import Path
from map_picture_dos import Machine, Picture, SRC, HEAP, VERSIONS

U8 = ct.c_uint8
class Mask(ct.Structure):
    _fields_ = [("bits", ct.POINTER(U8)), ("stride", ct.c_uint16), ("height", ct.c_uint16)]

class Graphics(ct.Structure):
    _fields_ = [("pictures", Picture*25), ("view", Picture), ("masks", Mask*41),
                ("palette", U8*48), ("edition",ct.c_int), ("symbols",ct.c_int)]

ENTRIES = {"1.02": ((0x251d,0xcf),(0x1e68,0xf3)), "1.02a": ((0x24d5,0xbd),(0x1e74,0xef)),
           "1.11": ((0x25ed,0xd5),(0x1f57,0xeb))}

def check_armies(lib, research, version):
    from map_display_dos import Board, callback, make_painter
    board = Board(research, version, draw_armies=True)
    events = []
    painter = make_painter(events)
    line = callback(4)(lambda _, *args: events.append(("line", *args)))
    for symbols in range(2):
        board.cpu.mem_write(board.side_symbols, struct.pack("<H", symbols))
        for side in (*range(9), 15):
            for unit in range(29):
                count = 1 + (unit + side) % 10
                x, y = unit % 9, (side + unit) % 9
                board.events.clear()
                events.clear()
                board.run("paintArmyStack", board.target, board.ds, side, unit, count, x, y)
                lib.w2c_paintArmyStack(ct.byref(painter), board.edition, symbols, line,
                                       side, unit, count, x, y)
                assert events == board.events, (version, symbols, side, unit, count, events, board.events)
    print(version, "580 army stack drawing cases matched")


def check(lib, research, install, version):
    check_armies(lib, research, version)
    d = Machine(research,version)
    for key,(seg,off) in zip(("mask","blend"),ENTRIES[version]):
        d.entries[key] = (seg-0x1000,off)
    compare = d.at("mask") + (9 if version == "1.02a" else 11)
    assert d.cpu.mem_read(compare,2) == b"\x83\x3e"
    mode = d.word(compare+2)
    d.cpu.mem_write(d.ds*16+mode,b"\x01\x00")
    graphics = Graphics()
    assert lib.w2c_loadBoardGraphics(ct.byref(graphics),str(install).encode(),0,d.edition)
    fog = Picture()
    rng = random.Random(1989)
    try:
        # In the early releases all nine army pictures share the last mask loaded.
        cases = [(3,4,1),(5,6,1),(7,8,15)]
        cases += [(16+i,32+i,11 if i==4 else 10) for i in range(9)] if version=="1.11" else [(24,32,10)]
        assert lib.w2c_loadPackedPicture(ct.byref(fog),str(install/"PICS/HIDDEN.PCK").encode())
        cases.append((None,9,1))
        for pic_id,mask_id,color in cases:
            pic = fog if pic_id is None else graphics.pictures[pic_id]
            size = pic.stride*pic.height
            d.descriptor(HEAP*16,pic.width,pic.height)
            d.descriptor(HEAP*16+64,pic.width,pic.height,0x8000)
            for off in (0,64):
                d.cpu.mem_write(HEAP*16+off+10,bytes(16))
            d.cpu.mem_write(HEAP*16+128,b"\x01\x00")
            for plane in range(4):
                d.cpu.mem_write((SRC+plane*0x1000)*16,ct.string_at(pic.planes[plane],size))
            d.run("mask",128,HEAP,0,HEAP,64,HEAP,color)
            original = bytes(d.cpu.mem_read(SRC*16+0x8000,size))
            assert original == ct.string_at(graphics.masks[mask_id].bits,size),(version,pic_id)
        for words in (1,2,3,4,8,20,23):
            for height in (1,8,29,40):
                pitches = (2*words+4,2*words+6,2*words+2)
                buffers = [(U8*(stride*height+16)).from_buffer_copy(rng.randbytes(stride*height+16)) for stride in pitches]
                for i,b in enumerate(buffers): d.cpu.mem_write((SRC+i*0x1000)*16,bytes(b))
                d.run("blend",SRC,3,pitches[0]//2,SRC+0x1000,5,pitches[1]//2,words,height,SRC+0x2000,7,pitches[2]//2)
                lib.w2c_blendMaskedPlane(ct.byref(buffers[0],3),pitches[0],ct.byref(buffers[1],5),pitches[1],
                                         ct.byref(buffers[2],7),pitches[2],words,height)
                for i,b in enumerate(buffers): assert bytes(b)==bytes(d.cpu.mem_read((SRC+i*0x1000)*16,len(b)))
        print(version,len(cases),"installed sprite masks and 28 masked drawing cases matched")
    finally:
        lib.w2c_releasePicture(ct.byref(fog))
        lib.w2c_freeBoardGraphics(ct.byref(graphics))

if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    for arg in ("library","research","install"): parser.add_argument(arg,type=Path)
    args=parser.parse_args()
    for v in VERSIONS: check(ct.CDLL(str(args.library.resolve())),args.research,args.install,v)

