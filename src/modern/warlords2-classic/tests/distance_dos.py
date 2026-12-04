"""Exercise the original DOS floating-point distance driver and native distance."""
import argparse
import ctypes as ct
import hashlib
from pathlib import Path
import struct

from unicorn import UC_HOOK_INTR
from unicorn.x86_const import (UC_X86_REG_CS, UC_X86_REG_IP, UC_X86_REG_EFLAGS, UC_X86_REG_SS,
                               UC_X86_REG_SP, UC_X86_REG_FPCW, UC_X86_REG_FPTAG)
from compare_dos import Original, VERSIONS, STACK, WORD


def install_distance(dos, binary):
    header = struct.unpack_from("<14H", binary)
    image = binary[header[4] * 16:(header[2] - 1) * 512 + (header[1] or 512)]
    # Follow setStorePath -> far dispatcher -> address written by the game initializer.
    seg, ip = dos.entries["setStorePath"]
    ip, seg = struct.unpack_from("<HH", image, seg * 16 + ip + 0x6d)
    vector = struct.unpack_from("<H", image, seg * 16 + ip + 17)[0]
    segment_write = struct.pack("<BBH", 0xc7, 6, vector + 2)
    write = image.index(segment_write)
    assert image.count(segment_write) == 1
    assert image[write + 6:write + 10] == struct.pack("<BBH", 0xc7, 6, vector)
    seg, ip = struct.unpack_from("<H", image, write + 4)[0], struct.unpack_from("<H", image, write + 10)[0]
    dos.cpu.mem_write(16 * dos.ds + vector, struct.pack("<HH", ip, seg))
    assert dos.entries["lordsDistance"] == (seg, ip)
    # Locate the game's coprocessor handler by its DOS set-vector loop (34h..3Dh).
    loop = image.index(bytes.fromhex("b83425b90a00"))
    assert image[loop - 42:loop - 39] == bytes.fromhex("c746f8")
    assert image[loop - 37:loop - 34] == bytes.fromhex("c746fa")
    handler_ip = struct.unpack_from("<H", image, loop - 39)[0]
    handler_cs = struct.unpack_from("<H", image, loop - 34)[0]
    def dispatch_interrupt(cpu, number, user_data):
        if not 0x34 <= number <= 0x3d:
            return  # Not the coprocessor's: tools/check_function.py answers or stops on it.
        flags = cpu.reg_read(UC_X86_REG_EFLAGS)
        sp = (cpu.reg_read(UC_X86_REG_SP) - 6) & 0xffff
        frame = struct.pack("<3H", cpu.reg_read(UC_X86_REG_IP), cpu.reg_read(UC_X86_REG_CS), flags & 0xffff)
        cpu.mem_write(16 * cpu.reg_read(UC_X86_REG_SS) + sp, frame)
        cpu.reg_write(UC_X86_REG_SP, sp)
        cpu.reg_write(UC_X86_REG_EFLAGS, flags & ~0x300)
        cpu.reg_write(UC_X86_REG_CS, handler_cs)
        cpu.reg_write(UC_X86_REG_IP, handler_ip)
    dos.cpu.hook_add(UC_HOOK_INTR, dispatch_interrupt)
    dos.cpu.mem_write(16 * STACK + 6, bytes((3,)))  # Detected hardware coprocessor.
    dos.cpu.reg_write(UC_X86_REG_FPCW, 0x037f)
    dos.cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("library", type=Path)
    parser.add_argument("research", type=Path)
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    lib = ct.CDLL(str(args.library.resolve()))
    lib.w2c_lordsDistance.argtypes, lib.w2c_lordsDistance.restype = [WORD]*4, WORD
    for version, (directory, digest) in VERSIONS.items():
        binary = (args.research / "references/local-builds" / directory / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(binary).hexdigest() == digest
        dos = Original(binary, version)
        install_distance(dos, binary)
        points = [(111, 155, 111 - dx, 155 - dy) for dx in range(112) for dy in range(156)]
        points.extend(((0, 0, 5, 12), (-32768, 0, 32767, 0), (0, 0, -32768, -32768)))
        for point in points:
            assert lib.w2c_lordsDistance(*point) == dos.run("lordsDistance", *point), (version, point)
        print(f"Classic {version}: {len(points)} original coprocessor distance comparisons.")
