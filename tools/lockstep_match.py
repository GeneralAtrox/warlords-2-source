"""Compare a seeded all-computer Warlords II Classic 1.02 match at every side-turn (DECOMPILE_RULES section 5).

The one shared whole-match runner. Build the comparison library, then run with the checker's Python:
    python tools/build_compare_dll.py .work/lockstep
    python -I tools/lockstep_match.py --turns 16 [--ignore 0x159]

Native side: lockstep_shim.c boots the shipped scenario with the live loader and steps the live turn model
(w2c_turnLoop with stop_after_computer), exposing the state in the original's byte layout.
DOS side: the original WARLORD2.EXE 1.02 in Unicorn, using the existing original-executable machine of
src/modern/warlords2-classic/tests (CampaignDOS: the real scenario loader, setup menu, computer cards and
new-game dispatcher, then the real turn loop 8065:2123 with its stop-after-computer word set, so each call
returns after one side). Presentation, sound and input are the machine's stubs; the dice are the game's own.
Both start from the same seed. The state is compared after setup and after every side-turn: the 12,001-byte
scenario segment (round, side, order, gold, cities, sites, items, diplomacy, quests, losses), the army
pool, the eight 1,068-byte computer records, the map words, visibility, exploration, city links, income,
upkeep, city counts and the random state. Exit 0 on agreement, 1 at the first mismatch, 2 if it cannot finish.
Known gap: the live turn model does not keep 3c04:0x159 (start_of_turn's view-exposed word, 1 with no human
seat), so the first side-turn differs there; --ignore 0x159 compares past it.
"""
import argparse
import ctypes as ct
import csv
import shutil
import struct
import sys
import tempfile
import threading
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TESTS = ROOT / "src/modern/warlords2-classic/tests"
RESEARCH = Path(r"D:\Warlords 3 Darklords Rising Source\ResearchFiles\Warlords 2")
INSTALL = Path(r"D:\Warlords 3 Darklords Rising Source\build\early-warlords\classic102a-fyrwsedk")
FILL = 0xA5  # The DOS machine's fill of the computer records before setup (computer_dos.before_order).
CELLS = 112 * 156


class Field(ct.Structure):
    _fields_ = [("name", ct.c_char_p), ("data", ct.c_void_p), ("size", ct.c_size_t),
                ("region", ct.c_char_p), ("offset", ct.c_int)]


class Native:
    def __init__(self, library, prefix, army, seed, free_slot):
        self.lib = ct.CDLL(str(library))
        self.lib.w2c_lockstep_open.argtypes = [ct.c_char_p, ct.c_char_p, ct.c_uint16, ct.c_int, ct.c_int, ct.c_char_p]
        self.lib.w2c_lockstep_open.restype = ct.POINTER(Field)
        fields = self.lib.w2c_lockstep_open(str(prefix).encode(), str(army).encode(), seed, 0, FILL, free_slot)
        if not fields:
            raise RuntimeError("native: w2c_gameConnect refused the scenario, its cards or army types")
        self.fields = {}
        for f in fields:
            if not f.name:
                break
            self.fields[f.name.decode()] = f

    def step(self):
        return self.lib.w2c_lockstep_step()

    def snapshot(self):
        return {name: ct.string_at(f.data, f.size) for name, f in self.fields.items()}


