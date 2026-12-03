"""Identify additional DOS names from matching compiled routines and independently named calls."""

import argparse
import csv
import io
from bisect import bisect_right
from collections import defaultdict
from dataclasses import dataclass, field
from functools import lru_cache
from hashlib import sha256
import re
import struct
from pathlib import Path

from capstone.x86_const import X86_OP_MEM, X86_REG_BP, X86_REG_DS, X86_REG_SP
from borland_symbols import original_symbol_records, symbol_segments
from match_donor_symbols import DECODER, ROOT, normalized, routine, table


@dataclass
class Function:
    name: str
    start: int
    body: bytes
    shape: bytes
    calls: dict
    data: dict


@lru_cache(maxsize=30000)
def data_operands(body):
    """Keep stack fields, small indexed structure fields, immediates and ports.
    Large indexed DS offsets can refer to global arrays. Their encoded address
    and all agreeing or conflicting uses remain available to the verifier."""
    fields = []
    for ins in DECODER.disasm(body, 0):
        if ins.disp_size != 2:
            continue
        for operand in ins.operands:
            if operand.type != X86_OP_MEM:
                continue
            mem = operand.mem
            if (
                mem.segment in (0, X86_REG_DS)
                and mem.base not in (X86_REG_SP, X86_REG_BP)
                and (not mem.base and not mem.index or (mem.disp & 0xFFFF) >= 512)
            ):
                fields.append(ins.address + ins.disp_offset)
    return tuple(fields)


@dataclass
class Image:
    functions: dict = field(default_factory=dict)
    by_shape: dict = field(default_factory=lambda: defaultdict(list))
    incoming: dict = field(default_factory=lambda: defaultdict(list))
    segments: dict = field(default_factory=dict)


def mz_end(raw):
    tail, pages = struct.unpack_from("<HH", raw, 2)
    return (pages - 1) * 512 + (tail or 512)


def decode(raw, entries, limit):
    result = Image()
    header = 16 * struct.unpack_from("<H", raw, 8)[0]
    starts = sorted(pos for pos in entries if header <= pos < limit)
    for i, start in enumerate(starts):
        stop = starts[i + 1] if i + 1 < len(starts) else limit
        decoded = routine(
            raw,
            start,
            min(4096, stop - start),
            reject_indirect_calls=True,
            min_bytes=4,
            min_instructions=2,
        )
        if not decoded:
            continue
        body, calls = decoded
        shape = bytearray(normalized(body, calls))
        fields = data_operands(body)
        data = {at: struct.unpack_from("<H", body, at)[0] for at in fields}
        for at in fields:
            shape[at : at + 2] = b"\0\0"
        targets = {at: (start if mode == "near" else header) + target for at, mode, target in calls}
        fn = Function(entries[start], start, body, bytes(shape), targets, data)
        result.functions[start] = fn
        result.by_shape[fn.shape].append(fn)
        for at, dest in targets.items():
            result.incoming[dest].append((start, at))
    return result


def donors(root):
    result = {}
    collection = root / "Warlords 2"
    for row in table(collection / "decompilation/symbols/index.tsv"):
        code = row["source_under_local_builds"]
        raw = (collection / "references/local-builds" / code).read_bytes()
        if sha256(raw).hexdigest() != row["sha256"]:
            raise ValueError(f"Wrong symbol donor: {code}")
        labels = {}
        for start, names in original_symbol_records(raw).items():
            name = next(iter(names)) if len(names) == 1 else ""
            labels[start] = name if re.fullmatch(r"_{1,3}[A-Za-z]\w*", name) else ""
        image = decode(raw, labels, mz_end(raw))
        image.segments = symbol_segments(raw)
        result[code] = image
    return result


def game_image(root, release):
    raw = (root / release["original"]).read_bytes()
    if sha256(raw).hexdigest() != release["sha256"]:
        raise ValueError(f"Wrong game: {release['original']}")
    rows = table(root / release["analysis"] / "functions.tsv")
    entries = {
        int(r.get("input_file_offset") or r["original_file_offset"], 16): r.get("ghidra_entry")
        or r["address"]
        for r in rows
    }
    game = decode(raw, entries, mz_end(raw))
    game.segments = {pos: address.split(":")[0] for pos, address in entries.items()}
    return game


def original_pairs(game, donor, seeds, code):
    known = {}
    for r in seeds:
        game_at = int(r["file_offset"], 16)
        for ref in r["donors"].split(" | "):
            file, off = ref.rsplit("@", 1)
            if file != code:
                continue
            original_at = int(off, 16)
            source = donor.functions.get(original_at)
            target = game.functions.get(game_at)
            if target and source and source.shape == target.shape and source.name == r["symbol"]:
                known[game_at] = original_at
    return known


def proposals(game, donor):
    # Keep pairs unique in both indexes. Competing donor names in another
    # program are also rejected before any new cross-reference can seed a pass.
    result = {}
    for shape, peers in game.by_shape.items():
        matches = donor.by_shape.get(shape, ())
        if len(peers) == len(matches) == 1 and matches[0].name:
            result[peers[0].start] = matches[0]
    return result


