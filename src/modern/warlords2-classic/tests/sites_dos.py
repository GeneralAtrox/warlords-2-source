"""Compare Classic's original scenario item, guardian and random-site startup."""

import argparse
import ctypes as ct
import csv
import hashlib
import struct
from pathlib import Path
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_AX
from startup_dos import StartDOS, Startup, Die, compare_opening
from production_dos import Round, army_bytes
from random_dos import Random, prepare
from turn_dos import Item
from army_movement_dos import Site
from compare_dos import STACK, Point, VERSIONS
from gameplay_dos import U8
from overlay_dos import load_overlay


class SiteSetup(ct.Structure):
    _fields_ = [
        ("sites", ct.POINTER(Site)),
        ("items", ct.POINTER(Item)),
        ("contents", ct.POINTER(U8)),
        ("guards", ct.POINTER(U8)),
        ("file", ct.POINTER(U8)),
        ("size", ct.c_size_t),
        ("rng", ct.POINTER(Random)),
    ]


class SitesDOS(StartDOS):
    def __init__(self, b, v, f):
        super().__init__(b, v, f)
        for n in ("setupRandomSites", "loadItemPool", "itemReserved", "markRichSites", "rankSiteGuardians"):
            if n in self.entries:
                end = self.entries[n][1] + 736 if n == "loadItemPool" else None
                load_overlay(self, b, f, n, end_ip=end)
        self.rng_state = prepare(self, b, f)
        edges = list(csv.DictReader((f / "calls.tsv").open(), delimiter="\t"))
        seg, ip = self.entries["loadItemPool"]
        calls = [e for e in edges if e["caller"] == f"{seg + 0x1000:04x}:{ip:04x}"]
        self.operations = {}
        for i, action in [
            (0, "format"),
            (1, "open"),
            (2, "read"),
            (3, "count"),
            *((j, "read") for j in range(4, 11)),
            (12, "close"),
        ]:
            e = calls[i]
            pc = 16 * seg + int(e["call_site"][5:], 16)
            assert self.cpu.mem_read(pc, 1) == bytes((0x9A,)), (i, e)
            self.cpu.mem_write(self.far_target(pc), bytes((0xCB,)))
            self.operations[pc] = action
            self.cpu.hook_add(UC_HOOK_CODE, self.file_operation, begin=pc, end=pc)

    def file_operation(self, cpu, pc, size, _):
        op = self.operations[pc]
        stack = 16 * STACK + cpu.reg_read(UC_X86_REG_SP)
        if op == "open":
            self.cursor = 0
            cpu.reg_write(UC_X86_REG_AX, 5)
        elif op == "count":
            # sscanf(header,"%d",&count) is a C runtime boundary. Only its output word is supplied.
            off, seg = struct.unpack("<HH", cpu.mem_read(stack + 8, 4))
            cpu.mem_write(16 * seg + off, struct.pack("<H", int(self.source_file[:2])))
            cpu.reg_write(UC_X86_REG_AX, 1)
        elif op == "read":
            fd, off, seg, n = struct.unpack("<4H", cpu.mem_read(stack, 8))
            assert fd == 5
            data = self.source_file[self.cursor : self.cursor + n]
            assert len(data) == n
            cpu.mem_write(16 * seg + off, data)
            self.cursor += n
            cpu.reg_write(UC_X86_REG_AX, n)


