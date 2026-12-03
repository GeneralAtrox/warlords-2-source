"""Replay the original BIOS clock and VGA palette on all six Deluxe releases."""

import argparse
import ctypes as ct
from pathlib import Path
import struct
import tempfile

from unicorn import UC_HOOK_INTR, UC_HOOK_INSN
from unicorn.x86_const import (
    UC_X86_INS_IN,
    UC_X86_INS_OUT,
    UC_X86_REG_AX,
    UC_X86_REG_BX,
    UC_X86_REG_CX,
    UC_X86_REG_DX,
    UC_X86_REG_DS,
)

from verify_originals import DATA, EDITIONS, Original


class Slot(ct.Structure):
    _fields_ = [
        ("active", ct.c_uint8),
        ("frame", ct.c_uint8),
        ("count", ct.c_uint8),
        ("delay", ct.c_int8),
        ("first", ct.c_int16),
        ("length", ct.c_int16),
        ("last", ct.c_uint32),
        ("sequence", ct.c_uint8 * 48),
    ]


class Cycles(ct.Structure):
    _fields_ = [("slots", Slot * 8), ("enabled", ct.c_uint8), ("map_first", ct.c_int16 * 3)]


Palette = ct.c_uint8 * 1024
Rows = (ct.c_int16 * 3) * 3


