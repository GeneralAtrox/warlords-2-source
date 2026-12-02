"""Execute the original complete Classic new-game dispatcher with locally supplied game data."""

import argparse
import csv
import ctypes as ct
import hashlib
import struct
from pathlib import Path

from compare_dos import CACHE, STACK, START, VERSIONS, WORD, Point, ptr
from gameplay_dos import CELLS, TERRAIN, U8, WEIGHTS
from overlay_dos import load_overlay
from production_dos import Round
from random_dos import Random
from sites_dos import SitesDOS, SiteSetup
from startup_dos import Die, Startup, compare_opening, connect_turn
from turn_dos import Service
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import (
    UC_X86_REG_AX,
    UC_X86_REG_CS,
    UC_X86_REG_DX,
    UC_X86_REG_IP,
    UC_X86_REG_SP,
)


class NewWorld(ct.Structure):
    _fields_ = [
        ("region", U8 * 100),
        ("neighbours", U8 * 600),
        ("cost", U8 * 600),
        ("target", WORD * 8),
        ("exposed", WORD * 8),
        ("viewport", Point),
        ("explored", ct.POINTER(U8)),
        ("overlay", ct.POINTER(U8)),
        ("traits", ct.POINTER(U8)),
        ("dirty", U8 * 81),
        ("advantage", WORD),
        ("diplomacy", WORD),
        ("expose_on_human_turn", WORD),
    ]


