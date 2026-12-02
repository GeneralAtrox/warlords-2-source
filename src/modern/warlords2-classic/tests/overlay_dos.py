"""Load one original DOS overlay routine using the executable's FBOV records."""
import csv
import struct


def load_overlay(dos, binary, research, name, end_ip=None, full_segment=False):
    seg, ip = dos.entries[name]
    address = f"{seg+0x1000:04x}:{ip:04x}"
    with (research / "functions.tsv").open() as stream:
        entry = next(r for r in csv.DictReader(stream, delimiter="\t") if r["address"] == address)
    start = int(entry["original_file_offset"], 16)
    size = int(entry["body_bytes"])
    if end_ip is not None:
        # A separately established fall-through fragment and shared epilogue.
        assert end_ip > ip + size
        size = end_ip - ip
    body = bytearray(binary[start:start+size])
    mz = struct.unpack_from("<14H", binary)
    header = mz[4]*16
    end = (mz[2]-1)*512 + (mz[1] or 512)
    assert binary[end:end+4] == b"FBOV"
    _, table, nseg = struct.unpack_from("<3I", binary, end+4)
    for i in range(nseg):
        stub, _, flags, _ = struct.unpack_from("<4H", binary, table+i*8)
        if flags != 3:
            continue
        off, code_size, fix_size, entries = struct.unpack_from("<I3H", binary, header+stub*16+4)
        code = end+16+off
        if code + ip != start:
            continue
        if full_segment:
            ip, size = 0, code_size
            body = bytearray(binary[code:code + size])
        fixed = []
        for (where,) in struct.iter_unpack("<H", binary[code+code_size:code+code_size+fix_size]):
            relative = where-ip
            if 0 <= relative < size:
                selector = struct.unpack_from("<H", body, relative)[0]
                assert selector%8 == 0 and selector//8 < nseg
                resolved = struct.unpack_from("<H", binary, table+selector)[0]
                struct.pack_into("<H", body, relative, resolved)
                fixed.append(relative)
        dos.cpu.mem_write(seg*16+ip, bytes(body))
        dos.cpu.ctl_remove_cache(seg*16+ip, seg*16+ip+size)
        # The live overlay manager changes these INT 3F stubs into far jumps when loaded.
        for j in range(entries):
            thunk = stub*16 + 32 + j*5
            assert binary[header+thunk:header+thunk+2] == bytes((0xcd,0x3f))
            entry = struct.unpack_from("<H", binary, header+thunk+2)[0]
            if full_segment or entry == ip:
                dos.cpu.mem_write(thunk, struct.pack("<BHH", 0xea, entry, seg))
                dos.cpu.ctl_remove_cache(thunk, thunk+5)
        return sorted(fixed)
    raise ValueError(f"No FBOV overlay contains {name} at 0x{start:x}")
