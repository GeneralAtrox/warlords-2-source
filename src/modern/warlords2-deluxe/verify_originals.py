"""Compare the compiled Deluxe library with six locally archived DOS executables."""
import argparse
import csv
import ctypes as ct
import hashlib
import itertools
from functools import lru_cache
import json
import re
from pathlib import Path
import struct

from unicorn import Uc, UC_ARCH_X86, UC_MODE_16, UC_HOOK_CODE
from unicorn.x86_const import (UC_X86_REG_AX, UC_X86_REG_CS, UC_X86_REG_DS, UC_X86_REG_DX,
                               UC_X86_REG_FPCW, UC_X86_REG_IP, UC_X86_REG_SP, UC_X86_REG_SS)


HERE = Path(__file__).resolve().parent
EDITIONS = {
    "2.2": "deluxe-dos-2.2-gog-disc", "2.2.3": "deluxe-dos-2.2.3-update",
    "2.2.4": "deluxe-dos-2.2.4-gog", "2.2.4-fast-pc": "deluxe-dos-2.2.4-fast-pc",
    "2.2.5-demo": "deluxe-dos-2.2.5-demo", "2.2.6": "deluxe-dos-2.2.6-retail",
}
DATA, STACK, END = 0xd0000, 0xe0000, 0xf0000
U8, U16, I16, U32 = ct.c_uint8, ct.c_uint16, ct.c_int16, ct.c_uint32
BYTES = ct.POINTER(U8)
READ = ct.CFUNCTYPE(U16, ct.c_void_p, BYTES, U16)
COLORS = ct.CFUNCTYPE(None, ct.c_void_p, U16, U16, BYTES)


class Palette(ct.Structure):
    _fields_ = [("context", ct.c_void_p), ("read_colors", COLORS), ("fade_to", COLORS)]


def read_rows(path):
    with path.open(encoding="utf-8-sig") as source:
        return list(csv.DictReader(source, delimiter="\t"))


@lru_cache(maxsize=1)
def linked_editor_matches():
    return {(r["edition"], r["address"]): r for r in
            read_rows(HERE.parents[2] / "research/linked-donor-symbols.tsv")
            if r["donor"] == "deluxe-dos-2.2.4-gog/W2GEO.EXE"}


def native_library(path):
    lib = ct.CDLL(str(path.resolve()))
    signatures = {
        "lordsDistance": (I16, [I16] * 4), "lordsDirection": (I16, [I16] * 4),
        "lordsCurmv0": (U8, [ct.POINTER(I16), ct.POINTER(I16), U16]),
        "xorChecksumWords": (U32, [BYTES, U16, U16, U32]),
        "xDataCRC32": (U32, [BYTES, U16, ct.c_int32]), "xHandleCRC32": (U32, [ct.c_void_p, READ]),
        "xFadePortionToColor": (None, [ct.POINTER(Palette), U16, U16, I16, I16, I16]),
    }
    for name, (result, args) in signatures.items():
        fn = getattr(lib, "w2d_" + name)
        fn.restype, fn.argtypes = result, args
    return lib


