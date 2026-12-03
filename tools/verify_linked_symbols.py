"""Validate published Borland-name witnesses directly against both original DOS files."""

from collections import defaultdict
import csv
from hashlib import sha256
import struct

from borland_symbols import original_symbol_records, symbol_segments


def word(image, at):
    return struct.unpack_from("<H", image, at)[0]


def call(image, at):
    if image[at] == 0xE8:
        return at + 3 + struct.unpack_from("<h", image, at + 1)[0], 3
    if image[at] == 0x9A:
        offset, segment = struct.unpack_from("<HH", image, at + 1)
        return 16 * (word(image, 8) + segment) + offset, 5
    raise ValueError(f"Expected direct call at {at:#x}")


def checked_body(image, start, size, digest):
    body = image[start : start + size]
    if len(body) != size or sha256(body).hexdigest() != digest:
        raise ValueError(f"Unverified routine bytes at {start:#x}")
    return body


def verify_body(row, game, donor, start, other, size):
    left = checked_body(game, start, size, row["sha256"])
    right = checked_body(donor, other, size, row["donor_sha256"])
    allowed = set()
    calls = set()
    for field in filter(None, row["direct_call_offsets"].split(",")):
        at = int(field, 16)
        _, width = call(game, start + at)
        _, second = call(donor, other + at)
        if width != second or not 0 <= at <= size - width:
            raise ValueError("Instruction boundary differs")
        allowed.update(range(at + 1, at + width))
        calls.add(at)
    data = set()
    for item in filter(None, row["data_operands"].split(",")):
        field, pair = item.split(":")
        at = int(field, 16)
        a, b = (int(x, 16) for x in pair.split(">"))
        if not 0 <= at <= size - 2 or (word(left, at), word(right, at)) != (a, b):
            raise ValueError("Global address differs from certificate")
        allowed.update((at, at + 1))
        data.add((a, b))
    if any(a != b and i not in allowed for i, (a, b) in enumerate(zip(left, right))):
        raise ValueError("An instruction changed outside the recorded operands")
    return calls, data


def verify_witness(
    row, game, donor, start, other, calls, data, known, game_segments, donor_segments
):
    generation = int(row["generation"])
    sites, operands = set(), set()
    callers = set()
    order = []
    reason = row["witness"]
    mixed = reason == "named caller and global references"
    for index, ref in enumerate(row["references"].split(",")):
        symbol, fields = ref.rsplit("@", 1)
        addresses, pos = fields.split(":")
        g, d = (int(x, 16) for x in addresses.split("/"))
        at = int(pos, 16)
        prior = known.get((row["donor"], g, d))
        if not prior or prior[0] != symbol or prior[1] >= generation:
            raise ValueError(f"Witness {ref} is missing or circular")
        if reason == "named caller" or (mixed and index == 0):
            game_target, width = call(game, g + at)
            donor_target, other_width = call(donor, d + at)
            valid = (
                game_target == start
                and donor_target == other
                and width == other_width
                and 0 <= at <= prior[2] - width
            )
            callers.add(g)
        elif reason == "all direct callees":
            sites.add(at)
            valid = call(game, start + at)[0] == g and call(donor, other + at)[0] == d
        elif reason == "named global reference" or mixed:
            operands.add((word(game, g + at), word(donor, d + at)))
            valid = 0 <= at <= prior[2] - 2
        elif reason == "enclosing named routines":
            order.append(at)
            valid = (
                g - start == d - other == at
                and game_segments[g] == game_segments[start]
                and d in donor_segments
                and donor_segments[d] == donor_segments.get(other)
            )
        else:
            raise ValueError("Unknown symbol evidence")
        if not valid:
            raise ValueError(f"Witness differs in {row['symbol']} at {ref}")
    if reason == "named caller" and int(row["bytes"]) < 16 and len(callers) < 2:
        raise ValueError("Short routine lacks a second named caller")
    if reason == "all direct callees" and (not calls or sites != calls):
        raise ValueError("Incomplete direct callees")
    if (reason == "named global reference" or mixed) and (not data or data != operands):
        raise ValueError("Global reference lacks named evidence")
    if reason == "enclosing named routines" and not (len(order) == 2 and order[0] < 0 < order[1]):
        raise ValueError("Missing flanking routine")


def linked_names(root, editions, seeds, rows, donor_index):
    donors = {}
    for rec in donor_index:
        code = rec["source_under_local_builds"]
        image = (root / "Warlords 2/references/local-builds" / code).read_bytes()
        if sha256(image).hexdigest() != rec["sha256"]:
            raise ValueError(f"Unexpected donor {code}")
        donors[code] = image, original_symbol_records(image), symbol_segments(image)
    labels = {}
    for edition in editions:
        family, version = edition["family"], edition["edition"]
        game = (root / edition["original"]).read_bytes()
        if sha256(game).hexdigest() != edition["sha256"]:
            raise ValueError("Unexpected DOS executable")
        with (root / edition["analysis"] / "functions.tsv").open(
            encoding="utf-8-sig", newline=""
        ) as stream:
            game_segments = {
                int(r.get("input_file_offset") or r["original_file_offset"], 16): (
                    r.get("ghidra_entry") or r["address"]
                ).split(":")[0]
                for r in csv.DictReader(stream, delimiter="\t")
            }
        known, support = {}, defaultdict(set)
        for (f, v, _), r in seeds.items():
            if (f, v) != (family, version):
                continue
            at = int(r["file_offset"], 16)
            for ref in r["donors"].split(" | "):
                code, target = ref.rsplit("@", 1)
                offset = int(target, 16)
                if donors[code][1].get(offset) != {r["symbol"]}:
                    raise ValueError("Borland name differs in initial symbol map")
                known[code, at, offset] = r["symbol"], 0, int(r["bytes"])
                support[at, r["symbol"]].add(code)
        batch = [r for r in rows if (r["family"], r["edition"]) == (family, version)]
        for r in sorted(batch, key=lambda record: int(record["generation"])):
            at, other, size = int(r["file_offset"], 16), int(r["donor_offset"], 16), int(r["bytes"])
            donor, names, donor_segments = donors[r["donor"]]
            if names.get(other) != {r["symbol"]}:
                raise ValueError("Borland TDINFO name differs")
            calls, data = verify_body(r, game, donor, at, other, size)
            verify_witness(
                r, game, donor, at, other, calls, data, known, game_segments, donor_segments
            )
            key = r["donor"], at, other
            if key in known:
                raise ValueError("Duplicate donor witness")
            known[key] = r["symbol"], int(r["generation"]), size
            support[at, r["symbol"]].add(r["donor"])
            k = family, version, r["address"]
            if k in labels and any(
                labels[k][s] != r[s] for s in ("symbol", "file_offset", "sha256", "bytes")
            ):
                raise ValueError("Compiler-name witnesses disagree")
            if k in seeds and seeds[k]["symbol"] != r["symbol"]:
                raise ValueError("Compiler name conflicts with previous evidence")
            labels[k] = r
        if any(len(ds) < 2 for ds in support.values()):
            raise ValueError("Compiler name lacks a second donor")
    valid_editions = {(r["family"], r["edition"]) for r in editions}
    if any((r["family"], r["edition"]) not in valid_editions for r in rows):
        raise ValueError("Unknown release in compiler-name witnesses")
    return labels