class NewWorldDOS(SitesDOS):
    FOG, GRAPH = 0xE000, 0xEC00

    def memory(self, cache, move, ready, metric, terrain, weights):
        # Compound runs keep the executable's city overlays resident at 6000: and 6200:.
        self.distance_calls = []
        self.cpu.mem_write(self.ready, struct.pack("<H", ready))
        for i, segment, value in ((0, 0xF000, cache), (4, TERRAIN, terrain), (8, WEIGHTS, weights)):
            self.cpu.mem_write(ptr(segment), bytes(value))
            self.cpu.mem_write(self.cache_pointer + i, struct.pack("<HH", START, segment))

    def __init__(self, binary, version, folder):
        super().__init__(binary, version, folder)
        names = (
            "startNewWorld",
            "initSeen",
            "startAI",
            "allocateCityRegions",
            "buildCityNeighbours",
            "selectCityNeighbours",
            "cityApproachCost",
            "nearestRegionCity",
            "loadSideExploration",
            "saveSideExploration",
            "fillVisibilityGaps",
            "hiddenNeighbourMask",
            "prepareScenarioData",
            "resetScenarioCities",
            "revealWorldWhenCitiesSeen",
        )
        for n in names:
            load_overlay(self, binary, folder, n)
        self.edges = list(csv.DictReader((folder / "calls.tsv").open(), delimiter="\t"))

        def calls(name):
            seg, ip = self.entries[name]
            return [e for e in self.edges if e["caller"] == f"{seg + 0x1000:04x}:{ip:04x}"]

        loader = calls("prepareScenarioData")
        map_read = loader[22 if version == "1.11" else 18]["callee"]
        seg, ip = (int(x, 16) for x in map_read.split(":"))
        self.entries["scenarioMapFiles"] = (seg - 0x1000, ip)
        load_overlay(self, binary, folder, "scenarioMapFiles")
        clear = calls("revealWorldWhenCitiesSeen")[2]["callee"]
        seg, ip = (int(x, 16) for x in clear.split(":"))
        self.entries["resetViewportFog"] = (seg - 0x1000, ip)
        load_overlay(self, binary, folder, "resetViewportFog")

        def omit(name, index):
            seg, _ = self.entries[name]
            row = calls(name)[index]
            at = seg * 16 + int(row["call_site"][5:], 16)
            # The calls omitted here draw progress or handle DOS files/memory already supplied by the host.
            if self.cpu.mem_read(at, 1) == b"\x9a":
                self.cpu.mem_write(at, b"\x90" * 5)
            else:
                assert self.cpu.mem_read(at - 1, 2) == bytes.fromhex("0ee8")
                self.cpu.mem_write(at - 1, b"\x90" * 4)

        root_calls = calls("startNewWorld")
        # Redraw invalidation, hidden-map display and the temporary signpost-file copy.
        # 1.11 also frees an optional previous army-resource allocation.
        boundaries = {
            "1.02": {3: "8611:1931", 7: "834b:2200", 8: "540d:0103"},
            "1.02a": {4: "860e:1931", 8: "8344:2210", 9: "53cb:0103"},
            "1.11": {0: "7312:12d4", 5: "89bc:1949", 9: "86f4:2216", 10: "5598:0103"},
        }
        for index, callee in boundaries[version].items():
            assert root_calls[index]["callee"] == callee
            omit("startNewWorld", index)
        for i in (0, 1, 2, 4, 5, 6):
            omit("allocateCityRegions", i)
        for i in (1, 6):
            omit("buildCityNeighbours", i)
        for i in (3, 4):
            omit("revealWorldWhenCitiesSeen", i)
        for i in (10, 16, 20, 21, 27) if version == "1.11" else (10, 16, 23):
            omit("prepareScenarioData", i)
        for i in (0, 6, 7, 13):
            omit("scenarioMapFiles", i)
        for name, jobs in (
            ("prepareScenarioData", ((11, None), (15, "SCN"))),
            ("scenarioMapFiles", ((1, None), (5, "MAP"), (8, None), (12, "RD"))),
        ):
            for i, ext in jobs:
                row = calls(name)[i]
                pc = 16 * self.entries[name][0] + int(row["call_site"][5:], 16)
                self.cpu.mem_write(self.far_target(pc), b"\xcb")
                self.cpu.hook_add(UC_HOOK_CODE, self.read_input, ext, begin=pc, end=pc)
        fog = self.location("initSeen")
        assert self.cpu.mem_read(fog + 8, 3) == bytes.fromhex("66ff36")
        self.cpu.mem_write(16 * self.ds + self.word(fog + 11), struct.pack("<HH", 512, self.FOG))
        graph = self.location("buildCityNeighbours")
        assert self.cpu.mem_read(graph + 40, 2) == bytes.fromhex("c41e")
        self.cpu.mem_write(16 * self.ds + self.word(graph + 42), struct.pack("<HH", 0, self.GRAPH))
        self.fog_dirty = self.ds * 16 + self.word(fog + 0x87)
        fill = self.location("fillVisibilityGaps")
        assert self.cpu.mem_read(fill + 0x49, 2) == bytes.fromhex("80bf")
        cells = self.cpu.mem_read(self.ds * 16 + self.word(fill + 0x4B), 256)
        assert all(
            (b != 255) == any((i & corner) == corner for corner in (7, 28, 112, 193))
            for i, b in enumerate(cells)
        )
        self.cpu.mem_write(self.city_flag, bytes(2))

    def read_input(self, cpu, pc, size, ext):
        if ext is None:
            cpu.reg_write(UC_X86_REG_AX, 5)
            return
        sp = STACK * 16 + cpu.reg_read(UC_X86_REG_SP)
        fd, off, seg, length = struct.unpack("<4H", cpu.mem_read(sp, 8))
        source = self.inputs[ext]
        assert fd == 5 and length == len(source)
        cpu.mem_write(16 * seg + off, source)
        cpu.reg_write(UC_X86_REG_AX, length)

    def observe_turn(self, cpu, pc, size, data):
        if self.turn_hooks[pc] == 15:
            # srand/dice are restored in this harness. Let DOS consume its own next random value.
            return
        return super().observe_turn(cpu, pc, size, data)

    def service(self, cpu, addr, size, data):
        if addr == self.lock:
            sp = cpu.reg_read(UC_X86_REG_SP)
            off, seg = struct.unpack("<HH", cpu.mem_read(STACK * 16 + sp + 4, 4))
            if seg == self.FOG:
                cpu.reg_write(UC_X86_REG_AX, off)
                cpu.reg_write(UC_X86_REG_DX, seg)
                return
            if seg == CACHE:
                cpu.reg_write(UC_X86_REG_AX, START)
                cpu.reg_write(UC_X86_REG_DX, 0xF000)
                return
        return super().service(cpu, addr, size, data)


