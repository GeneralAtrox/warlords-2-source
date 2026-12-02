"""Run seeded combat and plain-field movement encounters against six original W2 executables."""
import argparse
import ctypes as ct
import hashlib
import itertools
import math
import struct
from pathlib import Path

from unicorn.x86_const import UC_X86_REG_DS
from verify_armies import Army, PA, configure_army
from verify_gameplay import City, EDITIONS, Gameplay, I16, Point, STACK, U8, configure, native_library
from verify_orders import Controller, Orders, configure_orders
from verify_originals import HERE, U16, U32, read_rows

I8 = ct.c_int8


class Side(ct.Structure):
    _fields_ = [("count", I8)] + [(name, I8 * 32) for name in ("types", "strength", "hits", "alive")]


class Battle(ct.Structure):
    _fields_ = [("attackers", Side), ("defenders", Side)] + [
        (name, I16) for name in ("large_dice", "tutorial", "attacker_human", "defender_side", "unopposed")
    ] + [("casualties", U8), ("losses", U8 * 40), ("seed", U32)]


EVENT = ct.CFUNCTYPE(None, ct.c_void_p, ct.c_int, Point, I16, PA)


class Roster(ct.Structure):
    _fields_ = [("attackers", PA * 8), ("defenders", PA * 32), ("side", I16),
                ("tile_class", U8), ("flags", U8), ("context", ct.c_void_p), ("event", EVENT)]


def signatures(lib):
    lib.w2d_srand.argtypes = [ct.POINTER(U32), U16]
    lib.w2d_rand.argtypes, lib.w2d_rand.restype = [ct.POINTER(U32)], I16
    lib.w2d_xDice.argtypes, lib.w2d_xDice.restype = [ct.POINTER(U32), I16, I16, I16], I16
    lib.w2d_runFight.argtypes, lib.w2d_runFight.restype = [ct.POINTER(Battle)], I16
    lib.w2d_clearArmyRecord.argtypes = [PA]
    lib.w2d_getCityAt.argtypes, lib.w2d_getCityAt.restype = [ct.POINTER(City), I16, I16, I16], I16
    lib.w2d_resolveFieldEncounter.argtypes = [ct.POINTER(Orders), I16, ct.POINTER(Battle), ct.POINTER(Roster)]
    lib.w2d_resolveFieldEncounter.restype = I16


def compare_donor(dos, research, version):
    build = 'deluxe-dos-2.2.4-gog'
    donor = (research / 'references/local-builds' / build / 'W2GEO.EXE').read_bytes()
    symbols = read_rows(research / 'decompilation/symbols' / (build + '-W2GEO.tsv'))
    raw = (research / "references/local-builds" / EDITIONS[version] / "W2.EXE").read_bytes()
    functions = read_rows(research / "decompilation" / ("deluxe-" + version) / "functions.tsv")
    scope, = [row for row in read_rows(HERE / 'combat-coverage.tsv') if row['edition'] == version and row['full_routine_entry'].endswith(':0b3e')]
    entry = scope['full_routine_entry']
    start = int(next(r['input_file_offset'] for r in functions if r['ghidra_entry'] == entry), 16)
    assert int(scope['original_file_offset'], 16) == start
    length = int(scope['full_routine_bytes'])
    assert hashlib.sha256(raw[start:start+length]).hexdigest() == scope['full_routine_sha256']
    seg, off = dos.entries['runFight']
    assert f'{seg+0x1000:04x}:{off+472:04x}' == entry
    for name, size, operands in [('rand', 38, (2, 6, 0x19, 0x1c, 0x1f)),
                                 ('srand', 17, (8, 0xd)),
                                 ('xDice', 133, (0x25, 0x33, 0x49))]:
        row, = [r for r in symbols if r['symbol'] == '_' + name and r['static_image_file_offset']]
        at = int(row['static_image_file_offset'], 16)
        seg, off = dos.entries[name]
        address = f"{seg+0x1000:04x}:{off:04x}"
        start = int(next(r["input_file_offset"] for r in functions if r["ghidra_entry"] == address),16)
        game = bytearray(raw[start:start+size])
        original = bytearray(donor[at:at + size])
        for off in operands:
            game[off:off+2] = original[off:off+2] = bytes(2)
        assert game == original, name
    assert dos.word(dos.location('srand', 8)) == dos.word(dos.location('rand', 2))
    assert dos.word(dos.location('srand', 0xd)) == dos.word(dos.location('rand', 6))
    assert struct.unpack('<HH', dos.cpu.mem_read(dos.location('xDice', 0x25), 4)) == dos.entries['rand'][::-1]