class Original:
    def __init__(self, research, version, *, checksum_and_fade_services=True):
        work = research / "decompilation" / ("deluxe-" + version)
        info = json.loads((work / "input.json").read_text())
        builds = research / "references/local-builds"
        raw = (builds / EDITIONS[version] / "W2.EXE").read_bytes()
        flat = (work / "flat-analysis.exe").read_bytes()
        assert hashlib.sha256(raw).hexdigest() == info["input_sha256"]
        assert hashlib.sha256(flat).hexdigest() == info["flat_sha256"]
        header = struct.unpack_from("<H", flat, 8)[0] * 16
        self.cpu = Uc(UC_ARCH_X86, UC_MODE_16)
        self.cpu.mem_map(0, 1 << 20)
        assert len(flat) - header < DATA
        self.cpu.mem_write(0, flat[header:])
        self.cpu.reg_write(UC_X86_REG_DS, int(info["dgroup"], 16))
        self.cpu.reg_write(UC_X86_REG_FPCW, 0x037f)

        self.entries = {}
        index = {row["ghidra_entry"]: row for row in read_rows(work / "functions.tsv")}
        for row in read_rows(HERE / "name-map.tsv"):
            if row["edition"] != version:
                continue
            name = row["name"].removeprefix("w2d_")
            seg, off = (int(n, 16) for n in row["address"].split(":"))
            self.entries[name] = (seg - 0x1000, off)
            f = index[row["address"]]
            start = int(f["input_file_offset"], 16)
            address, count = re.search(r"Original W2.EXE (0x[\da-f]+), (\d+) bytes,", row["evidence"]).groups()
            assert int(address, 16) == start, (version, name, address, start)
            size = int(count)
            body = raw[start:start + size]
            assert hashlib.sha256(body).hexdigest() in row["evidence"], (version, name)
            if row["name_basis"] == "original-symbol":
                records = read_rows(research / "decompilation/symbols/deluxe-dos-2.2.4-gog-W2GEO.tsv")
                rec, = [r for r in records if r["symbol"] == "_" + name and r["static_image_file_offset"]]
                donor = (builds / "deluxe-dos-2.2.4-gog/W2GEO.EXE").read_bytes()
                donor_offset = int(rec["static_image_file_offset"], 16)
                donor_body = donor[donor_offset:donor_offset + size]
                if "linked-donor-symbols.tsv" in row["evidence"]:
                    match = linked_editor_matches()[version, row["address"]]
                    assert match["symbol"] == rec["symbol"] and int(match["donor_offset"], 16) == donor_offset
                    assert hashlib.sha256(body).hexdigest() == match["sha256"]
                    assert hashlib.sha256(donor_body).hexdigest() == match["donor_sha256"]
                elif name == "fg_loadpcx":
                    assert hashlib.sha256(donor).hexdigest() == "3dec316283604768825e9a502b90d8a8f830bf4ea2f53b75c72999ce39d2c27e"
                    # Only the DGROUP addresses for the scanline and input buffer move.
                    rebased = bytearray(donor_body)
                    deltas = set()
                    for field in (0x28, 0x32, 0x3b):
                        target, = struct.unpack_from("<H", body, field)
                        source, = struct.unpack_from("<H", donor_body, field)
                        deltas.add((target - source) & 0xffff)
                        struct.pack_into("<H", rebased, field, target)
                    assert len(deltas) == 1 and rebased == body
                elif name == "xSetPal":
                    # The Borland map identifies both callees of _xSetPal.
                    assert hashlib.sha256(donor).hexdigest() == "3dec316283604768825e9a502b90d8a8f830bf4ea2f53b75c72999ce39d2c27e"
                    assert donor_body[0x13] == body[0x13] == 0x9a
                    assert donor_body[0x2b] == body[0x2b] == 0xe8
                    symbols = {r["symbol"]: r for r in records}
                    off, seg = struct.unpack_from("<HH", donor_body, 0x14)
                    assert int(symbols["_xGetResource"]["static_image_file_offset"], 16) == donor_offset + (seg - 0x1349)*16 + off - 0xb75
                    rel, = struct.unpack_from("<h", donor_body, 0x2c)
                    assert donor_offset + 0x2e + rel == int(symbols["_xSetPalette"]["static_image_file_offset"], 16)
                    rebased = bytearray(donor_body)
                    rebased[0x14:0x18] = body[0x14:0x18]
                    rebased[0x3b:0x3d] = body[0x3b:0x3d]
                    assert rebased == body
                else:
                    assert donor_body == body
                assert raw.count(body) == donor.count(donor_body) == 1

        # Replace only external input/output boundaries. All movement code, CRC code
        # and palette arithmetic, as well as the real sqrt/conversion helpers, run.
        self.callbacks = {}
        if not checksum_and_fade_services:
            return
        for name, delta, service in [("xHandleCRC32", 0x37, "read"),
                                     ("xFadePortionToColor", 0x17, "get_palette"),
                                     ("xFadePortionToColor", 0xc0, "submit_palette")]:
            seg, off = self.entries[name]
            call = seg * 16 + off + delta
            opcode, disp = struct.unpack("<Bh", self.cpu.mem_read(call, 3))
            assert opcode == 0xe8
            dest = call + 3 + disp
            assert dest not in self.callbacks
            self.callbacks[dest] = service
            self.cpu.mem_write(dest, b"\xcb")
            self.cpu.hook_add(UC_HOOK_CODE, self.io_callback, begin=dest, end=dest)

    def io_callback(self, cpu, address, size, user):
        sp = STACK + cpu.reg_read(UC_X86_REG_SP) + 4
        service = self.callbacks[address]
        if service == "read":
            handle, off, seg, capacity = struct.unpack("<4H", cpu.mem_read(sp, 8))
            assert handle == 43 and capacity == 256
            chunk = self.pending.pop(0)
            if chunk:
                cpu.mem_write(seg * 16 + off, chunk)
            cpu.reg_write(UC_X86_REG_AX, len(chunk))
        else:
            first, count, off, seg = struct.unpack("<4H", cpu.mem_read(sp, 8))
            where = seg * 16 + off
            self.events.append((service, first, count))
            if service == "get_palette":
                assert len(self.input_rgb) == 3 * count
                if count:
                    cpu.mem_write(where, self.input_rgb)
            else:
                self.result_rgb = bytes(cpu.mem_read(where, 3 * count))

    def run(self, name, *args, instruction_limit=1000000):
        cpu = self.cpu
        seg, off = self.entries[name]
        cpu.reg_write(UC_X86_REG_CS, seg)
        cpu.reg_write(UC_X86_REG_SS, STACK >> 4)
        cpu.reg_write(UC_X86_REG_SP, 0xfe00)
        stack = (0, END >> 4, *(a & 0xffff for a in args))
        cpu.mem_write(STACK + 0xfe00, struct.pack("<" + "H" * len(stack), *stack))
        cpu.emu_start(seg * 16 + off, END, count=instruction_limit)
        assert cpu.reg_read(UC_X86_REG_CS) == END >> 4 and cpu.reg_read(UC_X86_REG_IP) == 0
        assert cpu.reg_read(UC_X86_REG_SP) == 0xfe04
        return cpu.reg_read(UC_X86_REG_AX), cpu.reg_read(UC_X86_REG_DX)