def compare(d, lib, path, army, seed, hidden):
    d.cpu.mem_write(d.map_data, path.read_bytes())
    r = Round(d, path, "shipped")
    n = r.word(0x80F)
    r.world.site_count = n
    r.rules.edition = {"1.02": 0, "1.02a": 2, "1.11": 1}[d.version]
    units = (U8 * len(army)).from_buffer_copy(army)
    d.cpu.mem_write(d.types, army)
    s = Startup(ct.pointer(r.turn), r.cities, (U8 * r.n)(), units, 0)
    sites = (Site * n)()
    items = (Item * 22)()
    data = (U8 * n)()
    guards = (U8 * n)()
    rng = Random()
    d.source_file = path.with_suffix(".ITM").read_bytes()
    item_file = (U8 * len(d.source_file)).from_buffer_copy(d.source_file)
    state = SiteSetup(sites, items, data, guards, item_file, len(d.source_file), ct.pointer(rng))
    for i, site in enumerate(sites):
        row = 0x811 + 31 * i
        site.position = Point(*struct.unpack_from("<hh", r.source, row))
        site.type, data[i], guards[i] = r.source[row + 24 : row + 27]
        site.rich, site.revealed_to = struct.unpack_from("<HH", r.source, row + 27)
    for i, it in enumerate(items):
        row = 0xCE9 + 29 * i
        ct.memmove(ct.addressof(it), bytes(r.source[row : row + 20]), 20)
        it.power, it.amount, it.location, it.carrier, it.x, it.y = struct.unpack_from(
            "<bbbhhh", r.source, row + 20
        )
    for i in range(8):
        r.turn.active[i] = r.word(0x137 + 2 * i)
        r.turn.home[i] = Point(r.word(0x189 + 20 * i), r.word(0x18B + 20 * i))
    d.cpu.mem_write(d.map_data + 0x137, bytes(r.turn.active))
    r.turn.hide_sites = hidden
    r.write_word(0x11E, hidden)
    struct.pack_into("<h", r.source, 0x11E, hidden)
    d.run("srand", seed)
    lib.w2c_srand(ct.byref(rng), seed)
    d.run("setupRandomSites", instruction_limit=22000000)
    expected = lib.w2c_setupRandomSites(ct.byref(s), ct.byref(state))
    identity = (d.version, path.stem, seed, hidden)
    assert expected == 1, identity
    assert d.cursor == len(d.source_file) and bytes(rng) == d.cpu.mem_read(d.rng_state, 4), (
        identity,
        "random",
        d.cursor,
        rng.state,
        struct.unpack("<I", d.cpu.mem_read(d.rng_state, 4))[0],
    )
    assert bytes(r.tiles) == d.cpu.mem_read(d.tile_base, 2 * 112 * 156), (identity, "map")
    for i, site in enumerate(sites):
        raw = struct.pack("<BBBHH", site.type, data[i], guards[i], site.rich, site.revealed_to)
        orig = bytes(d.cpu.mem_read(d.map_data + 0x811 + 31 * i + 24, 7))
        assert raw == orig, (identity, "site", i, raw, orig)
    for i, it in enumerate(items):
        raw = ct.string_at(ct.addressof(it), 20) + struct.pack(
            "<bbbhhh", it.power, it.amount, it.location, it.carrier, it.x, it.y
        )
        orig = bytes(d.cpu.mem_read(d.map_data + 0xCE9 + 29 * i, 29))
        assert raw == orig, (identity, "item", i, raw, orig)
    if d.version == "1.11":
        rich, distant, nearby = (U8 * 4)(), (U8 * 3)(), (U8 * 2)()
        lib.w2c_rankSiteGuardians(units, rich, distant, nearby, 4, 3, 2)
        for offset, table in ((0xD30, rich), (0xD34, distant), (0xD38, nearby)):
            assert bytes(table) == d.cpu.mem_read(d.ds * 16 + offset, len(table)), identity
    # Carry the same RNG and generated records into capital assignment, recruiting setup and the first order.
    for i, site in enumerate(sites):
        row = 0x811 + 31 * i
        struct.pack_into(
            "<BBBHH", r.source, row + 24, site.type, data[i], guards[i], site.rich, site.revealed_to
        )
    for i, it in enumerate(items):
        row = 0xCE9 + 29 * i
        r.source[row : row + 20] = ct.string_at(ct.addressof(it), 20)
        struct.pack_into(
            "<bbbhhh", r.source, row + 20, it.power, it.amount, it.location, it.carrier, it.x, it.y
        )
    r.rules.current_side = r.word(0x110)
    r.write_word(0x110, r.rules.current_side)
    r.world.army_count = 10
    r.write_word(0x181, 10)
    r.turn.round = 1
    r.write_word(0x135, 1)
    r.turn.neutral_level = r.word(0x11A)
    r.write_word(0x11A, r.turn.neutral_level)
    s.distribute = r.word(0x128)
    s.die = Die(lambda _, faces, adj: lib.w2c_dice(ct.byref(rng), 1, faces, adj))
    d.run("buildArmyMoveFlags")
    lib.w2c_buildArmyMoveFlags(units, r.traits)
    for routine in ("setupCapitals", "setupGarrisons"):
        d.run(routine, instruction_limit=16000000)
        getattr(lib, "w2c_" + routine)(ct.byref(s))
        assert bytes(rng) == d.cpu.mem_read(d.rng_state, 4), (identity, routine)
    for i, q in enumerate(r.queues):
        row = 0x157D + 65 * i
        r.source[row + 20] = s.defence[i]
        r.source[row + 21] = r.cities[i].owner
        for j, field in enumerate(("units", "time", "strength", "movement", "cost")):
            r.source[row + 22 + 4 * j : row + 26 + 4 * j] = bytes(getattr(q, field))
    r.check((identity, "seeded startup"))
    compare_opening(d, lib, r, path, r.word(0x11C))
    return sum(it.location == 2 for it in items), sum(site.rich for site in sites)


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    for n in ("library", "research", "install"):
        p.add_argument(n, type=Path)
    a = p.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    l = ct.CDLL(str(a.library.resolve()))
    for v, (folder, h) in VERSIONS.items():
        f = a.research / "decompilation" / ("classic-" + v)
        b = (a.research / "references/local-builds" / folder / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(b).hexdigest() == h
        d = SitesDOS(b, v, f)
        count = placed = rich = 0
        for name in ("TUTORIA", "DRAGON", "ERYTHEA", "HADESHA", "ISLADIA", "RANDOM", "SORCERY"):
            for seed, hidden, file in ((1, 0, "ARMYTYPE"), (22, 1, "ARMYTYP2"), (65535, 1, "ARMYTYPE")):
                values = compare(
                    d,
                    l,
                    a.install / name / (name + ".SCN"),
                    (a.install / "TERRAIN0" / (file + ".DAT")).read_bytes(),
                    seed,
                    hidden,
                )
                count += 1
                placed += values[0]
                rich += values[1]
        print(
            f"Classic {v}: {count} seeded worlds, {placed} placed items, {rich} rich sites and exact final random states."
        )