class Combat:
    def __init__(self, dos):
        self.dos = dos
        ds = dos.cpu.reg_read(UC_X86_REG_DS) * 16
        self.seed = ds + dos.word(dos.location('rand', 6))
        self.base = ds + dos.word(dos.location('runFight', 0x1f)) - 0xcb4
        self.gs = 16 * dos.word(dos.location('runFight', 0x72))
        assert struct.unpack('<f', dos.cpu.mem_read(ds + dos.word(dos.location('xDice', 0x33)), 4))[0] == 32767

    def stage(self, b, side=3):
        dos, base = self.dos, self.base
        for index, (team, capacity) in enumerate(((b.attackers, 8), (b.defenders, 32))):
            for offset, attr in [(0xbec, 'alive'), (0xc3c, 'types'), (0xc64, 'hits'), (0xc8c, 'strength')]:
                dos.cpu.mem_write(base + offset + 8 * index, bytes(getattr(team, attr))[:capacity])
            dos.cpu.mem_write(base + 0xcb4 + index, bytes([team.count]))
        dos.cpu.mem_write(base + 0xb7c, bytes([b.casualties]) + bytes(b.losses))
        dos.cpu.mem_write(base + 0xb7a, struct.pack('<h', b.unopposed))
        dos.cpu.mem_write(self.gs + 0x126, struct.pack('<h', b.large_dice))
        dos.cpu.mem_write(self.gs + 0x12e, struct.pack('<h', b.tutorial))
        dos.cpu.mem_write(self.gs + 0xd0 + 2 * side, struct.pack('<h', int(not b.attacker_human)))
        dos.cpu.mem_write(base + 0xbc2, bytes([side, b.defender_side]))
        dos.cpu.mem_write(self.seed, struct.pack('<I', b.seed))

    def compare(self, b):
        dos, base = self.dos, self.base
        for index, (team, capacity) in enumerate(((b.attackers, 8), (b.defenders, 32))):
            for offset, attr in [(0xbec, 'alive'), (0xc3c, 'types'), (0xc64, 'hits'), (0xc8c, 'strength')]:
                assert dos.cpu.mem_read(base + offset + 8 * index, capacity) == bytes(getattr(team, attr))[:capacity], attr
        assert dos.cpu.mem_read(base + 0xb7c, 41) == bytes([b.casualties]) + bytes(b.losses)
        assert dos.word(base + 0xb7a) == b.unopposed
        assert dos.cpu.mem_read(self.seed, 4) == struct.pack('<I', b.seed)


def battle_fixture(seed, a, d, faces=0, tutorial=0):
    b = Battle()
    b.seed, b.large_dice, b.unopposed, b.casualties = seed, faces, 19, 37
    b.tutorial, b.attacker_human, b.defender_side = tutorial, 1, 15 if tutorial else 2
    b.losses[:] = [0xa5] * 40
    for side, n, delta in ((b.attackers, a, 1), (b.defenders, d, 3)):
        side.count = n
        for i in range(32):
            side.strength[i], side.hits[i], side.alive[i] = (i * 3 + delta) % 14 - 2, i % 3, 1
            side.types[i] = (i * 5 + delta) % 28
    if tutorial:
        b.attackers.types[0] = 28
    return b