def boot_dos(args, scenario, seed):
    """The DOS machine after the original new-game dispatcher, ready to run the turn loop."""
    sys.path.insert(0, str(TESTS))
    import new_world_dos
    from campaign_dos import CampaignDOS
    from scout_turn_dos import restore_scout_temple
    from unicorn import UC_HOOK_CODE, UC_HOOK_INTR
    from unicorn.x86_const import UC_X86_REG_CS, UC_X86_REG_IP

    folder = args.research / "decompilation/classic-1.02"
    binary = (args.research / "references/local-builds/classic-dos-1.02/WARLORD2.EXE").read_bytes()
    lib = ct.CDLL(str(args.harness_library))

    class Original(CampaignDOS):
        def opening(self, dos, *_args, **_kw):
            # The machine's own first-human opening is not part of an all-computer game: keep the state the
            # dispatcher left and restore it after the machine's later checks.
            self.boot_image = bytes(self.cpu.mem_read(0, 1 << 20))

        def after_opening(self, _d, lib, r, _startup, _world, rng):
            self.cpu.mem_write(0, self.boot_image)
            self.cpu.ctl_remove_cache(0, 1 << 20)
            self.open_planner(lib, r, rng)  # the campaign comparison's resident code (campaign_dos.py)
            for index, name in enumerate(("armiesLock", "armiesUnlock")):
                self.alias(name, "armyPrice", index)
                self.load(name)
                pc = self.location(name)
                self.cpu.mem_write(pc, b"\xcb")
                self.cpu.ctl_remove_cache(pc, pc + 1)
            self.omit("selectGroup", len(self.edges_from("selectGroup")) - 1)
            self.alias("revealStep", "placeStackAtStep", 8)
            self.load("revealStep")
            self.load("refreshHero", 0x9E7)
            self.alias("displayFogMask", "selectGroup", 8)
            self.load("displayFogMask")
            restore_scout_temple(self, "sendRuinScout")
            entry = self.location("computerTurn")
            self.cpu.hook_add(UC_HOOK_CODE, self.lock_ai, begin=entry, end=entry)
            self.cpu.hook_add(UC_HOOK_INTR, self.interrupt)
            self.stubs = overlay_stubs(binary, folder)

        def lock_ai(self, cpu, *_):
            side = self.word(self.side)
            cpu.mem_write(self.locked_ai, struct.pack("<HH", side * 1068, self.AI_SEG))

        def interrupt(self, cpu, number, _data):
            if 0x34 <= number <= 0x3D:
                return  # The game's own x87 emulator, routed by the machine (distance_dos.install_distance).
            cs, ip = cpu.reg_read(UC_X86_REG_CS), cpu.reg_read(UC_X86_REG_IP)
            stub = self.stubs.get(cs)
            if number == 0x3F and stub and ip >= 34 and (ip - 34) % 5 == 0:
                entry = struct.unpack("<H", cpu.mem_read(16 * cs + ip, 2))[0]
                name = f"@{stub + 0x1000:04x}:{entry:04x}"
                self.entries[name] = stub, entry
                self.load(name)  # The overlay manager's work: this routine, fixed up, its thunk a far jump.
                cpu.reg_write(UC_X86_REG_IP, ip - 2)
                return
            self.problem = f"INT {number:02x}h at {cs + 0x1000:04x}:{ip - 2:04x}"
            cpu.emu_stop()

    d = Original(binary, "1.02", folder, args.install)
    d.problem, d.harness = None, lib
    d.entries.setdefault("send_ruin_scout", d.entries["sendRuinScout"])
    d.garrison_scouts, d.seed, d.scenario, d.rounds = False, seed, args.scenario, 0
    new_world_dos.compare_opening = d.opening
    army = (args.install / "TERRAIN0/ARMYTYPE.DAT").read_bytes()
    new_world_dos.check(d, lib, scenario, army, seed, 0, d.before_order, d.after_opening)
    return d


def overlay_stubs(binary, folder):
    """Stub paragraph -> overlay segment (as Ghidra numbers it, less 0x1000) from the FBOV records."""
    mz = struct.unpack_from("<14H", binary)
    header, end = 16 * mz[4], (mz[2] - 1) * 512 + (mz[1] or 512)
    starts = {}
    with (folder / "functions.tsv").open(encoding="utf-8") as stream:
        for row in csv.DictReader(stream, delimiter="\t"):
            if row.get("section") == "overlay":
                seg, ip = (int(v, 16) for v in row["address"].split(":"))
                starts.setdefault(int(row["original_file_offset"], 16) - ip, seg - 0x1000)
    _, table, count = struct.unpack_from("<3I", binary, end + 4)
    stubs = {}
    for i in range(count):
        stub, _, flags, _ = struct.unpack_from("<4H", binary, table + 8 * i)
        if flags == 3:
            offset = struct.unpack_from("<I", binary, header + 16 * stub + 4)[0]
            if end + 16 + offset in starts:
                stubs[stub] = starts[end + 16 + offset]
    return stubs


def dos_address(d, region, offset):
    base = {"scn": d.map_data, "army": d.pool_seg * 16 + d.pool_off, "tiles": d.tile_base, "seen": d.visible,
            "fog": 16 * d.FOG + 512, "ai": 16 * d.AI_SEG, "graph": 16 * d.GRAPH, "rng": d.rng_state,
            "income": d.income, "upkeep": d.upkeep, "owned": d.owned}[region]
    return base + offset


def dos_snapshot(d, fields):
    return {name: bytes(d.cpu.mem_read(dos_address(d, f.region.decode(), f.offset), f.size))
            for name, f in fields.items()}


def word(state, offset):
    return struct.unpack_from("<h", state["scenario"], offset)[0]


