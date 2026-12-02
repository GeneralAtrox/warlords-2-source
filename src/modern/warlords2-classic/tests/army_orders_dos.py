"""Compare selected-army map clicks, orders and route previews with Classic DOS."""
import argparse
import ctypes as ct
import hashlib
from pathlib import Path
import struct

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_SP
from compare_dos import Cache, Move, Point, STACK, CACHE, guarded, ptr, VERSIONS
from gameplay_dos import CELLS, U8, U16, WORD, System, TileMap, PS, WEIGHTS, configure_game
from search_dos import SearchDOS, Rules
from distance_dos import install_distance


class Army(ct.Structure):
    _fields_ = [("position", Point), ("destination", Point), ("points", ct.c_int8),
                ("type", U8), ("owner", U8), ("flags", U16),
                *((name, ct.c_int8) for name in ("base_movement","strength","home_city","experience","upkeep")),
                *((name, U8) for name in ("orders","vector","arrival","reserved"))]


class Preview(ct.Structure):
    _fields_ = [("points", Point * 200), ("endpoint", Point), ("count", WORD), ("cursor", WORD), ("affordable", WORD)]


class Selection(ct.Structure):
    pass


Sel, ArmyPtr = ct.POINTER(Selection), ct.POINTER(Army)
Mouse = ct.CFUNCTYPE(None, Sel, ct.POINTER(Point))
Visible = ct.CFUNCTYPE(ct.c_int, Sel, Point)
Notify = ct.CFUNCTYPE(None, Sel, ct.c_int)
Selection._fields_ = [("system", PS), ("leader", ArmyPtr), ("armies", ArmyPtr * 8),
                      ("status", WORD), ("bonus", WORD), ("multiple", WORD), ("budget", WORD),
                      ("viewport", Point), ("preview", Preview),
                      ("mouse", Mouse), ("visible", Visible), ("notify", Notify)]


class ArmyDOS(SearchDOS):
    def __init__(self, binary, version, folder):
        super().__init__(binary, version, folder)
        install_distance(self, binary)
        a, build, project = (self.location(name) for name in
                             ("setSelectedArmyDestination", "setMoveData", "projectRoute"))
        self.army_services = {self.far_target(a + offset): name for offset, name in
                              [(0x19, "mouse"), (0x74, "visible"), (0xc9, "redraw"),
                               (0x12a, "reject"), (0x187, "refresh")]}
        for address in self.army_services:
            self.cpu.mem_write(address, bytes((0xcb,)))
            self.cpu.hook_add(UC_HOOK_CODE, self.service_order, begin=address, end=address)
        self.leader = self.ds * 16 + self.word(build + 5)
        self.slots = self.ds * 16 + self.word(a + 0x9d)
        self.status = self.ds * 16 + self.word(build + 0x47)
        self.bonus = self.ds * 16 + self.word(build + 0x4e)
        self.multiple = self.ds * 16 + self.word(a + 0x14c)
        self.budget = self.ds * 16 + self.word(a + 0x152)
        self.count = self.ds * 16 + self.word(project + 0x5e)
        self.cursor = self.ds * 16 + self.word(project + 0x58)
        self.affordable = self.ds * 16 + self.word(a + 0x17a)
        self.end = self.ds * 16 + self.word(project + 0x62)
        self.coordinates = self.ds * 16 + self.word(project + 0x39)
        assert self.cursor == self.count + 2 and self.affordable == self.count + 4
        assert self.coordinates == self.end + 4

    def service_order(self, cpu, address, size, data):
        action = self.army_services[address]
        stack = 16 * STACK + cpu.reg_read(UC_X86_REG_SP) + 4
        if action == "mouse":
            off, seg = struct.unpack("<HH", cpu.mem_read(stack, 4))
            cpu.mem_write(16 * seg + off, struct.pack("<hh", *self.mouse_input))
        if action == "visible":
            mode, x, y = struct.unpack("<hhh", cpu.mem_read(stack, 6))
            assert mode == 1
            self.calls.append(("tile", x, y))
            cpu.reg_write(UC_X86_REG_AX, self.visible_input)
        self.calls.append(action)