def arithmetic(core, lib):
    dos = core.dos
    checks = 0
    for seed in (0, 1, 0x1357, 0xfffe, 0xffff):
        s = U32(0xaabbccdd)
        lib.w2d_srand(ct.byref(s), seed)
        dos.run('srand', seed)
        for _ in range(16):
            assert dos.run('rand')[0] == lib.w2d_rand(ct.byref(s))
            assert dos.cpu.mem_read(core.seed, 4) == bytes(s)
            checks += 1
    for count, faces, modifier in itertools.product((-2, 0, 1, 2, 11), (-19, 0, 1, 20, 24, 32767), (-7, 0, 32767)):
        s = U32(0x9374bbca)
        dos.cpu.mem_write(core.seed, bytes(s))
        ax, _ = dos.run('xDice', count, faces, modifier)
        assert I16(ax).value == lib.w2d_xDice(ct.byref(s), count, faces, modifier), (count, faces, modifier)
        assert dos.cpu.mem_read(core.seed, 4) == bytes(s)
        checks += 1
    # FPU division can round just below an integral product (e.g. 1085 / 32767 × 151).
    # Invert the LCG to select dice at boundary values directly.
    multiplier_inverse = pow(0x015a4e35, -1, 2**32)
    for faces in (7,31,151,217,-151,-217,32767,-32767):
        step = 32767 // math.gcd(32767, abs(faces)) if abs(faces) != 32767 else 251
        for roll in range(0,32768,step):
            s = U32(((roll*65536-1)*multiplier_inverse) % 2**32)
            dos.cpu.mem_write(core.seed,bytes(s))
            ax,_ = dos.run('xDice',1,faces,32767)
            assert I16(ax).value == lib.w2d_xDice(ct.byref(s),1,faces,32767),(roll,faces)
            assert dos.cpu.mem_read(core.seed,4) == bytes(s)
            checks += 1
    for seed, n, dice, tutorial in itertools.product((1, 292, 0xfecc4), ((0,0),(0,2),(1,0),(1,1),(3,5),(8,32)), (0,1), (0,1)):
        b = battle_fixture(seed, *n, dice, tutorial)
        core.stage(b)
        ax, _ = dos.run('runFight', instruction_limit=5000000)
        assert ax == lib.w2d_runFight(ct.byref(b))
        core.compare(b)
        checks += 1
    b = battle_fixture(0x4012, 1, 1)
    b.attackers.strength[0] = b.defenders.strength[0] = 30
    core.stage(b)
    assert dos.run('runFight', instruction_limit=10000000)[0] == lib.w2d_runFight(ct.byref(b)) == 0
    core.compare(b)
    return checks + 1


def structures(core, controller, lib):
    dos = core.dos
    for value in (0, 1, 0x55, 0xaa, 0xff):
        data = bytes(((value+i*value) & 255) for i in range(22))
        army = Army.from_buffer_copy(data)
        dos.cpu.mem_write(STACK+0x400, data)
        dos.run('clearArmyRecord', 0x400, STACK >> 4)
        lib.w2d_clearArmyRecord(ct.byref(army))
        assert bytes(army) == dos.cpu.mem_read(STACK+0x400, 22)
    cities = (City*3)(City(Point(10, 11), 1), City(Point(11, 12), 2), City(Point(32767, -32768), 3))
    controller.write(controller.count_at, len(cities))
    for i, city in enumerate(cities):
        dos.cpu.mem_write(controller.city_at + 65*i, bytes(city.position))
    for x,y in itertools.product((9,10,11,12,32767,-32768),(10,11,12,13,-32768,-32767)):
        assert I16(dos.run('getCityAt', x,y)[0]).value == lib.w2d_getCityAt(cities,len(cities),x,y),(x,y)
    return 41