def check_game(research, edition, lib):
    game = Original(research, edition, checksum_and_fade_services=False)
    cpu = game.cpu
    ds = cpu.reg_read(UC_X86_REG_DS) * 16

    def entry(name):
        seg, off = game.entries[name]
        return seg * 16 + off

    def word(pos):
        return int.from_bytes(cpu.mem_read(pos, 2), "little")

    def far(site):
        assert cpu.mem_read(site, 1) == b"\x9a"
        return 16 * word(site + 3) + word(site + 1)

    def near(site):
        assert cpu.mem_read(site, 1) == b"\xe8"
        return site + 3 + int.from_bytes(cpu.mem_read(site + 1, 2), "little", signed=True)

    update, add = entry("xUpdateColorCycle"), entry("xAddGroupColorCycle")
    start = entry("startMapColorCycles")
    assert far(start + 11) == far(start + 0x3E) == add
    assert ct.sizeof(Slot) == 60
    assert cpu.mem_read(add + 0x51, 2) == b"\xc6\x06"
    slots, enabled = ds + word(add + 0xE), ds + word(add + 0x53)
    config, retained = ds + word(start + 0x1E), ds + word(start + 0x55)
    state, palette = Cycles(), Palette()
    for i in range(3):
        state.map_first[i] = -1
    cpu.mem_write(slots, bytes(480))
    cpu.mem_write(enabled, b"\0")
    cpu.mem_write(retained, b"\xff" * 6)
    dac = bytearray((i * 13 + i // 7) % 64 for i in range(768))
    palette[:] = dac + bytes(range(256))
    # Select Fastgraph's VGA driver for _fg_getdacs/_fg_setdacs and _fg_palette.
    get_dacs = far(near(update + 0x108) + 0xD)
    set_rgb = far(near(update + 0xB2) + 0xF)
    assert cpu.mem_read(get_dacs + 4, 2) == b"\x80\x3e"
    assert cpu.mem_read(set_rgb + 0x11, 2) == b"\x8b\x36"
    cpu.mem_write(ds + word(get_dacs + 6), b"\x13")
    cpu.mem_write(ds + word(set_rgb + 0x13), struct.pack("<H", 2 * 19))
    port_read = port_write = tick = 0

    def input_port(_, port, width, user):
        nonlocal port_read
        assert width == 1
        if port == 0x3DA:
            return 8
        assert port == 0x3C9
        value = dac[port_read]
        port_read = (port_read + 1) % 768
        return value

    def output_port(_, port, width, value, user):
        nonlocal port_read, port_write
        assert width == 1
        if port == 0x3C7:
            port_read = value * 3
        elif port == 0x3C8:
            port_write = value * 3
        else:
            assert port == 0x3C9
            dac[port_write] = value & 63
            port_write = (port_write + 1) % 768

    def bios(machine, interrupt, _):
        ax = machine.reg_read(UC_X86_REG_AX)
        if interrupt == 0x1A and ax >> 8 == 0:
            machine.reg_write(UC_X86_REG_CX, tick >> 16)
            machine.reg_write(UC_X86_REG_DX, tick & 0xFFFF)
            machine.reg_write(UC_X86_REG_AX, 0)
        else:
            assert interrupt == 0x10 and ax == 0x1010, (interrupt, hex(ax))
            color = machine.reg_read(UC_X86_REG_BX) * 3
            cx, dx = machine.reg_read(UC_X86_REG_CX), machine.reg_read(UC_X86_REG_DX)
            dac[color : color + 3] = bytes((dx >> 8 & 63, cx >> 8 & 63, cx & 63))

    cpu.hook_add(UC_HOOK_INTR, bios)
    cpu.hook_add(UC_HOOK_INSN, input_port, None, 1, 0, UC_X86_INS_IN)
    cpu.hook_add(UC_HOOK_INSN, output_port, None, 1, 0, UC_X86_INS_OUT)
    compared = 0

    def compare(name, args=(), native_args=None):
        nonlocal compared
        game.run(name, *args)
        getattr(lib, "w2d_" + name)(ct.byref(state), *(args if native_args is None else native_args))
        assert bytes(state.slots) == cpu.mem_read(slots, 480), (edition, name, tick, "slots")
        assert state.enabled == cpu.mem_read(enabled, 1)[0], (edition, name, "enabled")
        assert bytes(state.map_first) == cpu.mem_read(retained, 6)
        assert bytes(palette) == dac + bytes(range(256)), (edition, name, tick, "palette")
        compared += 1

    for config_rows in (
        ((-1, 0, 0), (19, 2, 2), (-1, 0, 0)),
        ((146, 14, 3), (179, 4, 4), (-1, 0, 0)),
        ((146, 14, 1), (146, -5, 2), (240, -16, -1)),
    ):
        rows = Rows(*config_rows)
        cpu.mem_write(config, bytes(rows))
        compare("startMapColorCycles", (), (ct.byref(rows),))
        for tick in (0, 1, 2, 3, 4, 4, 5, 9, 1000, 0x1800AF, 0, 2, 4):
            compare("xUpdateColorCycle", (), (ct.byref(palette), ct.c_uint32(tick)))
        compare("stopMapColorCycles")
    for first, length, delay in ((0, -1, 0), (0, 256, 2), (0, -256, 2), (252, 4, 127), (137, -7, 3)):
        compare("xAddGroupColorCycle", (first, length, delay))
    for count in (16, 1, 5, 3):
        data = bytes((i * 19 + count) & 255 for i in range(count * 3))
        cpu.mem_write(DATA, data)
        sequence = (ct.c_uint8 * len(data)).from_buffer_copy(data)
        compare("xAddSingleColorCycle", (count, -1, count, 0, DATA >> 4), (count, -1, count, sequence))
    for tick in (*range(110), 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, 0, 1):
        compare("xUpdateColorCycle", (), (ct.byref(palette), ct.c_uint32(tick)))
    for first in (0, 16, 1, 19, 137, 252, 5, 3):
        compare("xStopColorCycle", (first,))
    compare("xStopAllColorCycle")
    compare("xUpdateColorCycle", (), (ct.byref(palette), ct.c_uint32(99)))
    # The original add-group route preserves a previous sequence in a reused slot.
    data = bytes(range(12))
    cpu.mem_write(DATA, data)
    compare(
        "xAddSingleColorCycle",
        (45, 0, 4, 0, DATA >> 4),
        (45, 0, 4, (ct.c_uint8 * 12).from_buffer_copy(data)),
    )
    compare("xStopColorCycle", (45,))
    compare("xAddGroupColorCycle", (46, 1, 0))
    tick = 10
    compare("xUpdateColorCycle", (), (ct.byref(palette), ct.c_uint32(tick)))
    return compared


def check_files(lib, install):
    def load(root, scenario, terrain):
        cycles, palette = Cycles(), Palette()
        ok = lib.w2d_loadMapColorCycles(
            ct.byref(cycles), ct.byref(palette), str(root).encode(), scenario.encode(), terrain.encode()
        )
        return ok, [(s.first, s.length, s.delay) for s in cycles.slots if s.active], bytes(palette)

    default = [(137, -7, 3)]
    for scenario, terrain, extra in (
        ("ERYTHEA", "GRASS", []),
        ("CIVILWR", "CASTLE", [(146, 14, 1)]),
        ("SPIDER", "CAVERN", [(146, 14, 2)]),
        ("TOMB", "DUNGEON", [(146, 14, 3), (179, 4, 4)]),
    ):
        ok, slots, _ = load(install, scenario, terrain)
        assert ok and slots == default + extra
    with tempfile.TemporaryDirectory() as temp:
        path = Path(temp)
        sc, terr = path / "SCENARIO" / "TEST", path / "TERRAIN" / "TEST"
        sc.mkdir(parents=True)
        terr.mkdir(parents=True)
        colors = bytes(i % 64 for i in range(768))
        (terr / "ANIM.PAL").write_text("150,-6,2\n")
        (terr / "W2DELUXE.PAL").write_bytes(colors)
        (sc / "ANIM.PAL").write_text("4,7,1\n-1,0,0\n12,4,8\n")
        assert load(path, "TEST", "TEST") == (1, default + [(150, -6, 2)], colors + bytes(256))
        override = colors[::-1] + bytes(range(256))
        (sc / "W2DELUXE.PAL").write_bytes(override)
        assert load(path, "TEST", "TEST") == (1, default + [(4, 7, 1)], override)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("library", "research", "install"):
        parser.add_argument(arg, type=Path)
    args = parser.parse_args()
    lib = ct.CDLL(str(args.library.resolve()))
    for version in EDITIONS:
        count = check_game(args.research, version, lib)
        print(
            version,
            count,
            "original cycle calls matched all slots, map registrations and palette colours",
        )
    check_files(lib, args.install)
