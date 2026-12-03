"""Replay the Classic human army portrait commands, regrouping and movement."""

import argparse
import ctypes as ct
import hashlib
import struct
import tempfile
from pathlib import Path

from army_orders_dos import ArmyPtr
from compare_dos import VERSIONS, WORD, STACK
from field_combat_dos import check
from fortified_site_dos import prepare_selection
from human_combat_dos import HumanDOS
from play_dos import load_parts
from production_dos import army_bytes
from unicorn import Uc, UC_ARCH_X86, UC_MODE_16, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_CS, UC_X86_REG_IP, UC_X86_REG_SP


def check_panel_call_targets(binary):
    # The export points four calls into the middle of the portrait sorter.
    # Run each original PUSH CS and near CALL to check its true destination.
    cpu = Uc(UC_ARCH_X86, UC_MODE_16)
    cpu.mem_map(0, 0x10000)
    for site, pos in ((0x1372, 0x75E02), (0x1843, 0x762D3),
                      (0x2216, 0x76CA6), (0x2376, 0x76E06)):
        cpu.mem_write(site - 1, binary[pos - 1:pos + 3])
        cpu.reg_write(UC_X86_REG_SP, 0xFF00)
        cpu.emu_start(site - 1, 0xFFFF, count=2)
        assert cpu.reg_read(UC_X86_REG_IP) == 0x047A
        assert cpu.reg_read(UC_X86_REG_SP) == 0xFEFC
        assert bytes(cpu.mem_read(0xFEFC, 4)) == struct.pack("<HH", site + 3, 0)


class Panel(ct.Structure):
    _fields_ = [
        ("army", ArmyPtr * 8),
        ("group", WORD * 8),
        ("selected", WORD * 8),
        ("border", WORD * 8),
        ("count", WORD),
        ("first", WORD),
        ("allocator_slot_one", WORD),
    ]


def allocation_boundaries(d, lib, r):
    # Overwrite copies of the loaded army records; each case forces the original
    # caller's pre-existing word and compares the original AX with portable C.
    all_ids = list(range(1, 255))
    cases = [
        ([], 0, 1),
        ([], 1, 2),
        ([], 0xF234, 2),
        (all_ids, 0, 0),
        (all_ids[1:], 0, 1),
        (all_ids[1:], 1, 0),
        ([n for n in all_ids if n not in (7, 200)], 0, 7),
        (all_ids[:-1], 1, 254),
        ([0, 255], 1, 2),
    ]
    for occupied, scratch, expected in cases:
        # A foreign army and a released slot using the expected result must not occupy it.
        side = r.rules.current_side
        rows = [(i, side, 10) for i in occupied] + [
            (expected, (side + 1) % 8, 10),
            (expected, side, -1),
        ]
        for i, (group, owner, x) in enumerate(rows):
            a = r.armies[i]
            a.reserved, a.owner, a.position.x = group, owner, x
        r.write_word(0x181, len(rows))
        r.world.army_count = len(rows)
        d.cpu.mem_write(
            d.pool_seg * 16 + d.pool_off, b"".join(army_bytes(r.armies[i]) for i in range(len(rows)))
        )
        d.cpu.mem_write(STACK * 16 + 0xFE00 - 0x1FE, struct.pack("<H", scratch))
        raw = d.run("freeId")
        native = lib.w2c_freeArmyGroupId(ct.byref(r.turn), ct.c_int16(scratch))
        assert raw == native == expected, (d.version, occupied, scratch, raw, native, expected)


