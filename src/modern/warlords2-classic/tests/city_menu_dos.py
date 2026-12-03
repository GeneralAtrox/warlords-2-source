"""Compare human city production commands with each original Classic executable."""

import argparse
import csv
import ctypes as ct
import hashlib
import struct
from pathlib import Path

from capstone import Cs, CS_ARCH_X86, CS_MODE_16
from unicorn import Uc, UC_ARCH_X86, UC_MODE_16
from unicorn.x86_const import UC_X86_REG_CS, UC_X86_REG_DS, UC_X86_REG_SS, UC_X86_REG_SP

from compare_dos import VERSIONS, WORD
from production_dos import Production

CS, DS, SS, RETURN = 0x3000, 0x8000, 0x9000, 0xA000
APPLY, CHOOSE, STOP = 0xFF, 0xC8, 0x185
SEGMENTS = {"1.02": "7087", "1.02a": "7054", "1.11": "7312"}


def word(data, pos):
    return struct.unpack_from("<H", data, pos)[0]


def compare(lib, research, edition):
    folder, digest = VERSIONS[edition]
    binary = (research / "references/local-builds" / folder / "WARLORD2.EXE").read_bytes()
    assert hashlib.sha256(binary).hexdigest() == digest
    with (research / "decompilation" / ("classic-" + edition) / "functions.tsv").open() as f:
        rows = {row["address"]: row for row in csv.DictReader(f, delimiter="\t")}
    base = int(rows[SEGMENTS[edition] + ":0000"]["original_file_offset"], 16)
    code = binary[base:base + 0x21D]
    cpu = Uc(UC_ARCH_X86, UC_MODE_16)
    cpu.mem_map(0, 1024 * 1024)
    cpu.mem_write(16 * CS, code)
    cpu.reg_write(UC_X86_REG_DS, DS)
    cpu.reg_write(UC_X86_REG_SS, SS)

    # The six far calls after the last city write hide/show the pointer, clear
    # a drawing rectangle, and repaint the panel. Keep both local calls intact.
    disasm = Cs(CS_ARCH_X86, CS_MODE_16)
    for start, end in ((APPLY, STOP), (STOP, len(code))):
        calls = [ins for ins in disasm.disasm(code[start:end], start) if ins.mnemonic == "lcall"]
        assert len(calls) == 6 and calls[0].address >= start + 0x53
        for ins in calls:
            ip, segment = struct.unpack_from("<HH", ins.bytes, 1)
            cpu.mem_write(16 * segment + ip, b"\xcb")

    city_index = 3
    city_global = word(code, 0xD0)
    selected_global = word(code, 0xF6)
    game_segment = word(code, 0xD8)
    assert code[0xCE:0xD0] == b"\x8b\x1e" and code[0xD7] == 0xB8 and code[0xF5] == 0xA3
    cpu.mem_write(16 * DS + city_global, struct.pack("<h", city_index))
    addr = game_segment * 16 + 0x157D + 65 * city_index
    records = bytes((i * 11 + 7) % 256 for i in range(65 * 3))
    start_addr = addr - 65

    def run(entry, arg):
        cpu.reg_write(UC_X86_REG_CS, CS)
        cpu.reg_write(UC_X86_REG_SP, 0xF000)
        cpu.mem_write(16 * SS + 0xF000, struct.pack("<3H", 0, RETURN, arg))
        cpu.emu_start(16 * CS + entry, 16 * RETURN, count=500)
        assert cpu.reg_read(UC_X86_REG_CS) == RETURN

    checked = 0
    for units in ((3, 9, 6, -1), (3, 9, 3, 11), (4, -1, -1, -1)):
        for highlighted in (3, 9, -1, 17):
            for entry, arg in [(APPLY, 0), (STOP, 0)] + [(CHOOSE, i) for i in range(4)]:
                original = bytearray(records)
                q = Production()
                q.units[:] = units
                q.time[:] = (1, 2, 3, 4)
                q.current, q.remaining, q.vectoring = 6, 5, 1
                q.target.x, q.target.y = 68, 81
                original[65 + 22:65 + 30] = struct.pack("<8b", *units, *q.time)
                original[65 + 44:65 + 46] = struct.pack("<2b", q.current, q.remaining)
                struct.pack_into("<3h", original, 65 + 49, q.vectoring, q.target.x, q.target.y)
                cpu.mem_write(start_addr, bytes(original))
                cpu.mem_write(16 * DS + selected_global, struct.pack("<h", highlighted))
                run(entry, arg)
                active = WORD(highlighted)
                if entry == APPLY:
                    lib.w2c_applyCityProductionChoice(ct.byref(q), active)
                elif entry == CHOOSE:
                    lib.w2c_selectCityProductionSlot(ct.byref(q), arg, ct.byref(active))
                else:
                    lib.w2c_stopCityProduction(ct.byref(q), ct.byref(active))
                original[65 + 44:65 + 46] = struct.pack("<2b", q.current, q.remaining)
                struct.pack_into("<3h", original, 65 + 49, q.vectoring, q.target.x, q.target.y)
                assert cpu.mem_read(start_addr, len(original)) == original, (edition, units, highlighted, entry, arg)
                assert cpu.mem_read(16 * DS + selected_global, 2) == struct.pack("<h", active.value)
                checked += 1
    print(edition, checked, "original city queue and production selection results matched")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("library", type=Path)
    parser.add_argument("research", type=Path)
    args = parser.parse_args()
    lib = ct.CDLL(str(args.library.resolve()))
    pqueue, pword = ct.POINTER(Production), ct.POINTER(WORD)
    lib.w2c_applyCityProductionChoice.argtypes = [pqueue, WORD]
    lib.w2c_selectCityProductionSlot.argtypes = [pqueue, WORD, pword]
    lib.w2c_stopCityProduction.argtypes = [pqueue, pword]
    for edition in VERSIONS:
        compare(lib, args.research, edition)
