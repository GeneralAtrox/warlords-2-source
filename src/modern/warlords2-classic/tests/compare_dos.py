"""Compare compiled path-cache functions with the three original DOS executables.

Usage: python compare_dos.py path/to/comparison-library "ResearchFiles/Warlords 2/references/local-builds"
Requires the Python unicorn package. Original inputs are opened read-only.
"""
import argparse
import csv
import ctypes as ct
import hashlib
from pathlib import Path
import struct

from unicorn import Uc, UC_ARCH_X86, UC_MODE_16, UC_HOOK_CODE
from unicorn.x86_const import (UC_X86_REG_AX, UC_X86_REG_CS, UC_X86_REG_DS, UC_X86_REG_DX,
                               UC_X86_REG_IP, UC_X86_REG_SP, UC_X86_REG_SS)


VERSIONS = {
    "1.02": ("classic-dos-1.02", "9f9147af74d6b616b93fa0188dfdaff162a347b0202b7d2473cad8ee88922bc2"),
    "1.02a": ("classic-dos-1.02a-update", "aaaf2242f41bcfdb9b99593522ce5512433a0fa59bb1c0b8a11254fcdaf14040"),
    "1.11": ("classic-dos-1.11-update", "457618d9da5179649b03b1deba7770a01d64a51fa1af01302d722e122b1edc8f"),
}
NAME_MAP = Path(__file__).resolve().parents[1] / "name-map.tsv"
SLOT_COUNT, PATH_BYTES = 20, 200
STACK, MOVE, CACHE, PATH, STOP, DISTANCE = (0x8000, 0x6000, 0x7000, 0x6200, 0x9000, 0x9500)
START = 32  # Guards before and after each output buffer.
WORD = ct.c_int16


class Point(ct.Structure):
    _fields_ = [("x", WORD), ("y", WORD)]


class Entry(ct.Structure):
    _fields_ = [("count", WORD), ("status", WORD), ("bonus", WORD), ("origin", Point),
                ("to", Point), ("path", ct.c_uint8 * PATH_BYTES)]


class Move(ct.Structure):
    _fields_ = [("origin", Point), ("to", Point), ("bonus", WORD), ("status", WORD),
                ("path", ct.c_uint8 * PATH_BYTES)]


class Cache(ct.Structure):
    _fields_ = [("slots", Entry * SLOT_COUNT)]


Distance = ct.CFUNCTYPE(WORD, WORD, WORD, WORD, WORD)


def declare(compiled, symbol, args, result):
    func = getattr(compiled, "w2c_" + symbol)
    func.argtypes = args
    func.restype = result


def configure(compiled):
    cache, move = ct.POINTER(Cache), ct.POINTER(Move)
    declare(compiled, "clearStore", [cache, ct.c_uint], None)
    declare(compiled, "clearStorePaths", [cache, ct.c_int], None)
    declare(compiled, "onStorePath", [cache, Point, ct.c_uint], ct.c_int)
    declare(compiled, "checkThisStore", [cache, move, ct.c_uint], ct.c_int)
    declare(compiled, "checkStore", [cache, move, ct.c_int], ct.c_int)
    declare(compiled, "setStorePath", [cache, WORD, move, ct.c_int, Distance], None)
    declare(compiled, "lordsCurmv0", [ct.POINTER(Point), ct.c_uint8], ct.c_int)


def ptr(segment):
    return segment * 16 + START


def guarded(data):
    return bytes([0xa7]) * START + data + bytes([0xb9]) * START