def run_order(dos, lib, mode, target, team, visible=True, refresh=True, leader=True, blocked=False):
    origin = (10, 10)
    viewport = (4, 3)
    if mode:
        mouse = (16 + 40 * (target[0] - viewport[0]) + 7, 30 + 40 * (target[1] - viewport[1]) + 5)
    else:
        mouse = (400 + 2 * target[0], 30 + 2 * target[1])
    cache, move = Cache(), Move()
    weights, terrain = (WORD * CELLS)(), (U8 * CELLS)(*([17] * CELLS))
    if blocked:
        terrain[target[0] * 156 + target[1]] = 0
    tiles, classes, costs = (U16 * CELLS)(), (U8 * 256)(), (WORD * 12)()
    classes[0], costs[7] = 7, 1
    dos.memory(cache, move, 1, None, terrain, weights)
    dos.cpu.mem_write(dos.tile_base, bytes(tiles))
    dos.cpu.mem_write(dos.class_base, bytes(classes))
    dos.cpu.mem_write(dos.cost_base, bytes(costs))
    for address in (dos.hidden, dos.random, dos.city_flag, dos.city_count):
        dos.cpu.mem_write(address, bytes(2))
    dos.mouse_input, dos.visible_input, dos.calls = mouse, int(visible), []
    dos.scans, dos.headings, dos.port_calls, dos.prepares, dos.computer_turn = 0, [], 0, 0, 0
    for dest, value in ((dos.hidden - 0x124 + 0x177, viewport[0]),
                        (dos.hidden - 0x124 + 0x175, viewport[1]),
                        (dos.status, 1), (dos.bonus, 0), (dos.multiple, int(team)), (dos.budget, 2),
                        (dos.affordable, 72), (dos.cursor, 70), (dos.count, 71)):
        dos.cpu.mem_write(dest, struct.pack("<h", value))
    dos.cpu.mem_write(dos.end, bytes([0x44] * 804))
    army_bytes = bytearray([0xd3] * (8 * 32))
    slots = (ArmyPtr * 8)()
    armies = (Army * 8)()
    for i, army in enumerate(armies):
        army.position, army.destination, army.points = Point(*origin), Point(-8, -7), 4 if leader else -2
        off = i * 32
        struct.pack_into("<hh", army_bytes, off, *origin)
        struct.pack_into("<b", army_bytes, off + 7, army.points)
        struct.pack_into("<hh", army_bytes, off + 18, -8, -7)
        active = i in ((0, 2, 7) if team else (0,))
        if active:
            slots[i] = ct.pointer(army)
        dos.cpu.mem_write(dos.slots + 4 * i, struct.pack("<HH", off, 0xc000) if active else bytes(4))
    dos.cpu.mem_write(0xc0000, bytes(army_bytes))
    dos.cpu.mem_write(dos.leader, struct.pack("<HH", 0, 0xc000) if leader else bytes(4))
    dos.cpu.mem_write(16 * STACK + 0xe000, bytes(0x1e00))
    dos.run("setSelectedArmyDestination", int(mode), int(refresh), instruction_limit=15000000)

    rules, sys = Rules(), System()
    rules.edition = int(dos.version == "1.11")
    sys.ready, sys.cache, sys.weights, sys.terrain = 1, ct.pointer(cache), weights, terrain
    sys.map, sys.search = TileMap(tiles, classes, costs), ct.addressof(rules)
    selection = Selection()
    selection.system, selection.armies = ct.pointer(sys), slots
    if leader:
        selection.leader = slots[0]
    selection.multiple, selection.budget, selection.status = int(team), 2, 1
    selection.viewport = Point(*viewport)
    preview = selection.preview
    ct.memset(ct.byref(preview), 0x44, ct.sizeof(Preview))
    preview.affordable, preview.cursor, preview.count = 72, 70, 71
    events = []
    def read_mouse(_, point):
        point[0] = Point(*mouse)
        events.append("mouse")
    def check_visibility(_, point):
        events.extend((("tile", point.x, point.y), "visible"))
        return int(visible)
    selection.mouse = Mouse(read_mouse)
    selection.visible = Visible(check_visibility)
    selection.notify = Notify(lambda _, event: events.append(("reject","redraw","refresh")[event]))
    lib.w2c_setSelectedArmyDestination(ct.byref(selection), mode, refresh)
    name = (dos.version, mode, target, team, visible, refresh, leader, blocked)
    assert dos.calls == events, (name, dos.calls, events)
    for i, army in enumerate(armies):
        struct.pack_into("<hh", army_bytes, i * 32 + 18, army.destination.x, army.destination.y)
    assert dos.cpu.mem_read(0xc0000, len(army_bytes)) == bytes(army_bytes), name
    assert dos.cpu.mem_read(dos.coordinates, 800) == bytes(preview.points), name
    assert dos.cpu.mem_read(dos.end, 4) == bytes(preview.endpoint), name
    for address, value in ((dos.count,preview.count),(dos.cursor,preview.cursor),(dos.affordable,preview.affordable)):
        assert dos.word(address) == value, (name, hex(address), dos.word(address), value)
    assert bytes(weights) == dos.cpu.mem_read(ptr(WEIGHTS), 2 * CELLS), name
    assert guarded(bytes(cache)) == dos.cpu.mem_read(CACHE * 16, ct.sizeof(cache) + 64), name


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("library", type=Path)
    parser.add_argument("research", type=Path)
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    lib = ct.CDLL(str(args.library.resolve()))
    configure_game(lib)
    lib.w2c_setSelectedArmyDestination.argtypes, lib.w2c_setSelectedArmyDestination.restype = [Sel, WORD, WORD], None
    cases = [(view, target, team) for view in (0, 1) for target in ((10,10), (11,10), (18,12), (25,25))
             for team in (False, True)]
    cases += [(1, (18,12), True, False), (0, (18,12), True, True, False),
              (1, (18,12), True, True, True, False), (0, (18,12), False, True, True, True, True),
              (0, (-2, 3), True, True, True)]
    for version, (directory, digest) in VERSIONS.items():
        binary = (args.research / "references/local-builds" / directory / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(binary).hexdigest() == digest
        dos = ArmyDOS(binary, version, args.research / "decompilation" / ("classic-" + version))
        for case in cases:
            run_order(dos, lib, *case)
        print(f"Classic {version}: {len(cases)} original selected-army order comparisons.")
