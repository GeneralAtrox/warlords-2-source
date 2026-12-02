"""Compare army descriptor binding and terrain-file cost configuration with six original overlays."""
import argparse
import ctypes as ct
import itertools
from pathlib import Path
import struct

from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DS
from verify_gameplay import BYTES, CLOSE, EDITIONS, Gameplay, I16, M, Point, STACK, U8, U16, native_library


class MoveData(ct.Structure):
    _fields_ = [("start", Point), ("to", Point), ("bonus", I16), ("status", I16), ("path", BYTES)]


OPEN = ct.CFUNCTYPE(I16, ct.c_void_p, I16, ct.c_char_p, U16)
LINE = ct.CFUNCTYPE(I16, ct.c_void_p, I16, BYTES, U16)


class Files(ct.Structure):
    _fields_ = [("context", ct.c_void_p), ("open", OPEN), ("line", LINE), ("close", CLOSE)]


def descriptors(dos, lib):
    ds = dos.cpu.reg_read(UC_X86_REG_DS)*16
    active = ds + dos.word(dos.location("setMoveData", 5))
    bonus_at = ds + dos.word(dos.location("setMoveData", 0x57))
    status_at = ds + dos.word(dos.location("setMoveData", 0x4d))
    dos.cpu.mem_write(active, struct.pack("<2H", 0x1500, STACK>>4))
    result = MoveData()
    count = 0
    for i, path_off in itertools.product(range(8), (0, 0x400)):
        army = [I16(-32768+12345*(j+2*i)).value for j in range(11)]
        status, bonus = i*3, I16(-32768+9367*i).value
        dos.cpu.mem_write(STACK+0x1500, struct.pack("<11h", *army))
        dos.cpu.mem_write(bonus_at, struct.pack("<h", bonus))
        dos.cpu.mem_write(status_at, struct.pack("<h", status))
        path = (U8*200)(*[19]*200) if path_off else None
        path_seg = STACK>>4 if path_off else 0
        if path_off: dos.cpu.mem_write(STACK+path_off, bytes(path))
        dos.cpu.mem_write(STACK+M[0]-1, b"\x93"*18)
        dos.run("setMoveData", *M, path_off, path_seg)
        lib.w2d_setMoveData(ct.byref(result), Point(*army[:2]), Point(*army[9:]), bonus, status, path)
        expected = bytes(result)[:12]+struct.pack("<2H", path_off, path_seg)
        assert dos.cpu.mem_read(STACK+M[0]-1,18) == b"\x93"+expected+b"\x93"
        assert ct.cast(result.path,ct.c_void_p).value == (ct.addressof(path) if path is not None else None)
        if path_off: assert dos.cpu.mem_read(STACK+path_off,200) == bytes(path)
        count += 1
    return count


def random_costs(dos, lib):
    ds = dos.cpu.reg_read(UC_X86_REG_DS)*16
    directory = ds + dos.word(dos.location("setupRandomMoveCost", 0x19))
    filename = ds + dos.word(dos.location("setupRandomMoveCost", 0x21))
    cost_address = ds + dos.word(dos.location("setupRandomMoveCost", 0xfe)) - 8
    def original_open(cpu, *unused):
        path, off, seg, mode = struct.unpack("<4H", dos.args(8))
        name = bytes(cpu.mem_read(seg*16+off, 90)).split(b"\0")[0]
        original.append(("open",path,name,mode))
        cpu.reg_write(UC_X86_REG_AX, handle&0xffff)
    def original_line(cpu, *unused):
        h, off, seg, size = struct.unpack("<4H", dos.args(8))
        original.append(("read",h,size))
        data = lines[len(original)-2]
        cpu.mem_write(seg*16+off, data+b"\0")
        cpu.reg_write(UC_X86_REG_AX, len(data) if data else 0xffff)
    def original_close(cpu, *unused):
        original.append(("close", *struct.unpack("<H",dos.args(2))))
    dos.patch_call("setupRandomMoveCost", 0x34, original_open)
    dos.patch_call("setupRandomMoveCost", 0x52, original_line)
    dos.patch_call("setupRandomMoveCost", 0xc9, original_close)
    files = Files()
    files.open = OPEN(lambda ctx,path,name,mode: native.append(("open",path,name,mode)) or handle)
    def native_line(ctx,h,out,size):
        native.append(("read",h,size))
        data=lines[len(native)-2]
        ct.memmove(out,data+b"\0",len(data)+1)
        return len(data) if data else -1
    files.line = LINE(native_line)
    files.close = CLOSE(lambda ctx,h: native.append(("close",h)))
    count = 0
    patterns = list(itertools.product((b"0",b"1"),repeat=4)) + [(b"",b"0",b"Q",b"9"),(b"2",b"-",b"?",b"")]
    for handle, flags in itertools.product((-1,0,43), patterns):
        original, native = [], []
        lines = [b"Heading"]*32+[flag+b" comment" if flag else flag for flag in flags]
        dirname = b"WOODLAND" if count%2==0 else b"maps\\ICE"
        buffer = ct.create_string_buffer(b"*"*127,128)
        costs = (I16*12)(*(47+3*i for i in range(12)))
        dos.cpu.mem_write(directory, dirname+b"\0")
        dos.cpu.mem_write(filename, buffer.raw)
        dos.cpu.mem_write(cost_address, bytes(costs))
        dos.run("setupRandomMoveCost")
        lib.w2d_setupRandomMoveCost(costs,dirname,buffer,ct.byref(files))
        assert original == native
        assert dos.cpu.mem_read(filename,128) == buffer.raw
        assert dos.cpu.mem_read(cost_address,24) == bytes(costs)
        count += 1
    return count


if __name__ == "__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("library",type=Path)
    parser.add_argument("--research",type=Path,required=True)
    args=parser.parse_args()
    if not __debug__: raise SystemExit("Run Python without -O to enable the comparisons.")
    lib=native_library(args.library)
    lib.w2d_setMoveData.argtypes=[ct.POINTER(MoveData), Point, Point, I16, I16, BYTES]
    lib.w2d_setupRandomMoveCost.argtypes=[ct.POINTER(I16),ct.c_char_p,ct.c_char_p,ct.POINTER(Files)]
    lib.w2d_setMoveData.restype=lib.w2d_setupRandomMoveCost.restype=None
    for version in EDITIONS:
        dos=Gameplay(args.research,version)
        armies=descriptors(dos,lib)
        terrain=random_costs(dos,lib)
        print(f"{version}: {armies} army descriptors and {terrain} terrain file cases passed.")