def verify_movement(dos, lib):
    checks = 0
    for coords in itertools.product((-32768, -1, 0, 1, 32767), repeat=4):
        direction, _ = dos.run("lordsDirection", *coords)
        distance, _ = dos.run("lordsDistance", *coords)
        assert direction == lib.w2d_lordsDirection(*coords), coords
        assert I16(distance).value == lib.w2d_lordsDistance(*coords), (coords, I16(distance).value)
        checks += 2
    for x, y in ((0, 0), (1, 1), (53, 75), (111, 155), (112, 156), (114, 160),
                 (32767, 32767), (-32768, -32768), (-1, 4)):
        for key in range(9):
            dos.cpu.mem_write(DATA, struct.pack("<hh", x, y))
            result, _ = dos.run("lordsCurmv0", 0, DATA >> 4, 2, DATA >> 4, key)
            a, b = I16(x), I16(y)
            returned = lib.w2d_lordsCurmv0(ct.byref(a), ct.byref(b), key)
            assert (result & 0xff, *struct.unpack("<hh", dos.cpu.mem_read(DATA, 4))) == (returned, a.value, b.value)
            checks += 1
    return checks


def verify_checksums(dos, lib):
    data = bytes((i * 53 + (i >> 6)) & 255 for i in range(65536))
    native = (U8 * len(data)).from_buffer_copy(data)
    dos.cpu.mem_write(DATA, data)
    checks = 0
    for off, size in [(0, n) for n in (0, 1, 2, 3, 4, 7, 8, 255, 256, 257, 511, 512, 513, 65535, 65536, 65540)] + [(1, 11), (65532, 1028)]:
        ax, dx = dos.run("xDataCRC32", off, DATA >> 4, size, size >> 16)
        assert dx << 16 | ax == lib.w2d_xDataCRC32(native, off, size), (off, size)
        checks += 1
    # The internal helper receives pointers to the count and accumulator.
    for off, size, seed in ((1, 3, 7), (1, 19, 0xaa112233), (0, 513, 0x80000000), (65532, 16, 0)):
        dos.cpu.mem_write(STACK + 32, struct.pack("<HI", size, seed))
        ax, dx = dos.run("xorChecksumWords", off, DATA >> 4, 32, STACK >> 4, 34, STACK >> 4)
        expected = lib.w2d_xorChecksumWords(native, off, size, seed)
        assert dx << 16 | ax == expected == struct.unpack("<I", dos.cpu.mem_read(STACK + 34, 4))[0]
        checks += 1
    for sizes in ((), (1,), (3, 4, 3), (256, 256, 3), (255, 7, 253), (256, 13), (2, 2, 2)):
        chunks = []
        pos = 0
        for n in sizes:
            chunks.append(data[pos:pos + n])
            pos += n
        chunks.append(b"")
        dos.pending = list(chunks)
        ax, dx = dos.run("xHandleCRC32", 43)
        assert not dos.pending
        native_reads = []
        @READ
        def read(_, out, cap):
            native_reads.append(cap)
            chunk = chunks.pop(0)
            ct.memmove(out, chunk, len(chunk))
            return len(chunk)
        assert dx << 16 | ax == lib.w2d_xHandleCRC32(None, read)
        assert not chunks and native_reads == [256] * (len(sizes) + 1)
        checks += 1
    return checks


def verify_palette(dos, lib):
    cases = [(0, 0, (0, 0, 0)), (254, 2, (63, 32, 0)), (0, 256, (17, 31, 62)),
             (0, 3, (32767, -32768, 255)), (17, 73, (1, 63, 0))]
    for first, count, tint in cases:
        dos.input_rgb = bytes((i * 17 + 13) & 255 for i in range(count * 3))
        dos.events = []
        dos.result_rgb = None
        dos.run("xFadePortionToColor", first, count, *tint)
        emitted, events = [], []
        @COLORS
        def load(_, start, n, target):
            events.append(("get_palette", start, n))
            ct.memmove(target, dos.input_rgb, len(dos.input_rgb))
        @COLORS
        def submit(_, start, n, source):
            events.append(("submit_palette", start, n))
            emitted.append(ct.string_at(source, n * 3))
        driver = Palette(None, load, submit)
        lib.w2d_xFadePortionToColor(ct.byref(driver), first, count, *tint)
        assert dos.events == events == [("get_palette", first, count), ("submit_palette", first, count)]
        assert emitted == [dos.result_rgb]
    return len(cases)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("library", type=Path, help="native warlords2_deluxe_probe DLL/shared library")
    parser.add_argument("--research", type=Path, required=True, help="Warlords 2 research directory")
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit("Run Python without -O to enable comparisons.")
    lib = native_library(args.library)
    for version in EDITIONS:
        dos = Original(args.research, version)
        movement = verify_movement(dos, lib)
        checksums = verify_checksums(dos, lib)
        palette = verify_palette(dos, lib)
        print(f"{version}: {movement} movement, {checksums} checksum and {palette} palette comparisons passed")


if __name__ == "__main__":
    main()
