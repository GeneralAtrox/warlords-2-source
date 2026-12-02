"""Compare Classic city income, hero income powers, troop upkeep and treasury changes."""

import argparse
import ctypes as ct
import hashlib
import struct
from pathlib import Path

from compare_dos import Point, VERSIONS
from production_dos import Round, army_bytes
from turn_dos import PT, TurnDOS, Item


def compare(dos, lib, path, mode, side):
    r = Round(dos, path, "shipped")
    r.rules.edition = int(dos.version == "1.11")
    r.rules.current_side = side
    r.write_word(0x110, side)
    e = r.turn.economy
    items = (Item * 22)()
    for i, item in enumerate(items):
        row = 0xCE9 + 29 * i
        item.name = bytes(r.source[row : row + 20]).split(b"\0")[0]
        item.power, item.amount, item.location, item.carrier = struct.unpack_from("<bbbh", r.source, row + 20)
        if mode != "shipped" and i < 8:
            item.location = 3
            item.carrier = (0, 1, 3, 0, 6, 0, 1, 3)[i]
            item.power = 6 if i == 5 else 7
            item.amount = (4, 13, -4, 6, 7, -20, -9, 1)[i]
        dos.cpu.mem_write(
            dos.map_data + row,
            bytes(r.source[row : row + 20])
            + struct.pack("<bbbh", item.power, item.amount, item.location, item.carrier),
        )
    e.items = items
    if mode != "shipped":
        for i, city in enumerate(r.cities):
            city.owner = (2, 2, 5, 0, 1, 15, 5, 7)[i % 8]
            dos.cpu.mem_write(dos.map_data + 0x157D + 65 * i + 21, bytes((city.owner,)))
        for i, (owner, kind, x, y, cost, flags) in enumerate(
            [
                (2, 28, 4, 6, 2, 0x1000),
                (2, 28, 7, 13, 5, 0),
                (0, 4, -1, -1, 6, 0),
                (5, 28, 5, 5, 1, 0),
                (2, 1, 4, -1, 10, 0),
                (2, 2, 15, 6, 9, 0x1000),
                (7, 28, -1, -1, 9, 0),
                (15, 9, 12, 23, 9, 0),
                (0, 8, 1, 4, 3, 0),
            ]
        ):
            a = r.armies[i]
            a.owner, a.type, a.position, a.upkeep, a.flags = owner, kind, Point(x, y), cost, flags
        r.world.army_count = 9
        r.write_word(0x181, 9)
        dos.cpu.mem_write(dos.pool_seg * 16 + dos.pool_off, b"".join(map(army_bytes, r.armies)))
    if mode in ("cap", "overflow", "debt"):
        r.turn.gold[side] = {"cap": 29999, "overflow": 32765, "debt": 1}[mode]
        r.write_word(0x185 + 20 * side, r.turn.gold[side])
        for i, city in enumerate(r.cities):
            r.queues[i].income = -50 if mode == "debt" else 50
            r.write_word(0x157D + 65 * i + 42, r.queues[i].income)
    scratch = dos.ds * 16 + dos.word(dos.location("originalInventory") + 0xF)
    for i in range(30):
        e.carried[i] = 999
        e.names[i].value = b"test-inventory-tail"
    e.count = 19
    dos.cpu.mem_write(scratch, struct.pack("<h", e.count))
    dos.cpu.mem_write(scratch + 14, bytes(e.names))
    dos.cpu.mem_write(scratch + 0x3CE, bytes(e.carried))
    dos.run("countCitiesOwned")
    lib.w2c_countCitiesOwned(ct.byref(r.turn))
    dos.run("applyIncome", instruction_limit=3000000)
    lib.w2c_applyIncome(ct.byref(r.turn))
    identity = (dos.version, path.parent.name, mode, side)
    assert bytes(e.income) == dos.cpu.mem_read(dos.income, 16), (identity, "income", list(e.income))
    assert bytes(e.upkeep) == dos.cpu.mem_read(dos.upkeep, 16), (identity, "upkeep")
    assert bytes(r.turn.cities_owned) == dos.cpu.mem_read(dos.owned, 16), (identity, "city counts")
    assert list(r.turn.gold) == [dos.word(dos.map_data + 0x185 + 20 * i) for i in range(8)], (
        identity,
        "gold",
        list(r.turn.gold),
    )
    assert e.count == dos.word(scratch), (identity, "inventory count", e.count, dos.word(scratch))
    assert bytes(e.carried) == dos.cpu.mem_read(scratch + 0x3CE, 60), (identity, "carried item indices")
    assert bytes(e.names) == dos.cpu.mem_read(scratch + 14, 960), (identity, "carried item names")
    return r.turn.gold[side]


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("library", "research", "install"):
        parser.add_argument(arg, type=Path)
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    lib = ct.CDLL(str(args.library.resolve()))
    for f in (lib.w2c_countCitiesOwned, lib.w2c_applyIncome):
        f.argtypes, f.restype = [PT], None
    names = ("TUTORIA", "DRAGON", "ERYTHEA", "HADESHA", "ISLADIA", "RANDOM", "SORCERY")
    for v, (directory, digest) in VERSIONS.items():
        binary = (args.research / "references/local-builds" / directory / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(binary).hexdigest() == digest
        dos = TurnDOS(binary, v, args.research / "decompilation" / ("classic-" + v))
        count = 0
        for name in names:
            for mode in ("shipped", "heroes", "cap", "overflow", "debt"):
                for side in range(8):
                    balance = compare(dos, lib, args.install / name / (name + ".SCN"), mode, side)
                    count += 1
                    if name == "TUTORIA" and mode == "overflow" and side == 2:
                        assert balance == (30000 if v == "1.11" else 0)
        print(f"Classic {v}: {count} treasury checks, including original hero inventories and overflow.")
