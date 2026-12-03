"""Execute the Classic picture loader, tile blitter and palette setters from each release."""

import argparse
import csv
import ctypes as ct
from hashlib import sha256
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile

from unicorn import Uc, UC_ARCH_X86, UC_MODE_16, UC_HOOK_CODE, UC_HOOK_INTR, UC_HOOK_INSN
from unicorn.x86_const import (
    UC_X86_INS_OUT,
    UC_X86_REG_AX,
    UC_X86_REG_BX,
    UC_X86_REG_CX,
    UC_X86_REG_CS,
    UC_X86_REG_DS,
    UC_X86_REG_DX,
    UC_X86_REG_EFLAGS,
    UC_X86_REG_FPCW,
    UC_X86_REG_IP,
    UC_X86_REG_SP,
    UC_X86_REG_SS,
)

from compare_dos import VERSIONS


class Picture(ct.Structure):
    _fields_ = [
        ("width", ct.c_uint16),
        ("height", ct.c_uint16),
        ("stride", ct.c_uint16),
        ("planes", ct.POINTER(ct.c_uint8) * 4),
    ]


HERE = Path(__file__).resolve().parents[1]
SRC, HEAP, STACK, END = 0x9000, 0xD000, 0xE000, 0xF000
COLOR = ct.CFUNCTYPE(None, ct.c_void_p, ct.c_int, ct.c_uint8, ct.c_uint8, ct.c_uint8)


def rows(path):
    with path.open(encoding="utf-8-sig") as stream:
        return list(csv.DictReader(stream, delimiter="\t"))