def proof(game, target, donor, candidate, known, reverse, landmarks, globals_at):
    # An old name must identify the same destination on every already known
    # outgoing or incoming call present at a corresponding instruction.
    outgoing = []
    all_known = True
    for pos, address in target.data.items():
        earlier = globals_at.get(address)
        if earlier and set(earlier) != {candidate.data[pos]}:
            return
    for at, dest in target.calls.items():
        other = candidate.calls[at]
        if (dest in known and known[dest] != other) or (
            other in reverse and reverse[other] != dest
        ):
            return
        if dest in known:
            outgoing.append((at, dest, other))
        else:
            all_known = False
    incoming = []
    for caller, site in game.incoming[target.start]:
        if caller not in known:
            continue
        other = known[caller]
        if donor.functions[other].calls.get(site) != candidate.start:
            return
        incoming.append((site, caller, other))
    for caller, site in donor.incoming[candidate.start]:
        if caller in reverse and game.functions[reverse[caller]].calls.get(site) != target.start:
            return
    short = len(target.body) < 16
    if incoming and (not short or len({v[1] for v in incoming}) >= 2):
        return "named caller", sorted(incoming)
    if not short and all_known and outgoing:
        return "all direct callees", sorted(outgoing)
    if target.data:
        uses = []
        for site, addr in target.data.items():
            matches = globals_at.get(addr, {})
            if set(matches) != {candidate.data[site]}:
                break
            uses.append(min(matches[candidate.data[site]]))
        else:
            if not short:
                return "named global reference", sorted(set(uses))
            if incoming:
                return "named caller and global references", [min(incoming), *sorted(set(uses))]
    if candidate.start not in donor.segments:
        return
    group = (
        game.segments[target.start],
        donor.segments[candidate.start],
        candidate.start - target.start,
    )
    marks = landmarks.get(group, [])
    split = bisect_right(marks, target.start)
    if 0 < split < len(marks):
        left, right = marks[split - 1], marks[split]
        return "enclosing named routines", [
            (left - target.start, left, known[left]),
            (right - target.start, right, known[right]),
        ]
    return None


def recover(game, donor_images, seeds, version, family):
    known = {code: original_pairs(game, d, seeds, code) for code, d in donor_images.items()}
    proposals_by_donor = {code: proposals(game, d) for code, d in donor_images.items()}
    candidates = defaultdict(dict)
    names = {int(row["file_offset"], 16): row["symbol"] for row in seeds}
    for code, entries in proposals_by_donor.items():
        for at, candidate in entries.items():
            candidates[at][code] = candidate
    candidates = {
        at: by
        for at, by in candidates.items()
        if len(by) >= 2 and len({f.name for f in by.values()}) == 1
    }
    output = []
    generation = 0
    while True:
        generation += 1
        added = []
        reverse = {c: {b: a for a, b in pairs.items()} for c, pairs in known.items()}
        landmarks, globals_at = {}, {}
        for code, pairs in known.items():
            donor = donor_images[code]
            marks = defaultdict(list)
            data = defaultdict(lambda: defaultdict(list))
            for g, d in sorted(pairs.items()):
                if d in donor.segments:
                    marks[game.segments[g], donor.segments[d], d - g].append(g)
                for site, addr in game.functions[g].data.items():
                    data[addr][donor.functions[d].data[site]].append((site, g, d))
            landmarks[code], globals_at[code] = marks, data
        for at, by in candidates.items():
            found = []
            target = game.functions[at]
            name = next(iter(by.values())).name
            if at in names and names[at] != name:
                continue
            for code, candidate in by.items():
                if at in known[code] or candidate.start in reverse[code]:
                    continue
                witness = proof(
                    game,
                    target,
                    donor_images[code],
                    candidate,
                    known[code],
                    reverse[code],
                    landmarks[code],
                    globals_at[code],
                )
                if witness:
                    found.append((code, candidate, witness))
            if not found:
                continue
            prior = sum(at in pairs for pairs in known.values())
            if prior + len(found) < 2:
                continue
            for code, candidate, (kind, references) in found:
                added.append((code, at, candidate.start))
                fields = ",".join(
                    f"{k:#x}:{v:#x}>{candidate.data[k]:#x}" for k, v in target.data.items()
                )
                refs = ",".join(
                    f"{donor_images[code].functions[dref].name}@{gref:#x}/{dref:#x}:{site:#x}"
                    for site, gref, dref in references
                )
                calls = ",".join(hex(pos) for pos in target.calls)
                output.append(
                    (
                        family,
                        version,
                        target.name,
                        hex(at),
                        name,
                        len(target.body),
                        sha256(target.body).hexdigest(),
                        generation,
                        code,
                        hex(candidate.start),
                        kind,
                        refs,
                        fields,
                        calls,
                        sha256(candidate.body).hexdigest(),
                    )
                )
        if not added:
            break
        for code, at, other in added:
            known[code][at] = other
    return output


HEADER = "family edition address file_offset symbol bytes sha256 generation donor donor_offset witness references data_operands direct_call_offsets donor_sha256".split()


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("research", type=Path)
    p.add_argument("--edition")
    p.add_argument("--write", action="store_true")
    args = p.parse_args()
    if args.edition and args.write:
        p.error("Generating the index requires all editions.")
    donor_images = donors(args.research)
    seeds = table(ROOT / "research/donor-symbols.tsv")
    all_rows = []
    for release in table(ROOT / "research/editions.tsv"):
        version = release["edition"]
        if args.edition and args.edition != version:
            continue
        base = [r for r in seeds if (r["family"], r["edition"]) == (release["family"], version)]
        rows = recover(
            game_image(args.research, release), donor_images, base, version, release["family"]
        )
        print(
            version,
            len({r[2] for r in rows}),
            len(rows),
            "symbol correspondences and witnesses",
            flush=True,
        )
        all_rows.extend(rows)
    if args.edition:
        return
    stream = io.StringIO(newline="")
    writer = csv.writer(stream, delimiter="\t", lineterminator="\n")
    writer.writerow(HEADER)
    writer.writerows(sorted(all_rows))
    path = ROOT / "research/linked-donor-symbols.tsv"
    if args.write:
        path.write_bytes(stream.getvalue().encode())
    elif path.read_text(encoding="utf-8") != stream.getvalue():
        raise ValueError("Compiler-name witnesses differ")


if __name__ == "__main__":
    main()