SCENARIO = [  # (first byte, record size, count, name, fields "label:bytes" in record order)
    (0xC0, 2, 8, "personality", ""), (0xD0, 2, 8, "level", ""), (0xE0, 2, 8, "card", ""),
    (0xF0, 2, 8, "enhanced", ""), (0x110, 2, 1, "current_side", ""), (0x118, 2, 1, "new_round", ""),
    (0x135, 2, 1, "round", ""), (0x137, 2, 8, "active", ""), (0x147, 2, 8, "exposed", ""),
    (0x157, 2, 1, "stop_flag", ""), (0x159, 2, 1, "view_exposed (8cc6:0028)", ""), (0x15B, 2, 1, "game_over", ""),
    (0x15D, 2, 1, "surrender", ""),
    (0x163, 2, 8, "order", ""), (0x173, 2, 1, "order_index", ""), (0x175, 2, 6, "viewport", ""),
    (0x181, 2, 1, "army_count", ""), (0x185, 20, 8, "side", "gold:2 unknown2:2 home:4 unknown8:6 capitol:4 rest:2"),
    (0x60B, 1, 261, "unit_grade", ""), (0x710, 1, 256, "terrain_class", ""), (0x80F, 2, 1, "site_count", ""),
    (0x811, 31, 40, "site", "position:4 name:20 type:1 contents:1 guards:1 rich:2 revealed_to:2"),
    (0xCE9, 29, 22, "item", "name:20 power:1 amount:1 location:1 carrier:2 x:2 y:2"),
    (0x10E3, 2, 8, "diplomacy_score", ""), (0x10F3, 2, 8, "ai_target", ""),
    (0x1103, 12, 8, "quest", "active:2 type:2 hero:2 target:2 goal:2 progress:2"),
    (0x1163, 10, 64, "losses[side*8+opponent]", ""), (0x153B, 8, 8, "diplomacy[side]", ""),
    (0x157B, 2, 1, "city_count", ""),
    (0x157D, 65, 100, "city", "position:4 name:16 defence:1 owner:1 units:4 time:4 strength:4 movement:4 cost:4 "
                              "income:2 current:1 remaining:1 unknown46:1 region:1 active:1 "
                              "vectoring:2 vector_target:4 rest:10"),
]
RECORDS = {
    "armies": (22, "x:2 y:2 type:1 owner:1 base_movement:1 movement_points:1 strength:1 home_city:1 "
                   "experience:1 upkeep:1 flags:2 orders:1 vector:1 arrival:1 reserved:1 destination_x:2 "
                   "destination_y:2"),
    "ai": (1068, "settings:86 role:100 turns_held:100 flags:100 garrison:100 reserve:100 plan_count:2 plan0:92 "
                 "plan1:92 plan2:92 plan3:92 opponent:112"),
    "tiles": (224, "row:224"), "visibility": (112, "row:112"), "explored": (112, "row:112"),
}


def within(label, record, offset, fields):
    for field in fields.split():
        name, _, size = field.partition(":")
        if offset < int(size):
            return f"{label}[{record}].{name} byte {offset}"
        offset -= int(size)
    return f"{label}[{record}] byte {offset}"


def describe(name, i):
    if name == "scenario":
        for start, size, count, label, fields in SCENARIO:
            if start <= i < start + size * count:
                record, offset = divmod(i - start, size)
                return within(label, record, offset, fields) if fields else f"{label}[{record}] byte {offset}"
        return f"scenario +0x{i:x}"
    if name in RECORDS:
        size, fields = RECORDS[name]
        record, offset = divmod(i, size)
        return within(name, record, offset, fields) + (f" (x={offset // (2 if name == 'tiles' else 1)})"
                                                       if name in ("tiles", "visibility", "explored") else "")
    return f"{name} byte {i}"


def compare(native, dos, ignore=()):
    for state in (native, dos):
        scenario = bytearray(state["scenario"])
        for offset in ignore:
            scenario[offset:offset + 2] = b"\0\0"
        state["scenario"] = bytes(scenario)
    count = 22 * max(word(native, 0x181), word(dos, 0x181), 0)
    for name, left in native.items():
        right = dos[name]
        if name == "armies":
            left, right = left[:count], right[:count]
        if left != right:
            i = next(i for i, (a, b) in enumerate(zip(left, right)) if a != b)
            return f"{describe(name, i)} native=0x{left[i]:02x} DOS=0x{right[i]:02x}"
    return None


def position(state):
    return f"round {word(state, 0x135)} side {word(state, 0x110)}"


def rng(state):
    return struct.unpack("<I", state["rng"])[0]


