"""Recover DOS routine names by comparing whole functions to the shipping tools' Borland symbols."""
import argparse
import csv
from collections import defaultdict
from hashlib import sha256
from pathlib import Path
import re
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_16, CS_GRP_CALL, CS_GRP_JUMP, CS_GRP_RET
from capstone.x86_const import X86_OP_IMM


ROOT = Path(__file__).resolve().parents[1]
DECODER = Cs(CS_ARCH_X86, CS_MODE_16)
DECODER.detail = True


def table(path):
    with path.open(encoding="utf-8-sig", newline="") as stream:
        return list(csv.DictReader(stream, delimiter="\t"))


def routine(image, start, limit, *, reject_indirect_calls=False):
    """Follow every reachable branch; exclude bodies with gaps, tail jumps or undecoded bytes."""
    pending = [0]
    visited = {}
    calls = []
    returns = 0
    while pending:
        i = pending.pop()
        if i in visited:
            continue
        if i < 0 or i >= limit:
            return
        ins = next(DECODER.disasm(image[start + i:start + min(i + 15, limit)], i, count=1), None)
        if not ins or ins.mnemonic in {"hlt", "ud2", "int3", "iret", "ljmp"}:
            return
        visited[i] = ins.size
        if ins.group(CS_GRP_RET):
            returns += 1
            continue
        if ins.group(CS_GRP_JUMP) or ins.mnemonic.startswith(("loop", "jcxz")):
            if len(ins.operands) != 1 or ins.operands[0].type != X86_OP_IMM:
                return
            pending.append(ins.operands[0].imm)
            if ins.mnemonic == "jmp":
                continue
        if ins.group(CS_GRP_CALL):
            if ins.bytes[0] == 0xe8 and ins.size == 3:
                calls.append((i, "near", ins.operands[0].imm))
            elif ins.bytes[0] == 0x9a and ins.size == 5:
                offset, segment = struct.unpack_from("<HH", ins.bytes, 1)
                calls.append((i, "far", segment * 16 + offset))
            elif reject_indirect_calls:
                return
        pending.append(i + ins.size)
    end = 0
    for start_ip, length in sorted(visited.items()):
        if start_ip != end:
            return
        end += length
    if returns and end >= 16 and len(visited) >= 5:
        return image[start:start + end], calls


def normalized(body, calls):
    result = bytearray(body)
    for position, mode, _ in calls:
        width = 2 if mode == "near" else 4
        result[position + 1:position + 1 + width] = bytes(width)
    return bytes(result)


def original_symbol_records(image):
    """Resolve static names directly from the TDINFO block attached to this executable."""
    page_bytes, pages = struct.unpack_from("<HH", image, 2)
    debug = ((pages - 1) * 512 + (page_bytes or 512) + 15) & ~15
    td = image[debug:]
    if td[:4] != bytes.fromhex("fb521003"):
        raise ValueError("Missing Borland TDINFO header")
    name_bytes = struct.unpack_from("<I", td, 4)[0]
    names = [b""] + td[-name_bytes:].split(b"\0")[:-1]
    if len(names) != struct.unpack_from("<H", td, 8)[0] + 1:
        raise ValueError("Invalid TDINFO name count")
    count = struct.unpack_from("<H", td, 14)[0]
    table_start = 48 + struct.unpack_from("<H", td, 46)[0]
    header = 16 * struct.unpack_from("<H", image, 8)[0]
    grouped = defaultdict(set)
    for index, _, offset, segment, flags in struct.iter_unpack("<4HB", td[table_start:table_start + 9 * count]):
        pos = header + 16 * segment + offset
        if flags == 0 and pos < debug:
            grouped[pos].add(names[index].decode("cp437"))
    return grouped


def get_donors(collection):
    symbols = collection / "decompilation/symbols"
    signatures = defaultdict(list)
    for donor in table(symbols / "index.tsv"):
        origin = donor["source_under_local_builds"]
        image = (collection / "references/local-builds" / origin).read_bytes()
        if sha256(image).hexdigest() != donor["sha256"]:
            raise ValueError(f"Wrong donor: {origin}")
        header = 16 * struct.unpack_from("<H", image, 8)[0]
        by_pos = original_symbol_records(image)
        for start, labels in by_pos.items():
            if len(labels) != 1:
                continue
            name, = labels
            if not re.fullmatch(r"_{1,3}[A-Za-z]\w*", name):
                continue
            result = routine(image, start, min(4096, len(image) - start))
            if not result:
                continue
            body, calls = result
            if image.count(body) != 1:
                continue
            targets = []
            for pos, mode, target in calls:
                destination = (start if mode == "near" else header) + target
                callee = by_pos.get(destination, set())
                targets.append(next(iter(callee)) if len(callee) == 1 else "")
            signatures[normalized(body, calls)].append((name, origin, start, body, targets))
    return signatures


def match_release(research, release, signatures):
    image = (research / release["original"]).read_bytes()
    if sha256(image).hexdigest() != release["sha256"]:
        raise ValueError(f"Wrong game: {release['original']}")
    folder = research / release["analysis"]
    key = "input_file_offset" if release["family"].endswith("deluxe") else "original_file_offset"
    index = {int(r[key], 16): r for r in table(folder / "functions.tsv")}
    header = 16 * struct.unpack_from("<H", image, 8)[0]
    candidates = []
    signature_frequency = defaultdict(int)
    for pos, r in index.items():
        # Whole-body recovery must independently terminate in both the donor and the game.
        result = routine(image, pos, min(4096, len(image) - pos))
        if not result:
            continue
        body, calls = result
        signature = normalized(body, calls)
        origins = signatures.get(signature)
        if not origins:
            continue
        signature_frequency[signature] += 1
        address = r.get("address") or r["ghidra_entry"]
        candidates.append((pos, address, body, calls, signature, origins))
    found = {}
    while True:
        added = {}
        for start, address, body, calls, signature, origins in candidates:
            if start in found or signature_frequency[signature] != 1 or image.count(body) != 1:
                continue
            names = {d[0] for d in origins}
            if len(names) != 1:
                continue
            resolved = [found.get((start if mode == "near" else header) + target, ("",))[0]
                        for _, mode, target in calls]
            exact = [d for d in origins if d[3] == body]
            if len({d[1] for d in exact}) >= 2:
                donors = exact
                proof = "byte-identical complete reachable routine"
            elif calls and all(resolved):
                donors = [d for d in origins if resolved == d[4]]
                proof = "only direct-call operands differ; every called target already identified"
            else:
                continue
            if len({d[1] for d in donors}) < 2:
                continue
            name, = names
            added[start] = (name, address, len(body), sha256(body).hexdigest(), proof,
                            ",".join(resolved) if donors != exact else "",
                            " | ".join(f"{d[1]}@{d[2]:#x}" for d in sorted(donors, key=lambda d: d[1])))
        if not added:
            break
        found.update(added)
    return [(release["family"], release["edition"], row[1], hex(start), row[0], *row[2:])
            for start, row in found.items()]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("research", type=Path)
    args = parser.parse_args()
    signatures = get_donors(args.research / "Warlords 2")
    output = []
    for release in table(ROOT / "research/editions.tsv"):
        results = match_release(args.research, release, signatures)
        print(release["edition"], len(results), flush=True)
        output.extend(results)
    with (ROOT / "research/donor-symbols.tsv").open("w", encoding="utf-8", newline="") as stream:
        writer = csv.writer(stream, delimiter="\t", lineterminator="\n")
        writer.writerow("family edition address file_offset symbol bytes sha256 verification callees donors".split())
        writer.writerows(sorted(output))


if __name__ == "__main__":
    main()
