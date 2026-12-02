"""Locate direct calls in the six Deluxe DOS releases, including their overlays."""
import argparse
from bisect import bisect_right
from collections import defaultdict
import csv
import hashlib
import io
from pathlib import Path
import runpy
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_16

from verify_maps import ROOT, read_table


FLATTENER_HASH = "640baae5621a015b9f6c377c08294c4cd5e7164a858a2e02b2c0bd7aeb64b9f3"
HEADER = "edition caller site target original_file_offset original_bytes relocated_bytes".split()


def address(seg, ip):
    return f"{seg:04x}:{ip:04x}"


def call_sites(decoder, code, start):
    """Follow reachable instructions within a single indexed function's extent."""
    pending = [start]
    visited = {}
    sites = []
    while pending:
        ip = pending.pop()
        while start <= ip < start + len(code) and ip not in visited:
            offset = ip - start
            ins = next(decoder.disasm_lite(code[offset:offset + 15], ip, 1), None)
            if ins is None:
                break
            _, size, mnemonic, operand = ins
            visited[ip] = size
            raw = code[offset:offset + size]
            if (raw[:1] == b"\xe8" and size == 3) or (raw[:1] == b"\x9a" and size == 5):
                sites.append((ip, raw))
            if mnemonic.startswith(("ret", "iret")) or mnemonic in ("ljmp", "hlt", "ud2", "int3"):
                break
            if mnemonic.startswith(("j", "loop")):
                # Capstone Intel operands give a single immediate for a relative branch.
                try:
                    dest = int(operand, 0) & 65535
                except ValueError:
                    dest = None
                if dest is not None:
                    pending.append(dest)
                if mnemonic == "jmp":
                    break
            ip += size
    # A branch into the middle of another decoded instruction gives ambiguous boundaries.
    previous_end = start
    for ip, length in sorted(visited.items()):
        if ip < previous_end:
            return []
        previous_end = ip + length
    return sorted(sites)


def release_calls(research, edition, unpack):
    image = (research / edition["original"]).read_bytes()
    if hashlib.sha256(image).hexdigest() != edition["sha256"]:
        raise ValueError(f"Unexpected executable for {edition['edition']}")
    original = unpack(image)
    flat, mapping = original.flatten()
    folder = research / edition["analysis"]
    if flat != (folder / "flat-analysis.exe").read_bytes():
        raise ValueError(f"Overlay image differs for {edition['edition']}")
    header = 16 * struct.unpack_from("<H", flat, 8)[0]
    ranges = [(seg + 0x1000, low, high, original.hdr + 16*seg + low)
              for seg, high, flags, low in original.segments if flags == 1 and high > low]
    if len(original.stubs) != len(mapping["overlays"]):
        raise ValueError("Overlay count differs from the original executable")
    for stub, overlay in zip(original.stubs, mapping["overlays"]):
        ranges.append((overlay["code"] + 0x1000, 0, overlay["size"], original.ovr_base + stub["fileofs"]))
    ranges.sort(key=lambda r: 16*r[0] + r[1])
    range_starts = [16*seg + lo for seg, lo, _, _ in ranges]
    entries = defaultdict(list)
    linear = defaultdict(list)
    indexed = set()
    for row in read_table(folder / "functions.tsv"):
        seg, ip = (int(s, 16) for s in row["ghidra_entry"].split(":"))
        absolute = 16*seg + ip
        block = bisect_right(range_starts, absolute) - 1
        if block < 0:
            raise ValueError(f"Unknown code range for {row['ghidra_entry']}")
        owner, low, high, base = ranges[block]
        offset = absolute - 16*owner
        if not low <= offset < high or int(row["input_file_offset"], 16) != base + offset - low:
            raise ValueError(f"Unverified file position for {row['ghidra_entry']}")
        entries[block].append(offset)
        linear[absolute].append((seg, ip))
        indexed.add((seg, ip))
    decode = Cs(CS_ARCH_X86, CS_MODE_16)
    observed = {(r["caller_entry"], r["callee_entry"]) for r in read_table(folder / "direct-calls.tsv")}
    for block, starts in sorted(entries.items()):
        seg, low, high, base = ranges[block]
        starts = sorted(set(starts))
        for first, end in zip(starts, starts[1:] + [high]):
            aliases = linear[16*seg + first]
            if len(aliases) != 1:
                continue
            caller_seg, caller_ip = aliases[0]
            caller = address(caller_seg, caller_ip)
            position = header + 16*(seg - 0x1000) + first
            code = flat[position:position + end - first]
            for ip, instruction in call_sites(decode, code, first):
                src = base + ip - low
                raw = image[src:src + len(instruction)]
                if instruction[0] == 0xe8:
                    if raw != instruction:
                        continue
                    target = (seg, (ip + 3 + struct.unpack_from("<h", raw, 1)[0]) & 65535)
                else:
                    if raw[0] != 0x9a:
                        continue
                    dest_ip, dest_seg = struct.unpack_from("<HH", instruction, 1)
                    target = (dest_seg + 0x1000, dest_ip)
                if target not in indexed:
                    aliases = linear.get(16*target[0] + target[1], [])
                    if len(aliases) != 1:
                        continue
                    target = aliases[0]
                callee = address(*target)
                if (caller, callee) not in observed:
                    continue
                yield (edition["edition"], caller,
                       address(caller_seg, caller_ip + ip - first), callee,
                       hex(src), raw.hex(), instruction.hex())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("research", type=Path)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    flattener = args.research / "Warlords 2/references/jstrand-classic/tools/exe.py"
    if hashlib.sha256(flattener.read_bytes()).hexdigest() != FLATTENER_HASH:
        raise ValueError("Unexpected overlay reader")
    unpack = runpy.run_path(str(flattener))["Exe"]
    output = io.StringIO(newline="")
    writer = csv.writer(output, delimiter="\t", lineterminator="\n")
    writer.writerow(HEADER)
    for release in read_table(ROOT / "research/editions.tsv"):
        if release["family"] != "warlords2-deluxe": continue
        rows = list(release_calls(args.research, release, unpack))
        print(f"{release['edition']}: {len(rows)} direct call locations", flush=True)
        writer.writerows(rows)
    path = ROOT / "research/deluxe-call-sites.tsv"
    if args.write:
        path.write_bytes(output.getvalue().encode())
    elif path.read_text(encoding="utf-8") != output.getvalue():
        raise ValueError("Deluxe direct call locations differ")


if __name__ == "__main__":
    main()