def run(native, d, args, deadline):
    left, right = native.snapshot(), dos_snapshot(d, native.fields)
    diff = compare(left, right, args.ignore)
    if diff:
        print(f"setup (before the first side-turn): {diff}\nRNG native=0x{rng(left):08x} DOS=0x{rng(right):08x}")
        return 1
    print(f"setup matches: {position(left)}, {word(left, 0x181)} armies, RNG=0x{rng(left):08x}", flush=True)
    for count in range(1, args.turns + 1):
        where = f"side-turn {count} ({position(left)})"
        before = rng(left)
        status = native.step()
        d.cpu.mem_write(d.after_ai, b"\x01\x00")  # The original's stop-after-computer word (8065:220b).
        remaining = deadline - time.monotonic()
        if remaining <= 0:
            print(f"blocked: wall-clock budget spent before {where}", file=sys.stderr)
            return 2
        timer = threading.Timer(remaining, d.cpu.emu_stop)
        timer.start()
        try:
            d.run("turnLoop", instruction_limit=args.instructions)
        except Exception as error:
            cs, ip = d.cpu.reg_read(d.cs_reg) + 0x1000, d.cpu.reg_read(d.ip_reg)
            reason = d.problem or f"{type(error).__name__} {error}"
            print(f"blocked: DOS {where} stopped at {cs:04x}:{ip:04x}: {reason} "
                  f"({count - 1} side-turns matched)", file=sys.stderr)
            return 2
        finally:
            timer.cancel()
        left, right = native.snapshot(), dos_snapshot(d, native.fields)
        diff = compare(left, right, args.ignore)
        if status == 1:
            diff = (f"native parked a computer battle (encounter_result) at {position(left)}; "
                    f"the original resolved it and finished the side" + (f"; first field {diff}" if diff else ""))
        if diff:
            print(f"{where}: {diff}\nRNG before=0x{before:08x} after native=0x{rng(left):08x} "
                  f"DOS=0x{rng(right):08x} ({count - 1} side-turns matched)")
            return 1
        print(f"side-turn {count} matches, next {position(left)}, RNG=0x{rng(left):08x}", flush=True)
        if status == 2:
            print(f"{count} side-turns match, game over at {position(left)}")
            return 0
    print(f"{args.turns} side-turns match, next {position(left)}, RNG=0x{rng(left):08x}")
    return 0


def match(args):
    deadline = time.monotonic() + args.budget
    scratch = ROOT / ".work/lockstep"
    scratch.mkdir(parents=True, exist_ok=True)
    name = args.scenario
    with tempfile.TemporaryDirectory(dir=scratch, ignore_cleanup_errors=True) as folder:
        # The original reads the seats from the setup screen's words (3c04:0xd0): every seat a computer.
        copy = Path(folder) / name / f"{name}.SCN"
        copy.parent.mkdir()
        for ext in ("SCN", "MAP", "RD", "ITM"):
            source = args.install / name / f"{name}.{ext}"
            if source.is_file():
                shutil.copyfile(source, copy.with_suffix("." + ext))
        raw = bytearray(copy.read_bytes())
        struct.pack_into("<8h", raw, 0xD0, *([1] * 8))
        copy.write_bytes(raw)
        # Separate copies: the machine's own checks and the native match each keep the library's statics.
        args.harness_library = Path(folder) / "harness.dll"
        shutil.copyfile(args.library, args.harness_library)
        match_library = Path(folder) / "match.dll"
        shutil.copyfile(args.library, match_library)
        print(f"Classic 1.02 {name} seed={args.seed}, all eight seats computer", flush=True)
        from unicorn.x86_const import UC_X86_REG_CS, UC_X86_REG_IP
        try:
            d = boot_dos(args, copy, args.seed)
        except Exception as error:
            raise RuntimeError(f"DOS setup: {type(error).__name__} {error}") from error
        d.cs_reg, d.ip_reg = UC_X86_REG_CS, UC_X86_REG_IP
        # The free army slots' bytes the original setup ran over (the machine's fixture), from its last slot.
        free_slot = bytes(d.cpu.mem_read(dos_address(d, "army", 999 * 22), 22))
        native = Native(match_library, args.install / name / name, args.install / "TERRAIN0/ARMYTYPE.DAT", args.seed,
                        free_slot)
        try:
            return run(native, d, args, deadline)
        finally:
            import _ctypes
            for handle in (native.lib._handle, d.harness._handle):
                _ctypes.FreeLibrary(handle)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--scenario", default="ERYTHEA")
    parser.add_argument("--seed", type=int, default=22)
    parser.add_argument("--turns", type=int, default=16, help="side-turns to compare")
    parser.add_argument("--budget", type=int, default=600, help="whole run in seconds")
    parser.add_argument("--instructions", type=int, default=2_000_000_000, help="DOS limit per side-turn")
    parser.add_argument("--ignore", type=lambda v: int(v, 0), action="append", default=[],
                        help="a scenario word offset left out of the comparison (repeatable), e.g. 0x159")
    parser.add_argument("--library", type=Path, default=ROOT / ".work/lockstep/warlords2_classic_compare.dll")
    parser.add_argument("--research", type=Path, default=RESEARCH, help="ResearchFiles/Warlords 2")
    parser.add_argument("--install", type=Path, default=INSTALL, help="the Classic install (scenarios, CARDS)")
    args = parser.parse_args()
    if not 0 <= args.seed <= 65535 or min(args.turns, args.budget) < 1:
        parser.error("expected seed 0..65535, positive turns and budget")
    if not __debug__:
        parser.error("run without -O: the DOS machine checks its setup with assertions")
    try:
        return match(args)
    except Exception as error:
        print(f"blocked: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