def check(d, lib, path, army, seed, variant, before_order=None, after_opening=None):
    raw = bytearray(path.read_bytes())
    if variant:
        struct.pack_into("<h", raw, 0x124, 1)
        struct.pack_into("<h", raw, 0x116, 1)
    if variant == 2:
        # One human controlling side zero. Inactive sides store computer level in this setup.
        for i in range(1, 8):
            struct.pack_into("<h", raw, 0xD0 + 2 * i, 1)
    if variant == 3:
        struct.pack_into("<h", raw, 0x122, 1)
    d.inputs = {
        "SCN": bytes(raw),
        "MAP": path.with_suffix(".MAP").read_bytes(),
        "RD": path.with_suffix(".RD").read_bytes(),
    }
    d.run("prepareScenarioData", 0, instruction_limit=2000000)
    lib.w2c_prepareScenarioData((U8 * len(raw)).from_buffer(raw))
    assert raw == d.cpu.mem_read(d.map_data, len(raw)), (d.version, path.stem, "scenario loader")
    assert d.inputs["MAP"] == d.cpu.mem_read(d.tile_base, 2 * CELLS)
    assert d.inputs["RD"] == d.cpu.mem_read(d.visible, CELLS)
    r = Round(d, path, "shipped")
    r.source = raw
    r.rules.edition = {"1.02": 0, "1.02a": 2, "1.11": 1}[d.version]
    r.turn.active[:] = struct.unpack_from("<8h", raw, 0x137)
    for i in range(8):
        r.turn.home[i] = Point(*struct.unpack_from("<hh", raw, 0x189 + 20 * i))
    connect_turn(d, lib, r, path)
    r.turn.neutral_level = r.word(0x11A)
    r.turn.random_order = r.word(0x122)
    r.turn.index = r.word(0x173)
    r.turn.wrap = r.word(0x118)
    r.strength[:] = struct.unpack_from("<261b", raw, 0x60B)
    # Restore all real SCN fields that the shared controlled-fixture constructor initialized.
    d.cpu.mem_write(d.map_data, bytes(raw))
    d.cpu.mem_write(d.types, army)
    d.cpu.mem_write(d.random, bytes(2))
    d.source_file = path.with_suffix(".ITM").read_bytes()
    file = (U8 * len(d.source_file)).from_buffer_copy(d.source_file)
    units = (U8 * len(army)).from_buffer_copy(army)
    rng = Random()
    die = Die(lambda _, faces, adj: lib.w2c_dice(ct.byref(rng), 1, faces, adj))
    s = Startup(ct.pointer(r.turn), r.cities, (U8 * r.n)(), units, r.word(0x128), die, None)
    contents = (U8 * len(r.sites))()
    guards = (U8 * len(r.sites))()
    for i in range(len(r.sites)):
        contents[i], guards[i] = raw[0x811 + 31 * i + 25 : 0x811 + 31 * i + 27]
    sites = SiteSetup(r.sites, r.items, contents, guards, file, len(file), ct.pointer(rng))
    w = NewWorld()
    w.explored = (U8 * CELLS)()
    w.overlay = r.overlay
    w.traits = r.traits
    w.advantage, w.diplomacy = r.word(0x116), r.word(0x11C)
    for i in range(r.n):
        w.region[i] = raw[0x157D + 65 * i + 47]
    d.run("srand", seed)
    lib.w2c_srand(ct.byref(rng), seed)
    if before_order:
        before_order(d, lib, r, s, w, rng)
    # These two calls precede the new-game dispatcher in the original menu entry.
    r.turn.service = Service(
        lambda _, event, arg: lib.w2c_dice(ct.byref(rng), 1, arg, -1) if event == 15 else 0
    )
    d.run("setTurnOrder")
    lib.w2c_setTurnOrder(ct.byref(r.turn))
    d.run("nextSide")
    lib.w2c_nextSide(ct.byref(r.turn))
    assert bytes(r.turn.order) == d.cpu.mem_read(d.map_data + 0x163, 16)
    identity = (d.version, path.stem, seed)
    try:
        d.run("startNewWorld", instruction_limit=3900000000)
    except Exception as e:
        raise RuntimeError(
            (identity, hex(d.cpu.reg_read(UC_X86_REG_CS) + 0x1000), hex(d.cpu.reg_read(UC_X86_REG_IP)))
        ) from e
    assert lib.w2c_startNewWorld(ct.byref(s), ct.byref(sites), ct.byref(w))

    def equal(label, left, right):
        left, right = bytes(left), bytes(right)
        assert left == right, (
            identity,
            label,
            [(i, a, b) for i, (a, b) in enumerate(zip(left, right)) if a != b][:9],
        )

    equal("rng", bytes(rng), d.cpu.mem_read(d.rng_state, 4))
    equal("explored", ct.string_at(w.explored, CELLS), d.cpu.mem_read(16 * d.FOG + 512, CELLS))
    equal("roads and visibility", r.overlay, d.cpu.mem_read(d.visible, CELLS))
    equal("dirty viewport", w.dirty, d.cpu.mem_read(d.fog_dirty, 81))
    equal("neighbours", w.neighbours, d.cpu.mem_read(16 * d.GRAPH, 600))
    equal("neighbour costs", w.cost, d.cpu.mem_read(16 * d.GRAPH + 600, 600))
    equal("political scores", r.turn.score, d.cpu.mem_read(d.map_data + 0x10E3, 16))
    equal("AI targets", w.target, d.cpu.mem_read(d.map_data + 0x10F3, 16))
    equal("exposed flags", w.exposed, d.cpu.mem_read(d.map_data + 0x147, 16))
    equal("viewport", w.viewport, d.cpu.mem_read(d.map_data + 0x17D, 4))
    assert (r.s.viewport.x, r.s.viewport.y) == (d.word(d.map_data + 0x177), d.word(d.map_data + 0x175))
    equal("diplomacy", r.relations, d.cpu.mem_read(d.map_data + 0x153B, 64))
    for i, site in enumerate(r.sites):
        off = 0x811 + 31 * i
        struct.pack_into(
            "<BBBHH", raw, off + 24, site.type, contents[i], guards[i], site.rich, site.revealed_to
        )
    for i, it in enumerate(r.items):
        off = 0xCE9 + 29 * i
        raw[off : off + 20] = ct.string_at(ct.addressof(it), 20)
        struct.pack_into("<bbbhhh", raw, off + 20, it.power, it.amount, it.location, it.carrier, it.x, it.y)
    equal("sites and items", raw[0x811:0xF67], d.cpu.mem_read(d.map_data + 0x811, 0xF67 - 0x811))
    for i, q in enumerate(r.queues):
        off = 0x157D + i * 65
        raw[off + 20] = s.defence[i]
        raw[off + 21] = r.cities[i].owner
        raw[off + 47] = w.region[i]
        for j, field in enumerate(("units", "time", "strength", "movement", "cost")):
            raw[off + 22 + 4 * j : off + 26 + 4 * j] = bytes(getattr(q, field))
    r.check(identity)
    for i in range(8):
        for off, value in (
            (0xD0 + 2 * i, r.turn.levels[i]),
            (0x137 + 2 * i, r.turn.active[i]),
            (0x147 + 2 * i, w.exposed[i]),
            (0x163 + 2 * i, r.turn.order[i]),
            (0x185 + 20 * i, r.turn.gold[i]),
            (0x10E3 + 2 * i, r.turn.score[i]),
            (0x10F3 + 2 * i, w.target[i]),
        ):
            struct.pack_into("<h", raw, off, value)
        struct.pack_into("<hh", raw, 0x193 + 20 * i, r.turn.capitol[i].x, r.turn.capitol[i].y)
    x, y = w.viewport.x, w.viewport.y
    for off, value in (
        (0x110, r.rules.current_side),
        (0x118, r.turn.wrap),
        (0x135, r.turn.round),
        (0x157, r.turn.stop),
        (0x15D, r.turn.surrender),
        (0x173, r.turn.index),
        (0x175, y - 4),
        (0x177, x - 4),
        (0x179, y + 4),
        (0x17B, x + 4),
        (0x17D, x),
        (0x17F, y),
        (0x181, r.world.army_count),
    ):
        struct.pack_into("<h", raw, off, value)
    raw[0x153B:0x157B] = bytes(r.relations)
    equal("all 12,001 scenario bytes", raw, d.cpu.mem_read(d.map_data, len(raw)))
    d.site_positions = [(s.position.x, s.position.y) for s in r.sites]
    compare_opening(d, lib, r, path, w.diplomacy, connected=True)
    equal("first player exposed flags", w.exposed, d.cpu.mem_read(d.map_data + 0x147, 16))
    assert r.rules.hidden_map == d.word(d.hidden)
    equal("first player visibility", r.overlay, d.cpu.mem_read(d.visible, CELLS))
    d.run("saveSideExploration", instruction_limit=3000000)
    lib.w2c_saveSideExploration(ct.byref(r.turn))
    equal("end-of-turn view", r.overlay, d.cpu.mem_read(d.visible, CELLS))
    equal("end-of-turn explored", ct.string_at(w.explored, CELLS), d.cpu.mem_read(16 * d.FOG + 512, CELLS))
    if after_opening:
        after_opening(d, lib, r, s, w, rng)
    if variant == 2:
        # Positive all-cities-seen path. A visibility bit on any of the four city tiles suffices.
        for city in r.cities:
            off = (city.position.y + 1) * 112 + city.position.x + 1
            w.explored[off] = 255
            d.cpu.mem_write(16 * d.FOG + 512 + off, b"\xff")
        r.rules.hidden_map = 1
        r.write_word(0x124, 1)
        d.run("revealWorldWhenCitiesSeen", instruction_limit=200000)
        lib.w2c_revealWorldWhenCitiesSeen(ct.byref(r.turn))
        assert r.rules.hidden_map == d.word(d.hidden) == 0
    return r.n


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    for n in ("library", "research", "install"):
        p.add_argument(n, type=Path)
    p.add_argument("--edition", choices=VERSIONS, action="append")
    p.add_argument("--scenario", action="append")
    a = p.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    lib = ct.CDLL(str(a.library.resolve()))
    for v in a.edition or VERSIONS:
        folder, digest = VERSIONS[v]
        f = a.research / "decompilation" / ("classic-" + v)
        binary = (a.research / "references/local-builds" / folder / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(binary).hexdigest() == digest
        scenarios = ("TUTORIA", "DRAGON", "ERYTHEA", "HADESHA", "ISLADIA", "RANDOM", "SORCERY")
        for name in a.scenario or scenarios:
            i = scenarios.index(name) if name in scenarios else 0
            d = NewWorldDOS(binary, v, f)
            path = a.install / name / (name + ".SCN")
            n = check(d, lib, path, (a.install / "TERRAIN0/ARMYTYPE.DAT").read_bytes(), 22 + i, i % 2)
            print(
                f"Classic {v} {name}: complete new game, {n} city routes and first player order matched.",
                flush=True,
            )
            if name == "TUTORIA":
                d = NewWorldDOS(binary, v, f)
                check(d, lib, path, (a.install / "TERRAIN0/ARMYTYPE.DAT").read_bytes(), 65535, 2)
                print(f"Classic {v}: single-human hidden map and all-cities discovery matched.", flush=True)
                d = NewWorldDOS(binary, v, f)
                check(d, lib, path, (a.install / "TERRAIN0/ARMYTYPE.DAT").read_bytes(), 1, 3)
                print(f"Classic {v}: original shuffle and continuing game seed matched.", flush=True)