class FieldCombat:
    """Supply loopback transport while keeping the retail command writers, switch and receivers."""
    def __init__(self, controller, core):
        self.c, self.core, self.dos = controller, core, core.dos
        d = self.dos
        seg, off = d.entries["runFight"]
        # Two adjacent exports: complete duel engine followed by battle result application.
        d.entries["apply"] = (seg, off + 472)
        apply = d.location("apply")

        def target(name, delta):
            at = d.location(name, delta)
            assert d.cpu.mem_read(at, 1) == b'\x9a'
            off, seg = struct.unpack('<2H', d.cpu.mem_read(at+1, 4))
            return seg, off

        d.entries['killSender'] = target('apply', 0x1d2)
        d.entries['syncSender'] = target('apply', 0x220)
        net = d.entries['killSender'][0]
        switch = bytes(d.cpu.mem_read(net*16,32)).index(b'\x55\x8b\xec')
        d.entries['commandSwitch'] = (net, switch)
        assert d.cpu.mem_read(d.location('commandSwitch'), 3) == b'\x55\x8b\xec'
        assert target('apply', 0x85) == d.entries['getCityAt']
        self.sync_start = d.location('syncSender')
        self.events = []
        self.point = Point()
        self.active = False
        self.city_packet = None
        self.city_views = []

        def simple(kind, argc=0):
            def record(cpu,*_):
                if not self.active: return
                if argc:
                    p = struct.unpack('<'+'h'*argc, d.args(2*argc))
                    if self.city_packet:
                        self.city_views.append((kind, p[0], p[1]))
                    else:
                        assert (p[0],p[1]) == (self.point.x,self.point.y)
                    if argc == 3: assert p[2] == 1
                self.events.append((kind, 1 if argc == 3 else 0, None))
            return record

        for delta, kind, argc in [(0xa,0,0),(0xf,1,0),(0x2fc,4,0),(0x301,5,0),(0x306,6,0),
                                  (0x326,8,0),(0x384,9,2),(0x396,10,3)]:
            d.patch_call('apply', delta, simple(kind, argc))

        def packet(cpu, *_):
            msg,off,seg,n = struct.unpack('<4H', d.args(8))
            if msg == 0x4a:
                assert n == 0
                return
            expected = {0x12:2, 0x13:24, 0x23:0, 0x24:6}
            if self.city_packet: expected.update({7:4, 0x11:24, 0x14:67, 0x1d:4, 0x22:0, 0x27:4, 0x51:6, 0x52:6, 0x53:6, 0x55:6})
            assert n == expected[msg], (hex(msg), n)
            payload = bytes(d.cpu.mem_read(seg*16+off,n)) if n else b''
            if msg in (0x12,0x13):
                index = struct.unpack_from('<H',payload)[0]
                if msg == 0x13:
                    assert payload[2:] == bytes(d.cpu.mem_read(self.c.armies+22*index,22))
                self.events.append((2 if msg==0x12 else 3,0,index))
            elif msg == 0x24:
                x,y,owner = struct.unpack('<3h',payload)
                if self.city_packet:
                    self.city_views.append((7,x,y))
                else:
                    assert (x,y) == (self.point.x,self.point.y)
                self.events.append((7,owner,None))
            elif msg == 0x23:
                if self.active or not self.city_packet: self.events.append((11,0,None))
            else:
                self.city_packet(msg,payload)
            d.cpu.mem_write(STACK+0x7000,struct.pack('<BBHH',0,0,msg,n)+payload)

        d.patch_call('killSender', 0x34, packet)
        d.patch_call('killSender', 0x4c, lambda *_: None)
        tx_seg, tx_off = target('killSender', 0x34)
        # At the network boundary dispatch each data packet immediately. 0x4a ends a
        # sender transaction. Payload generation and handling both run in DOS code.
        loopback = (b'\x55\x89\xe5\x83\x7e\x06\x4a\x74\x0e\x68'
                    + struct.pack('<H',STACK>>4) + b'\x68\x00\x70\x9a'
                    + struct.pack('<HH',switch,net) + b'\x83\xc4\x04\x5d\xcb')
        d.cpu.mem_write(tx_seg*16+tx_off, loopback)

    def case(self, lib, seed, group, boat):
        c,d,base = self.c,self.dos,self.core.base
        # Movement-only tests represent synchronizing records as an external service.
        # Enable its original writer after the order has arrived at the enemy.
        self.active = False
        d.cpu.mem_write(self.sync_start, b'\xcb')
        d.cpu.ctl_remove_cache(self.sync_start,self.sync_start+8)
        o,m,move,armies = c.order_fixture(group,0,3,12)
        for i,r in enumerate(armies):
            r.kind = (i+1)%27
            if i in (7,8,9):
                r.position = Point(14,12)
                r.owner = 2
        c.sync(m,armies)
        result = lib.w2d_orderSelectedArmy(ct.byref(o),14,12,0)
        assert d.run('orderSelectedArmy',14,12,0,instruction_limit=8000000)[0] == result == 3
        c.compare_order(o,m,armies)
        self.active = True
        self.point = o.encounter
        assert (self.point.x,self.point.y) == (14,12)
        ids = (1,0,3) if group else (1,)
        defenders = (7,8,9)
        b = battle_fixture(seed,len(ids),len(defenders))
        roster = Roster()
        roster.side,roster.tile_class = 3,0
        flags_at = 2*(self.point.y*112+self.point.x)+1
        m.tiles[flags_at] |= 0x20 if boat else 0
        roster.flags = m.tiles[flags_at]
        d.cpu.mem_write(d.map_base+flags_at,bytes([roster.flags]))
        for team,refs,numbers,ptr_offset in [(b.attackers,roster.attackers,ids,0xcb6),
                                             (b.defenders,roster.defenders,defenders,0xcd6)]:
            for slot,index in enumerate(numbers):
                refs[slot] = ct.pointer(armies[index])
                team.types[slot] = armies[index].kind
                d.cpu.mem_write(base+ptr_offset+4*slot,c.ptr(index))
        # Use both overwhelming attack and overwhelming defence cases.
        for team,attacking in [(b.attackers,True),(b.defenders,False)]:
            for slot in range(team.count):team.strength[slot] = 16 if attacking == bool(seed%2) else 2
        self.core.stage(b,roster.side)
        c.write(base+0xba9,self.point.y);c.write(base+0xbb1,self.point.x)
        d.cpu.mem_write(base+0xbba,bytes([0,roster.flags]))
        d.cpu.mem_write(c.ds+d.word(d.location('apply',0x15)),bytes(4))
        d.cpu.mem_write(self.sync_start,b'\x55')
        d.cpu.ctl_remove_cache(self.sync_start,self.sync_start+8)
        self.events = []
        native = []
        native_points = []
        def record(ctx,kind,point,value,army):
            native_points.append((point.x,point.y))
            index = (ct.addressof(army.contents)-ct.addressof(armies))//22 if army else None
            native.append((kind,value,index))
        roster.event = EVENT(record)
        won = d.run('runFight',instruction_limit=2000000)[0]
        assert d.run('apply',won,self.point.x,self.point.y,instruction_limit=4000000)[0] == 1
        assert won == lib.w2d_resolveFieldEncounter(ct.byref(o),result,ct.byref(b),ct.byref(roster))
        self.core.compare(b)
        assert all(value == (self.point.x,self.point.y) for value in native_points)
        assert self.events == native,(self.events,native)
        assert bytes(armies) == d.cpu.mem_read(c.armies,ct.sizeof(armies))
        assert ct.string_at(m.tiles,2*112*156) == d.cpu.mem_read(d.map_base,2*112*156)
        assert d.word(c.count) == o.count
        for address,army in [(c.selected,m.selected)]+[(c.group+4*i,army) for i,army in enumerate(m.group)]:
            index = (ct.addressof(army.contents)-ct.addressof(armies))//22 if army else None
            assert d.cpu.mem_read(address,4) == (c.ptr(index) if army else bytes(4))
        return won


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('library',type=Path)
    parser.add_argument('--research',type=Path,required=True)
    args = parser.parse_args()
    if not __debug__:raise SystemExit('Run Python without -O to enable comparisons.')
    lib = native_library(args.library)
    configure(lib); configure_army(lib); configure_orders(lib); signatures(lib)
    for version in EDITIONS:
        d = Gameplay(args.research,version)
        compare_donor(d,args.research,version)
        d.setup()
        controller = Controller(d,lib)
        core = Combat(d)
        n = arithmetic(core,lib) + structures(core,controller,lib)
        field = FieldCombat(controller,core)
        outcomes = [field.case(lib,*scenario) for scenario in itertools.product((1,2,3,4),(0,1),(0,1))]
        assert set(outcomes) == {0,1}
        print(f'{version}: {n} battle/RNG/record cases and {len(outcomes)} movement-to-combat cases passed.',flush=True)


if __name__ == '__main__':
    main()
