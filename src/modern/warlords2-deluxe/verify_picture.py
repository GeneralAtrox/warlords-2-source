"""Replay the six Deluxe Fastgraph PCX loaders against the compiled Windows reader."""
import argparse
import ctypes as ct
import os
from pathlib import Path
import struct
import tempfile

from unicorn import UC_HOOK_INTR
from unicorn.x86_const import (UC_X86_REG_AX, UC_X86_REG_BX, UC_X86_REG_CX,
                               UC_X86_REG_DS, UC_X86_REG_DX, UC_X86_REG_EFLAGS)
from verify_originals import BYTES, DATA, EDITIONS, Original, STACK, U8


class PictureFiles:
    """Supply only the three DOS filesystem services invoked by the original code."""

    def __init__(self, original, chunk):
        self.cpu = cpu = original.cpu
        seg, off = original.entries["fg_loadpcx"]
        body = cpu.mem_read(seg * 16 + off, 363)
        group = cpu.reg_read(UC_X86_REG_DS) * 16
        pointer, = struct.unpack_from("<H", body, 0x32)
        size, = struct.unpack_from("<H", body, 0x3b)
        cpu.mem_write(group + pointer, struct.pack("<HH", 0x1000, STACK >> 4))
        cpu.mem_write(group + size, struct.pack("<H", chunk))
        cpu.mem_write(STACK + 256, b"IMAGE.PCX\0")
        cpu.hook_add(UC_HOOK_INTR, self.service)
        self.opened = False

    def service(self, cpu, interrupt, _):
        assert interrupt == 0x21
        op = cpu.reg_read(UC_X86_REG_AX) >> 8
        address = cpu.reg_read(UC_X86_REG_DS) * 16 + cpu.reg_read(UC_X86_REG_DX)
        flags = cpu.reg_read(UC_X86_REG_EFLAGS) & ~1
        if op == 0x3d:
            assert bytes(cpu.mem_read(address, 10)) == b"IMAGE.PCX\0"
            assert not self.opened
            self.position = 0
            self.opened = self.content is not None
            result = 7 if self.opened else 2
            flags |= int(not self.opened)
        else:
            assert self.opened and cpu.reg_read(UC_X86_REG_BX) == 7
            if op == 0x3f:
                data = self.content[self.position:self.position + cpu.reg_read(UC_X86_REG_CX)]
                result = len(data)
                if data:
                    cpu.mem_write(address, data)
                self.position += result
            else:
                assert op == 0x3e
                self.opened = False
                result = 0
        cpu.reg_write(UC_X86_REG_AX, result)
        cpu.reg_write(UC_X86_REG_EFLAGS, flags)


def image(stride, planes, encoded):
    header = bytearray(128)
    header[:4] = bytes((10, 5, 1, 8))
    header[65] = planes
    struct.pack_into("<H", header, 66, stride)
    return bytes(header) + encoded


def cases():
    yield "missing", None, 16, 1
    yield "wrong-magic", bytes(128), 16, 1
    # Exercise variable runs, multi-plane scanlines and clipping. Small DOS
    # read buffers can split the length and value of a two-byte packet.
    runs = bytes((1, 2, 3, 0xc4, 9, 0xc0, 111, 0xcf, 0xff, 0xd1, 25, 0xff, 110))
    for stride, planes, rows in ((8, 1, 8), (4, 3, 6), (11, 2, 4)):
        for width in sorted({0, 1, stride, stride * planes}):
            yield "mixed", image(stride, planes, runs), width, rows
    yield "literal", image(8, 1, bytes(range(48))), 8, 6


def compare(original, files, function, path, content, width, rows):
    files.content = content
    size = width * rows + 32
    assert size < 65000
    sentinel = bytes([0xa5]) * size
    original.cpu.mem_write(DATA, sentinel)
    native = (U8 * size).from_buffer_copy(sentinel)
    expected, _ = original.run("fg_loadpcx", 256, STACK >> 4, 16, DATA >> 4, width, rows,
                               instruction_limit=10000000)
    result = function(os.fsencode(path), ct.cast(ct.byref(native, 16), BYTES),
                      width * rows, width, rows)
    assert result == expected and not files.opened, (path, width, rows, result, expected)
    actual = bytes(native)
    assert actual == bytes(original.cpu.mem_read(DATA, size)), (path, width, rows)
    assert actual[:16] == actual[-16:] == sentinel[:16]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("library", type=Path)
    parser.add_argument("research", type=Path)
    parser.add_argument("install", type=Path, help="Local retail Deluxe game directory")
    args = parser.parse_args()
    lib = ct.CDLL(str(args.library.resolve()))
    function = lib.w2d_fg_loadpcx
    function.argtypes = [ct.c_char_p, BYTES, ct.c_size_t, ct.c_uint16, ct.c_uint16]
    function.restype = ct.c_int16
    with tempfile.TemporaryDirectory() as temporary:
        path = Path(temporary) / "SYNTH.PCX"
        for version in EDITIONS:
            original = Original(args.research, version)
            files = PictureFiles(original, 7)
            count = 0
            for label, data, width, rows in cases():
                if data is None:
                    path.unlink(missing_ok=True)
                else:
                    path.write_bytes(data)
                compare(original, files, function, path, data, width, rows)
                count += 1
            original = Original(args.research, version)
            files = PictureFiles(original, 4096)
            terrain = args.research / "w2demo/terrain" if version.endswith("demo") else args.install / "TERRAIN"
            pictures = sorted(p for p in terrain.rglob("*") if p.match("SCEN[0-9][0-9].PCX"))
            assert pictures, terrain
            for picture in pictures:
                data = picture.read_bytes()
                xmin, ymin, xmax, ymax = struct.unpack_from("<4H", data, 4)
                compare(original, files, function, picture, data, xmax - xmin + 1, ymax - ymin + 1)
            print(f"{version}: {count} boundary cases and {len(pictures)} original terrain sheets matched", flush=True)


if __name__ == "__main__":
    main()