class Original:
    def __init__(self, binary, version):
        h = struct.unpack_from("<14H", binary)
        header = h[4] * 16
        end = (h[2] - 1) * 512 + (h[1] or 512)
        image = binary[header:end]
        self.cpu = Uc(UC_ARCH_X86, UC_MODE_16)
        self.cpu.mem_map(0, 1 << 20)
        self.cpu.mem_write(0, image)
        self.ds = struct.unpack_from("<H", image, 1)[0]
        self.entries = {}
        with NAME_MAP.open(encoding="utf-8") as tsv:
            for row in csv.DictReader(tsv, delimiter="\t"):
                if row["edition"] == version:
                    seg, off = (int(word, 16) for word in row["address"].split(":"))
                    self.entries[row["name"].removeprefix("w2c_")] = seg - 0x1000, off

        def entry(name):
            seg, off = self.entries[name]
            return seg * 16 + off

        def callee(at):
            assert image[at] == 0x9a
            off, seg = struct.unpack_from("<HH", image, at + 1)
            return seg * 16 + off

        clear = entry("clearStore")
        assert image[clear + 0x14] == 0xa3
        self.cache_pointer = self.ds * 16 + struct.unpack_from("<H", image, clear + 0x15)[0]
        guard = entry("clearStorePaths") + 4
        assert image[guard:guard + 2] == bytes.fromhex("833e")
        self.ready = self.ds * 16 + struct.unpack_from("<H", image, guard + 2)[0]
        self.lock = callee(clear + 8)
        unlock = self.unlock = callee(clear + 0x92)
        self.lock_hook = None  # tools/check_hooks.py answers mem_lock itself when it sets this.
        # Keep the DOS distance dispatcher. Supply its indirect callback as the game would.
        dispatcher = callee(entry("setStorePath") + 0x6c)
        indirect = dispatcher + 15
        assert image[indirect:indirect + 2] == bytes.fromhex("ff1e")
        distance_vector = self.ds * 16 + struct.unpack_from("<H", image, indirect + 2)[0]
        self.cpu.mem_write(distance_vector, struct.pack("<HH", 0, DISTANCE))
        assert callee(entry("onStorePath") + 0x73) == entry("lordsCurmv0")
        for address in (self.lock, unlock, DISTANCE * 16):
            self.cpu.mem_write(address, bytes([0xcb]))  # Return from an external service.
        for address in (self.lock, DISTANCE * 16):
            self.cpu.hook_add(UC_HOOK_CODE, self.service, begin=address, end=address)

    def service(self, cpu, address, size, user_data):
        if address == self.lock and self.lock_hook:
            self.lock_hook(cpu)
        elif address == self.lock:
            cpu.reg_write(UC_X86_REG_AX, START)
            cpu.reg_write(UC_X86_REG_DX, CACHE)
        else:
            sp = cpu.reg_read(UC_X86_REG_SP)
            args = struct.unpack("<4h", cpu.mem_read(STACK * 16 + sp + 4, 8))
            self.distance_calls.append(args)
            cpu.reg_write(UC_X86_REG_AX, self.metric(*args) & 0xffff)

    def prepare(self, cache, move, ready, metric):
        self.metric, self.distance_calls = metric, []
        self.cpu.mem_write(CACHE * 16, guarded(bytes(cache)))
        self.cpu.mem_write(self.cache_pointer, struct.pack("<2H", START, CACHE))
        self.cpu.mem_write(self.ready, struct.pack("<H", ready))
        self.cpu.mem_write(ptr(MOVE), bytes(move)[:12] + struct.pack("<2H", START, PATH))
        self.cpu.mem_write(PATH * 16, guarded(bytes(move.path)))

    def run(self, name, *args, instruction_limit=200000):
        cpu = self.cpu
        cs, ip = self.entries[name]
        stack = [0, STOP] + [word & 0xffff for word in args]
        cpu.mem_write(STACK * 16 + 0xfe00, struct.pack("<" + "H" * len(stack), *stack))
        for reg, value in ((UC_X86_REG_CS, cs), (UC_X86_REG_IP, ip), (UC_X86_REG_DS, self.ds),
                           (UC_X86_REG_SS, STACK), (UC_X86_REG_SP, 0xfe00)):
            cpu.reg_write(reg, value)
        cpu.emu_start(cs * 16 + ip, STOP * 16, count=instruction_limit)
        assert (cpu.reg_read(UC_X86_REG_CS), cpu.reg_read(UC_X86_REG_IP)) == (STOP, 0)
        assert cpu.reg_read(UC_X86_REG_SP) == 0xfe04
        return ct.c_int16(cpu.reg_read(UC_X86_REG_AX)).value


def setup():
    cache, move = Cache(), Move()
    move.origin, move.to = Point(4, 8), Point(10, 11)
    move.status, move.bonus = -4, 7
    move.path[:] = [2, 2, 3, 4, 255] + [i % 9 for i in range(195)]
    for slot, s in enumerate(cache.slots):
        s.origin, s.to = Point(4, 8), Point(10, 11)
        s.count, s.status, s.bonus = 3, move.status, move.bonus
        s.path[:] = move.path[:]
        s.path[-1] = slot + 31
    return cache, move