def replay(d, lib, r, world, combat, snapshot, end_turn):
    prepare_selection(d)
    d.alias("panelThunk", "selectHuman", 5)
    d.alias("openPanel", "panelThunk", 0)
    seg, ip = d.entries["openPanel"]
    assert ip == 0xD30
    for name, ip in (("portrait", 0x910), ("toggle", 0x963), ("join", 0xA55), ("split", 0xA99)):
        d.entries[name] = seg, ip
        d.load(name)
    d.alias("applyPanel", "join", 1)
    d.alias("arrangePanel", "join", 0)
    d.alias("repaintPanel", "join", 2)
    d.alias("freeId", "applyPanel", 0)
    if d.case == "allocator":
        allocation_boundaries(d, lib, r)
        return
    scratch_values = []

    def observe_allocator(cpu, pc, size, _):
        # Prologue pushes BP, reserves 0x1fe bytes and initializes indices
        # 2..254. Index 1 initially contains this pre-existing stack word.
        scratch_values.append(d.word(16 * STACK + cpu.reg_read(UC_X86_REG_SP) - 0x1FE))

    pc = d.location("freeId")
    assert bytes(d.cpu.mem_read(pc, 7)) == bytes.fromhex("558bec81ecfe01")
    d.cpu.hook_add(UC_HOOK_CODE, observe_allocator, begin=pc, end=pc)
    for n in ("openPanel", "applyPanel", "repaintPanel"):
        d.load(n)
    if d.version == "1.11":
        # The original branches through all six Ghidra fragments and shares
        # one prologue and RETF. The following routine begins at 1a07.
        d.load("arrangePanel", 0x1A07)
    else:
        d.load("arrangePanel")
    for n in ("portrait", "toggle", "join", "split"):
        d.omit(n, 3)
    for i in range(2, len(d.edges_from("repaintPanel"))):
        if i not in (6, 15):
            d.omit("repaintPanel", i)
    for i in range(2, 6):
        d.omit("applyPanel", i)
    blocks = set()
    if d.version == "1.11":
        for offset in (0x17E7, 0x1813, 0x186E, 0x18CA, 0x1949, 0x1953):
            pc = 16 * seg + offset
            d.cpu.hook_add(
                UC_HOOK_CODE, lambda cpu, pc, size, ip: blocks.add(ip), offset, begin=pc, end=pc
            )
    portrait = d.location("portrait")
    assert bytes(d.cpu.mem_read(portrait + 0xB, 2)) == b"\x8b\x87"
    group = d.ds * 16 + d.word(portrait + 0xD)
    size = d.ds * 16 + d.word(portrait + 0x35)
    panel = Panel()

    def index(ptr):
        return (
            (ct.addressof(ptr.contents) - ct.addressof(r.armies)) // ct.sizeof(r.armies[0])
            if ptr
            else -1
        )

    def compare(label):
        snapshot(label)
        assert d.word(size) == panel.count
        for location, field in (
            (group, panel.group),
            (group - 16, panel.selected),
            (group - 32, panel.border),
        ):
            raw = struct.unpack("<8h", d.cpu.mem_read(location, 16))
            assert raw == tuple(field), (d.version, label, hex(location), raw, tuple(field))
        assert ct.c_int16(d.word(group - 34)).value == panel.first
        for i, p in enumerate(panel.army):
            addr = struct.unpack("<HH", d.cpu.mem_read(group + 16 + i * 4, 4))
            assert addr == ((d.pool_off + 22 * index(p), d.pool_seg) if p else (0, 0))
        for i, p in enumerate(r.s.armies):
            addr = struct.unpack("<HH", d.cpu.mem_read(d.slots + i * 4, 4))
            assert addr == ((d.pool_off + 22 * index(p), d.pool_seg) if p else (0, 0))
        assert (d.word(d.groups), d.word(d.multiple)) == (r.world.group_count, r.s.multiple)
        assert d.word(d.leader) == d.pool_off + 22 * index(r.s.leader)

    def open_panel():
        d.run("openPanel", instruction_limit=18000000)
        lib.w2c_openGroupPanel(ct.byref(r.turn), ct.byref(panel))
        compare("open portraits")

    def command(n, army=None):
        open_panel()
        extra = (
            ()
            if army is None
            else (next(j for j in range(panel.count) if index(panel.army[j]) == army),)
        )
        native = {
            "join": "joinTileGroups",
            "split": "splitTileGroups",
            "toggle": "toggleGroupArmy",
            "portrait": "selectGroupPortrait",
        }[n]
        scratch_values.clear()
        try:
            d.run(n, *extra, instruction_limit=18000000)
        except Exception:
            print(
                n,
                army,
                [hex(d.cpu.reg_read(reg)) for reg in (UC_X86_REG_CS, UC_X86_REG_IP, UC_X86_REG_SP)],
                flush=True,
            )
            raise
        if scratch_values:
            panel.allocator_slot_one = scratch_values[0]
        getattr(lib, "w2c_" + native)(ct.byref(r.turn), ct.byref(panel), *extra)
        compare((n, army))

    army = 47 if d.case == "saved" else 5
    d.run("selectHuman", d.pool_off + 22 * army, d.pool_seg, instruction_limit=15000000)
    assert lib.w2c_selectArmyGroup(ct.byref(r.turn), ct.byref(r.armies[army]))
    open_panel()
    if d.case == "saved":
        assert panel.count == 3
        for n, a in (("split", None), ("toggle", 47), ("portrait", 77), ("join", None)):
            command(n, a)
        assert r.world.group_count == 3
        assert all(
            (r.armies[i].destination.x, r.armies[i].destination.y) == (47, 49) for i in (47, 77, 122)
        )
        d.run("issueMove", 47, 49, instruction_limit=20000000)
        lib.w2c_moveHumanSelection(ct.byref(r.turn), r.armies[47].destination)
        assert all((r.armies[i].position.x, r.armies[i].position.y) == (47, 49) for i in (47, 77, 122))
        snapshot("regrouped dwarves executed their existing route")
        end_turn(20, 6)
        return
    assert panel.count == 8 and panel.first == 0
    for n, a in (
        ("split", None),
        ("toggle", 11),
        ("toggle", 5),
        ("toggle", 5),
        ("portrait", 26),
        ("join", None),
    ):
        command(n, a)
    assert r.world.group_count == 8 and index(r.s.leader) == 5
    command("split")
    command("toggle", 11)
    assert r.world.group_count == 2 and index(r.s.leader) == 5
    if d.case == "battle":
        d.run("keyboardStep", 4, instruction_limit=24000000)
        result = lib.w2c_stepSelectedGroup(ct.byref(r.turn), 4)
        snapshot("new two-army group attacked the garrison south of Garmisch-P")
        assert result == 3 and combat.city == -1
        assert (combat.won, combat.attacker_losses, combat.defender_losses) == (1, 1, 7)
        assert all(
            (r.armies[i].position.x, r.armies[i].position.y) == (91, 86)
            for i in (26, 27, 32, 84, 116, 200)
        )
        end_turn(21, 4)
        return
    d.run("keyboardStep", 6, instruction_limit=22000000)
    lib.w2c_stepSelectedGroup(ct.byref(r.turn), 6)
    assert all((r.armies[i].position.x, r.armies[i].position.y) == (90, 86) for i in (5, 11))
    assert all(
        (r.armies[i].position.x, r.armies[i].position.y) == (91, 86) for i in (26, 27, 32, 84, 116, 200)
    )
    snapshot("two members left the six defenders in Garmisch-P")
    if d.version == "1.11":
        assert blocks == {0x17E7, 0x1813, 0x186E, 0x18CA, 0x1949, 0x1953}, blocks
    end_turn(21, 4)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("library", "research", "install", "save"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--edition", choices=VERSIONS, action="append")
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    saved = args.save.read_bytes()
    assert (
        hashlib.sha256(saved).hexdigest()
        == "8bbbff56f905335108156dc85fa56318be0c9640462778d7315a59745fc72979"
    )
    lib = ct.CDLL(str(args.library.resolve()))
    types = (args.install / "TERRAIN0/ARMYTYPE.DAT").read_bytes()
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp) / "ROUND.SCN"
        pool = load_parts(saved, path)
        for v in args.edition or VERSIONS:
            directory, digest = VERSIONS[v]
            binary = (
                args.research / "references/local-builds" / directory / "WARLORD2.EXE"
            ).read_bytes()
            assert hashlib.sha256(binary).hexdigest() == digest
            if v == "1.11":
                check_panel_call_targets(binary)
            for case in ("allocator", "party", "battle", "saved"):
                d = HumanDOS(
                    binary, v, args.research / "decompilation" / ("classic-" + v), args.install
                )
                d.case = case
                check(
                    d,
                    lib,
                    path,
                    pool,
                    saved,
                    types,
                    42,
                    encounter=replay,
                    initial_turns=() if case in ("saved", "allocator") else ((20, 6), (21, 0), (21, 2)),
                )
                print(v, case, "matched the original", flush=True)
