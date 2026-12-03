"""Verify the Deluxe mission-group caller and the retained first occupancy byte."""
import argparse
import ctypes as ct
from pathlib import Path
import struct
from unicorn.x86_const import UC_X86_REG_DS

from verify_armies import Army
from verify_originals import EDITIONS, Original, STACK
from verify_player import SavedPlayer
from verify_production import SavedSession


# Initial occupancy byte, active friendly groups, resulting group number.
CASES = (
    (0, (2, 4, 5), 1), (255, (2, 4, 5), 3),
    (255, (1, 2, 3, 5), 4), (0, (3, 4, 5), 1), (0, (1, 4, 5), 2),
)


def check_stack_writers(original, edition, read):
    # These instructions wrote into a stack address later reused by the allocator.
    # Their overlap depends on the active call chain and the edition.
    for name, offset, encoding in (
        ("resetLegal", 8, "c746fe0000"),                  # local word = 0
        ("executeArmyRoute", 0x3ec, "ff4ee8"),          # decrement party index
        ("disband_surplus_garrison", 0x3e9, "9a06550000"),
        ("lose_hero_to_guardian", 0x5f9, "9a06550000"),
    ):
        expected = bytes.fromhex(encoding)
        assert read(original.entries[name], offset, len(expected)) == expected, (edition, name)
    disband = original.entries["disband_surplus_garrison"]
    opcode, offset = struct.unpack("<BH", read(disband, 0x3e2, 3))
    assert opcode == 0x68
    ds = original.cpu.reg_read(UC_X86_REG_DS)
    diagnostic = bytes(original.cpu.mem_read(16 * ds + offset, 72)).split(b"\0", 1)[0]
    assert diagnostic == b"Disband %d:%s tot %d idl %d del %d Value %d upk %d", edition
    # Follow the combat packet sender to the local receiver's register saves.
    fight = original.entries["runFight"]
    opcode, _, segment = struct.unpack("<BHH", read(fight, 472 + 0x1d2, 5))
    assert opcode == 0x9a
    overlay = read((segment, 0), 0, 32)
    start = overlay.index(bytes.fromhex("558bec"))
    locals_size = 0x1a if edition == "2.2.5-demo" else 0x26
    assert overlay[start:start + 8] == bytes.fromhex("558bec83ec") + bytes([locals_size, 0x56, 0x57])


def check_original(research, edition):
    original = Original(research, edition, checksum_and_fade_services=False)
    hero, order, allocator = (original.entries[name] for name in (
        "assignHeroSiteMission", "orderGarrisonAssault", "nextArmyMissionGroup"))

    def read(entry, offset, count):
        return original.cpu.mem_read(16 * entry[0] + entry[1] + offset, count)

    check_stack_writers(original, edition, read)
    for caller, offset, callee in ((hero, 0x3b3, order), (order, 0x61, allocator)):
        assert read(caller, offset, 5) == struct.pack("<BHH", 0x9a, callee[1], callee[0])
    # The hero planner starts at offset zero in the mission assignment overlay.
    # Its carried-order call precedes the fresh-objective ranking and repeat gate.
    planner = (hero[0], 0)
    opcode, displacement = struct.unpack("<Bh", read(planner, 0x1da, 3))
    assert opcode == 0xe8 and 0x1dd + displacement == hero[1]
    for offset, expected in ((0x1dd, "83c40a"), (0x30b, "ff46f8"),
                             (0x346, "8946fa"), (0x42c, "837efe00741b")):
        instructions = bytes.fromhex(expected)
        assert read(planner, offset, len(instructions)) == instructions
    # mov es:[bx + 8880h + 17], dl. The 22-byte army records start at 8880h.
    assert read(order, 0x15f, 5) == bytes.fromhex("26 88 97 91 88")
    code = read(allocator, 0, 152)
    assert code[0x19] == code[0x2a] == 0xb8
    state = 16 * struct.unpack_from("<H", code, 0x1a)[0]
    armies = 16 * struct.unpack_from("<H", code, 0x2b)[0] + 0x8880
    for initial, occupied, expected in CASES:
        records = bytearray(22 * len(occupied))
        for i, group in enumerate(occupied):
            records[22*i + 5] = 1
            records[22*i + 17] = group
        original.cpu.mem_write(state + 0x110, struct.pack("<H", 1))
        original.cpu.mem_write(state + 0x181, struct.pack("<H", len(occupied)))
        original.cpu.mem_write(armies, bytes(records))
        original.cpu.mem_write(STACK + 0xfcff, bytes([initial]))
        result, _ = original.run("nextArmyMissionGroup")
        assert result == expected, (edition, initial, occupied, result, expected)
    print(f"{edition}: stack writers, receiver frame, caller targets, group write and five allocations verified")


def check_compiled(library):
    lib = ct.CDLL(str(library.resolve()))
    callback = ct.CFUNCTYPE(ct.c_int, ct.c_void_p)
    bind = lib.w2d_bindArmyMissionScratch
    bind.argtypes = [ct.POINTER(SavedSession), callback, ct.c_void_p]
    bind.restype = None
    choose = lib.w2d_nextArmyMissionGroup
    choose.argtypes = [ct.POINTER(SavedSession), ct.c_int]
    choose.restype = ct.c_int
    session, player = SavedSession(), SavedPlayer()
    session.world.side = 1
    session.player = ct.addressof(player)
    for initial, occupied, expected in CASES:
        armies = (Army * len(occupied))()
        for army, group in zip(armies, occupied):
            army.owner = 1
            army.bytes14[3] = group
        session.map.armies = armies
        session.map.army_count = len(occupied)
        read_slot = callback(lambda _: initial)
        bind(ct.byref(session), read_slot, None)
        try:
            assert choose(ct.byref(session), 2) == expected, (initial, occupied)
        finally:
            bind(ct.byref(session), callback(), None)
    print("Compiled allocator: five allocations verified with recorded input")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("research", type=Path, help="Warlords 2 research directory")
    parser.add_argument("library", type=Path, help="compiled Deluxe comparison library")
    args = parser.parse_args()
    for edition in EDITIONS:
        check_original(args.research, edition)
    check_compiled(args.library)