def compare(compiled, dos, name, cache, move, value=0, metric=lambda x, y, u, v: x - u):
    trace = []

    @Distance
    def callback(*args):
        trace.append(args)
        return metric(*args)

    dos.prepare(cache, move, int(bool(value)), metric)
    api = getattr(compiled, "w2c_" + name)
    if name == "setStorePath":
        distance, full = value
        result = api(ct.byref(cache), distance, ct.byref(move), full, callback)
        observed = dos.run(name, distance, START, MOVE, full)
    elif name in ("clearStore", "clearStorePaths"):
        result = api(ct.byref(cache), value)
        observed = dos.run(name, value) if name == "clearStore" else dos.run(name)
    elif name in ("checkStore", "checkThisStore"):
        result = api(ct.byref(cache), ct.byref(move), value)
        observed = dos.run(name, START, MOVE, value)
    elif name == "onStorePath":
        result = api(ct.byref(cache), move.origin, value)
        observed = dos.run(name, move.origin.x, move.origin.y, value)
    else:
        raise ValueError(name)
    case = (name, value)
    assert result is None or result == observed, (case, result, observed)
    assert trace == dos.distance_calls, (case, trace, dos.distance_calls)
    assert guarded(bytes(cache)) == dos.cpu.mem_read(CACHE * 16, ct.sizeof(cache) + 2 * START), case
    assert guarded(bytes(move.path)) == dos.cpu.mem_read(PATH * 16, PATH_BYTES + 2 * START), case
    assert bytes(move)[:12] == dos.cpu.mem_read(ptr(MOVE), 12), case


def verify(compiled, dos):
    count = 0
    for i in range(SLOT_COUNT):
        compare(compiled, dos, "clearStore", *setup(), i)
        count += 1
    for flag in (0, 1):
        compare(compiled, dos, "clearStorePaths", *setup(), flag)
        count += 1
    for x, y in ((0, 0), (111, 0), (111, 155), (0, 155), (65, 80),
                 (130, 170), (-1, 0), (32767, 32767), (-32768, -32768)):
        for direction in range(9):
            pt = Point(x, y)
            dos.cpu.mem_write(ptr(MOVE), bytes(pt))
            observed = dos.run("lordsCurmv0", START, MOVE, START + 2, MOVE, direction)
            assert compiled.w2c_lordsCurmv0(ct.byref(pt), direction) == observed
            assert bytes(pt) == dos.cpu.mem_read(ptr(MOVE), 4)
            count += 1
    for slot in (0, 7, 19):
        for pos in ((4, 8), (5, 8), (6, 8), (7, 9), (7, 10), (100, 40)):
            for name in ("onStorePath", "checkThisStore"):
                cache, move = setup()
                move.origin = Point(*pos)
                compare(compiled, dos, name, cache, move, slot)
                count += 1
    for directions, origin, goal in (([255] * 200, (4, 8), (4, 8)),
                                      ([7] * 200, (0, 0), (0, 1)),
                                      ([8] * 200, (8, 8), (9, 9)),
                                      ([8] * 198 + [2, 8], (4, 8), (5, 8))):
        for name in ("onStorePath", "checkThisStore"):
            cache, move = setup()
            cache.slots[10].path[:] = directions
            cache.slots[10].origin, move.origin = Point(*origin), Point(*goal)
            compare(compiled, dos, name, cache, move, 10)
            count += 1
    for attribute in ("status", "bonus", "to_x", "to_y"):
        cache, move = setup()
        if attribute.startswith("to_"):
            setattr(move.to, attribute[-1], -51)
        else:
            setattr(move, attribute, -51)
        compare(compiled, dos, "checkThisStore", cache, move, 1)
        count += 1
    for full in (0, 1):
        for hit in range(-1, 20):
            cache, move = setup()
            for slot in range(20):
                cache.slots[slot].status = move.status if slot == hit else move.status + 1
            compare(compiled, dos, "checkStore", cache, move, full)
            count += 1
        compare(compiled, dos, "checkStore", *setup(), full)
        count += 1
    for empty in range(-1, 20):
        for length in (1, 6, 7):
            cache, move = setup()
            if empty >= 0:
                cache.slots[empty].count = 0
            # Tied minima at 4 and 12. Both C and DOS must call the metric with identical arguments.
            for i, entry in enumerate(cache.slots):
                entry.to.x = 10 if i in (4, 12) else 17
                entry.to.y = 20 + i
            compare(compiled, dos, "setStorePath", cache, move, (length, 1))
            count += 1
    for length in (-3, 10000, 10001):
        compare(compiled, dos, "setStorePath", *setup(), (length, 1), metric=lambda *_: 10000)
        count += 1
    compare(compiled, dos, "setStorePath", *setup(), (0, 0))
    return count + 1


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("library", type=Path)
    parser.add_argument("local_builds", type=Path)
    args = parser.parse_args()
    assert ct.sizeof(Entry) == 214 and ct.sizeof(Move) == 212
    compiled = ct.CDLL(str(args.library.resolve()))
    configure(compiled)
    for version, (directory, checksum) in VERSIONS.items():
        data = (args.local_builds / directory / "WARLORD2.EXE").read_bytes()
        if hashlib.sha256(data).hexdigest() != checksum:
            raise ValueError(f"Executable hash mismatch for Classic {version}")
        cases = verify(compiled, Original(data, version))
        print(f"Warlords II Classic {version}: {cases} cases matched")