class Machine:
    def __init__(self, root, version):
        self.edition = {"1.02": 0, "1.11": 1, "1.02a": 2}[version]
        folder = root / "decompilation" / ("classic-" + version)
        info = json.loads((folder / "layout.json").read_text())
        directory, expected = VERSIONS[version]
        exe = (root / "references/local-builds" / directory / "WARLORD2.EXE").read_bytes()
        flat = (folder / "analysis.exe").read_bytes()
        assert sha256(exe).hexdigest() == expected and sha256(flat).hexdigest() == info["flat_sha256"]
        header = struct.unpack_from("<H", flat, 8)[0] * 16
        self.cpu = cpu = Uc(UC_ARCH_X86, UC_MODE_16)
        cpu.mem_map(0, 1 << 20)
        assert len(flat) - header < SRC * 16
        cpu.mem_write(0, flat[header:])
        self.ds = int(info["dgroup"], 16) - 0x1000
        cpu.reg_write(UC_X86_REG_FPCW, 0x037F)
        self.entries = {}
        index = {r["address"]: r for r in rows(folder / "functions.tsv")}
        for r in rows(HERE / "name-map.tsv"):
            if r["edition"] == version:
                name = r["name"].removeprefix("w2c_")
                seg, off = (int(s, 16) for s in r["address"].split(":"))
                self.entries[name] = (seg - 0x1000, off)
                if "map_picture_dos.py" in r["verification"]:
                    ent = index[r["address"]]
                    pos = int(ent["original_file_offset"], 16)
                    size = int(ent["body_bytes"])
                    assert sha256(exe[pos : pos + size]).hexdigest() in r["evidence"]
        self.files = {}
        self.colors = []
        self.file = None
        self.read_pos = 0
        self.reads = 0
        loader = self.at("loadPackedPicture")
        later = version != "1.02"
        assert self.far(loader + (0x170 if later else 0x168)) == self.at("decodePicturePlanes")
        self.hook(self.far(loader + 0x31), self.open_file)
        self.hook(self.far(loader + 0x50), self.read_file)
        self.hook(self.far(loader + 0x61), self.make_picture)
        self.hook(self.far(loader + 0x81), lambda: None)
        self.hook(self.far(loader + (0xEA if later else 0xE2)), self.allocate_buffer)
        self.hook(self.far(loader + (0xFA if later else 0xF2)), self.lock)
        self.hook(self.far(loader + (0x17C if later else 0x174)), lambda: None)
        self.hook(self.far(loader + (0x1BC if later else 0x1AC)), lambda: None)
        self.hook(self.far(loader + (0x188 if later else 0x180)), self.close_file)
        cpu.hook_add(UC_HOOK_INTR, self.interrupt)

    def at(self, name):
        s, o = self.entries[name]
        return s * 16 + o

    def word(self, at):
        return struct.unpack("<H", self.cpu.mem_read(at, 2))[0]

    def far(self, at):
        assert self.cpu.mem_read(at, 1) == b"\x9a"
        return 16 * self.word(at + 3) + self.word(at + 1)

    def args(self, count):
        return struct.unpack(
            "<" + "H" * count,
            self.cpu.mem_read(STACK * 16 + self.cpu.reg_read(UC_X86_REG_SP) + 4, 2 * count),
        )

    def hook(self, at, fn):
        self.cpu.mem_write(at, b"\xcb")
        self.cpu.hook_add(UC_HOOK_CODE, lambda *_: fn(), begin=at, end=at)

    def open_file(self):
        off, seg, mode = self.args(3)
        name = (
            bytes(self.cpu.mem_read(seg * 16 + off, 96))
            .split(b"\0", 1)[0]
            .decode("ascii")
            .replace("\\", "/")
            .upper()
        )
        self.file = self.files.get(name)
        self.read_pos = 0
        self.cpu.reg_write(UC_X86_REG_AX, 17 if self.file is not None else 0xFFFF)

    def read(self, handle, offset, segment, count):
        assert handle == 17 and self.file is not None
        part = self.file[self.read_pos : self.read_pos + count]
        self.read_pos += len(part)
        self.reads += 1
        if part:
            self.cpu.mem_write(segment * 16 + offset, part)
        self.cpu.reg_write(UC_X86_REG_AX, len(part))

    def read_file(self):
        self.read(*self.args(4))

    def close_file(self):
        assert self.args(1) == (17,)
        self.file = None

    def interrupt(self, cpu, number, _):
        ax = cpu.reg_read(UC_X86_REG_AX)
        if number == 0x21 and ax >> 8 == 0x3F:
            self.read(
                cpu.reg_read(UC_X86_REG_BX),
                cpu.reg_read(UC_X86_REG_DX),
                cpu.reg_read(UC_X86_REG_DS),
                cpu.reg_read(UC_X86_REG_CX),
            )
            cpu.reg_write(UC_X86_REG_EFLAGS, cpu.reg_read(UC_X86_REG_EFLAGS) & ~1)
        elif number == 0x10 and ax == 0x1010:
            cx, dx = cpu.reg_read(UC_X86_REG_CX), cpu.reg_read(UC_X86_REG_DX)
            self.colors.append((cpu.reg_read(UC_X86_REG_BX), dx >> 8, cx >> 8, cx & 255))
        else:
            raise AssertionError((number, hex(ax), hex(cpu.reg_read(UC_X86_REG_IP))))

    def make_picture(self):
        offset, segment, width, height = self.args(4)
        assert (width, height) == struct.unpack_from("<HH", self.file, 2)
        self.descriptor(segment * 16 + offset, width, height)
        self.cpu.reg_write(UC_X86_REG_AX, 1)

    def descriptor(self, at, width, height, offset=0):
        descriptor = bytearray(59)
        struct.pack_into("<5H", descriptor, 0, width, height, width, height, (width + 15) // 16)
        descriptor[0x34] = 4
        for i in range(4):
            for base in (0xA, 0x1A):
                struct.pack_into("<HH", descriptor, base + 4 * i, offset, SRC + i * 0x1000)
        self.cpu.mem_write(at, bytes(descriptor))

    def allocate_buffer(self):
        assert self.args(1) == (2048,)
        self.cpu.reg_write(UC_X86_REG_AX, 0x2000)
        self.cpu.reg_write(UC_X86_REG_DX, HEAP)

    def lock(self):
        off, seg = self.args(2)
        self.cpu.reg_write(UC_X86_REG_AX, off)
        self.cpu.reg_write(UC_X86_REG_DX, seg)

    def run(self, name, *args):
        cpu = self.cpu
        seg, off = self.entries[name]
        for reg, value in (
            (UC_X86_REG_CS, seg),
            (UC_X86_REG_SS, STACK),
            (UC_X86_REG_SP, 0xE000),
            (UC_X86_REG_DS, self.ds),
        ):
            cpu.reg_write(reg, value)
        cpu.mem_write(STACK * 16 + 0xE000, struct.pack("<" + "H" * (2 + len(args)), 0, END, *args))
        cpu.emu_start(seg * 16 + off, END * 16, count=3000000)
        assert cpu.reg_read(UC_X86_REG_CS) == END and cpu.reg_read(UC_X86_REG_IP) == 0, name
        assert cpu.reg_read(UC_X86_REG_SP) == 0xE004
        return cpu.reg_read(UC_X86_REG_AX)


def plane_digest(data):
    value = 2166136261
    for ch in data:
        value = ((value ^ ch) * 16777619) & 0xFFFFFFFF
    return f"{value:08x}"


def compare_files(d, lib, install, fixture_results=None):
    native = Picture()
    art = sorted(install.rglob("*.PCK"))
    assert art and any(f.name.upper() == "SCENERY0.PCK" for f in art)
    try:
        for f in art:
            relative = f.relative_to(install).as_posix().upper()
            data = f.read_bytes()
            directory, _, name = relative.rpartition("/")
            directory = (directory + "/" if directory else "").encode()
            d.cpu.mem_write(HEAP * 16 + 0x400, directory + b"\0")
            d.cpu.mem_write(HEAP * 16 + 0x480, name.encode() + b"\0")
            d.files = {relative: data}
            width, height = struct.unpack_from("<HH", data, 2)
            size = (width + 15) // 16 * 2 * height
            for i in range(4):
                d.cpu.mem_write((SRC + i * 0x1000) * 16, bytes(size) + b"END!")
            assert d.run("loadPackedPicture", 0, HEAP, 0x400, HEAP, 0x480, HEAP) == 1
            assert d.file is None and lib.w2c_loadPackedPicture(ct.byref(native), str(f).encode())
            assert (native.width, native.height, native.stride) == (
                width,
                height,
                (width + 15) // 16 * 2,
            )
            digests = []
            for i in range(4):
                expected = bytes(d.cpu.mem_read((SRC + i * 0x1000) * 16, size + 4))
                assert expected == ct.string_at(native.planes[i], size) + b"END!", (relative, i)
                if fixture_results is not None:
                    digests.append(plane_digest(expected[:-4]))
            if fixture_results is not None:
                fixture_results.append((f, " ".join([str(width), str(height), *digests])))
    finally:
        lib.w2c_releasePicture(ct.byref(native))
    return len(art)


def compare_dos_build(probe, results):
    dosbox = os.environ.get("DOSBOX") or shutil.which("dosbox")
    if not dosbox:
        raise SystemExit("Set DOSBOX to the path of your DOSBox executable.")
    with tempfile.TemporaryDirectory() as temp:
        work = Path(temp)
        shutil.copyfile(probe, work / "PICCHK.EXE")
        commands = ["@echo off"]
        for i, (path, _) in enumerate(results):
            name = f"P{i:03d}.PCK"
            shutil.copyfile(path, work / name)
            commands.append(f"PICCHK {name} >> RESULT.TXT")
            commands.append("if errorlevel 1 goto done")
        commands.append(":done")
        (work / "CHECK.BAT").write_bytes(("\r\n".join(commands) + "\r\n").encode("ascii"))
        config = work / "dosbox.conf"
        config.write_text(
            "[sdl]\nfullscreen=false\n[cpu]\ncycles=max\n[mixer]\nnosound=true\n"
            "[autoexec]\nmount c .\nc:\ncall CHECK.BAT\nexit\n",
            encoding="ascii",
        )
        subprocess.run(
            [dosbox, "-conf", str(config)],
            cwd=work,
            check=True,
            capture_output=True,
            timeout=120,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
            env=dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy"),
        )
        lines = (work / "RESULT.TXT").read_text("ascii").splitlines()
        assert len(lines) == len(results), (len(lines), len(results))
        for line, (path, expected) in zip(lines, results):
            assert line == expected, (path, line, expected)


def compare_tiles(d, lib, install):
    draw = d.at("copyMapTile")
    seg, offset = d.entries["copyMapTile"]
    d.entries["installTileCopier"] = (seg, offset + 0x248)
    d.run("installTileCopier")
    assert d.cpu.mem_read(draw + 0x62, 2) == b"\x8a\x0e"
    d.cpu.mem_write(d.ds * 16 + d.word(draw + 0x64), b"\x03")
    writes = []
    d.cpu.hook_add(
        UC_HOOK_INSN,
        lambda _, port, size, val, __: writes.append((port, size, val)),
        None,
        1,
        0,
        UC_X86_INS_OUT,
    )
    ports = [
        entry for i in range(4) for entry in ((0x3CE, 2, (i << 8) | 4), (0x3C4, 2, (0x100 << i) | 2))
    ]
    sheets = [Picture(), Picture()]
    view = Picture()
    try:
        for i, sheet in enumerate(sheets):
            assert lib.w2c_loadPackedPicture(
                ct.byref(sheet), str(install / f"TERRAIN0/SCENERY{i}.PCK").encode()
            )
            assert (sheet.width, sheet.height) == (640, 240)
            for plane in range(4):
                d.cpu.mem_write(
                    (SRC + plane * 0x1000) * 16 + i * 19200, ct.string_at(sheet.planes[plane], 19200)
                )
            d.descriptor(HEAP * 16 + i * 64, 640, 240, i * 19200)
        assert lib.w2c_createPicture(ct.byref(view), 360, 360)
        size = view.height * view.stride
        dest = 0xA000
        d.descriptor(HEAP * 16 + 128, 360, 360, dest)
        for plane in range(4):
            d.cpu.mem_write((SRC + plane * 0x1000) * 16 + dest - 4, b"HEAD" + bytes(size) + b"TAIL")

        def compare_draw(tile, sx, sy, dx, dy, overlap=False):
            which = tile // 96
            writes.clear()
            d.run("copyMapTile", 128 if overlap else which * 64, HEAP, sx, sy, 128, HEAP, dx, dy)
            assert writes == ports
            lib.w2c_copyMapTile(
                d.edition, ct.byref(view if overlap else sheets[which]), sx, sy, ct.byref(view), dx, dy
            )

        def check_view():
            for i in range(4):
                result = bytes(d.cpu.mem_read((SRC + i * 0x1000) * 16 + dest - 4, size + 8))
                assert result == b"HEAD" + ct.string_at(view.planes[i], size) + b"TAIL", i

        for tile in range(192):
            compare_draw(tile, tile % 16 * 40, (tile % 96) // 16 * 40, tile % 9 * 40, tile // 9 % 9 * 40)
            check_view()
        # In-place overlap, downwards movement, and x coordinates between bytes.
        for sx, sy, dx, dy in ((0, 0, 8, 0), (40, 40, 32, 40), (80, 80, 80, 81), (71, 24, 103, 30)):
            compare_draw(0, sx, sy, dx, dy, True)
            check_view()
        for name in ("DRAGON", "ERYTHEA", "HADESHA", "ISLADIA", "SORCERY", "TUTORIA"):
            (path,) = install.rglob(name + ".MAP")
            tiles = struct.unpack("<17472H", path.read_bytes())
            for y in range(9):
                for x in range(9):
                    tile = tiles[(73 + y) * 112 + 51 + x] & 255
                    compare_draw(tile, tile % 16 * 40, (tile % 96) // 16 * 40, x * 40, y * 40)
            check_view()
    finally:
        for picture in [*sheets, view]:
            lib.w2c_releasePicture(ct.byref(picture))


def compare_palette(d, lib, install):
    for mode, name in ((0, "STANDARD.PAL"), (1, "TERRAIN0/WAR2.PAL"), (2, "BLACK.PAL")):
        data = (install / name).read_bytes()
        d.files = {name: data}
        d.colors.clear()
        d.run("setGamePalette", mode)
        actual = []
        callback = COLOR(lambda _, idx, r, g, b: actual.append((idx, r, g, b)))
        assert lib.w2c_setGamePalette(str(install).encode(), 0, mode, callback, None)
        assert len(actual) == 16 and d.colors == actual, (d.colors, actual)
    with tempfile.TemporaryDirectory() as temp:
        for block in range(7):
            entries = [tuple((16 * block + i + delta) % 100 for delta in (0, 27, 61)) for i in range(16)]
            file = b"".join(f"{r:02} {g:02} {b:02}\r\n".encode() for r, g, b in entries)
            (Path(temp) / "STANDARD.PAL").write_bytes(file)
            d.files = {"STANDARD.PAL": file}
            d.colors.clear()
            d.run("setGamePalette", 0)
            actual.clear()
            assert lib.w2c_setGamePalette(temp.encode(), 0, 0, callback, None)
            assert d.colors == actual, (block, d.colors, actual)


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    for arg in ("library", "research", "install"):
        p.add_argument(arg, type=Path)
    p.add_argument("--edition", choices=VERSIONS)
    p.add_argument("--dos-probe", type=Path, help="16-bit warlords2_classic_picture_test executable")
    a = p.parse_args()
    lib = ct.CDLL(str(a.library.resolve()))
    results = []
    for version in [a.edition] if a.edition else VERSIONS:
        d = Machine(a.research, version)
        count = compare_files(d, lib, a.install, results if a.dos_probe and not results else None)
        compare_tiles(d, lib, a.install)
        compare_palette(d, lib, a.install)
        print(
            version,
            count,
            "pictures, 192 tiles, 4 overlaps, 6 terrain views and all palette writes matched",
        )
    if a.dos_probe:
        compare_dos_build(a.dos_probe, results)
        print(len(results), "DOS-built pictures matched every original plane digest")
