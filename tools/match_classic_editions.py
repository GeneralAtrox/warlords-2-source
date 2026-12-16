"""Match Classic editions by reachable instructions and recursively verified targets.

Regenerate the original direct-call anchors from the binaries on every run.
Classic adds relocation-masked matches, including cycles with no open static
targets. A unique shared name in the independent C name maps can establish
a callee interface. Indirect sites do not identify runtime destinations.
--deluxe retains the original direct-call comparison with bounded entries.
"""

import argparse
import csv
import io
from collections import Counter, defaultdict
from dataclasses import dataclass, replace
from hashlib import sha256
from pathlib import Path

from classic_correspond import Correspondence, Verified
from classic_decode import Edition
from classic_labels import hand_labels
from match_donor_symbols import ROOT, normalized, routine, table


@dataclass
class Entry:
    address: str
    body: bytes
    callees: tuple
    file_offset: int


def load_release(research, release, *, deluxe_sites=None, bound_by_entry=False):
    image = (research / release["original"]).read_bytes()
    if sha256(image).hexdigest() != release["sha256"]:
        raise ValueError(f"Wrong executable for {release['edition']}")
    folder = research / release["analysis"]
    if deluxe_sites is None:
        graph = {(r["caller"], r["call_site"]): r["callee"] for r in table(folder / "calls.tsv")}
        address_key, offset_key = "address", "original_file_offset"
    else:
        graph = {(r["caller"], r["site"]): r["target"] for r in deluxe_sites}
        address_key, offset_key = "ghidra_entry", "input_file_offset"
    entries = table(folder / "functions.tsv")
    offsets = sorted({int(row[offset_key], 16) for row in entries})
    next_offset = dict(zip(offsets, offsets[1:] + [len(image)]))
    index = defaultdict(list)
    for row in entries:
        offset = int(row[offset_key], 16)
        stop = next_offset[offset] if bound_by_entry else len(image)
        result = routine(image, offset, min(4096, stop - offset), reject_indirect_calls=True)
        if not result:
            continue
        body, calls = result
        address = row[address_key]
        seg, ip = address.split(":")
        callees = tuple(
            graph.get((address, f"{seg}:{(int(ip, 16) + pos) & 65535:04x}")) for pos, _, _ in calls
        )
        index[normalized(body, calls)].append(Entry(address, body, callees, offset))
    return {signature: entries[0] for signature, entries in index.items() if len(entries) == 1}


def match(reference, other):
    """A caller is accepted only after every callee pair has been established."""
    common = reference.keys() & other.keys()
    mapped = {}
    while True:
        more = {}
        for signature in common:
            a, b = reference[signature], other[signature]
            if a.address in mapped or len(a.callees) != len(b.callees):
                continue
            if all(left and right and mapped.get(left) == right for left, right in zip(a.callees, b.callees)):
                more[a.address] = b.address
        if not more:
            return mapped
        mapped.update(more)


def negative_checks(v):
    """Change one decoded operand at a time, keeping the signature fixed."""
    c = v.c
    seen = set()
    for a, b in sorted(v.indexed(v.closed).items()):
        f = c.B.bodies[b]
        for j, (kind, value) in enumerate(f.ops):
            if kind not in ("code", "ds", "seg", "imm") or kind in seen or (a, j) in v.near:
                continue
            ops = list(f.ops)
            ops[j] = kind, ("ffff:ffff" if kind == "code" else (value + 1) & 65535)
            try:
                c.B.bodies[b] = replace(f, ops=tuple(ops))
                if not v.check(a, b):
                    raise ValueError((kind, "altered operand accepted", a, b))
                seen.add(kind)
            finally:
                c.B.bodies[b] = f
        if len(seen) == 4:
            break
    if len(seen) != 4:
        raise ValueError(("missing negative test", seen))
    a, b = min(c.seeds.items())
    f = c.B.bodies[b]
    try:
        c.B.bodies[b] = replace(f, tokens=f.tokens[:-1])
        if not v.check(a, b):
            raise ValueError("truncated instruction sequence accepted")
    finally:
        c.B.bodies[b] = f


def check_anchors(left, right, baseline, other, seeds):
    """The original walk emits calls in DFS order. Compare paired edges as a multiset."""
    if len(seeds) != {"1.02a": 179, "1.11": 176}[right.ed] or len(set(seeds.values())) != len(seeds):
        raise ValueError(f"Missing or duplicate original anchors for {right.ed}")
    for signature, a in baseline.items():
        if a.address not in seeds:
            continue
        b = other[signature]
        for edition, entry in ((left, a), (right, b)):
            body = edition.bodies[entry.address]
            if (
                body.size != len(entry.body)
                or body.digest != sha256(entry.body).hexdigest()
                or edition.entries[entry.address] != entry.file_offset
            ):
                raise ValueError(f"Anchor bytes disagree at {edition.ed} {entry.address}")
        old = zip(a.callees, b.callees, strict=True)
        new = zip(left.bodies[a.address].values("code"), right.bodies[b.address].values("code"), strict=True)
        if Counter(old) != Counter(new):
            raise ValueError(f"Anchor edges disagree at {right.ed} {b.address}")


def masked_rows(left, right, baseline, other, seeds, labels):
    check_anchors(left, right, baseline, other, seeds)
    verified = Verified(Correspondence(left, right, seeds))
    negative_checks(verified)
    strict = verified.indexed(verified.closed)
    print(
        f"{right.ed}: {len(seeds)} anchors, {len(verified.indexed(verified.local))} local, "
        f"{len(strict)} recursive, 0 contradictions",
        flush=True,
    )
    for a, b in sorted(strict.items()):
        if a in seeds:  # Retain the original row, including its call order.
            continue
        f, g = left.bodies[a], right.bodies[b]
        # verify_maps hashes a contiguous file range. check_stops also uses this
        # length to translate offsets. Keep it to the entry run, even if the walk
        # checked more instructions after a gap or before the entry point.
        x, y = left.entry_bytes(a), right.entry_bytes(b)
        if len(x) != len(y):
            raise ValueError(f"Entry lengths differ at {a} and {b}")
        evidence = "reachable instructions and recursive targets (masked operands)"
        if f.size != len(x):
            evidence += f", entry span hashed ({f.size} reachable bytes)"
        if f.indirect:
            evidence += f", {f.indirect} indirect sites"
        label, line = labels.get(a, ("", ""))
        yield (
            right.ed,
            a,
            b,
            hex(left.entries[a]),
            hex(right.entries[b]),
            label,
            line,
            len(x),
            sha256(x).hexdigest(),
            sha256(y).hexdigest(),
            ",".join(f.values("code")),
            ",".join(g.values("code")),
            evidence,
        )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("research", type=Path)
    parser.add_argument("--write", action="store_true")
    parser.add_argument("--deluxe", action="store_true", help="Compare Deluxe with Classic 1.02")
    args = parser.parse_args()
    releases = table(ROOT / "research/editions.tsv")
    (source,) = [r for r in releases if r["family"] == "warlords2-classic" and r["edition"] == "1.02"]
    family = "warlords2-deluxe" if args.deluxe else "warlords2-classic"
    baseline = load_release(args.research, source, bound_by_entry=args.deluxe)
    left = None if args.deluxe else Edition(args.research, source).decode()
    sites = defaultdict(list)
    if args.deluxe:
        for row in table(ROOT / "research/deluxe-call-sites.tsv"):
            sites[row["edition"]].append(row)
    labels = hand_labels(args.research)
    rows = []
    for release in releases:
        if release == source or release["family"] != family:
            continue
        other = load_release(
            args.research,
            release,
            bound_by_entry=args.deluxe,
            deluxe_sites=sites[release["edition"]] if args.deluxe else None,
        )
        matched = match(baseline, other)
        for signature, a in baseline.items():
            if a.address not in matched:
                continue
            b = other[signature]
            label, line = labels.get(a.address, ("", ""))
            evidence = "complete original bytes" if a.body == b.body else "only direct call operands differ"
            rows.append(
                (
                    release["edition"],
                    a.address,
                    b.address,
                    hex(a.file_offset),
                    hex(b.file_offset),
                    label,
                    line,
                    len(a.body),
                    sha256(a.body).hexdigest(),
                    sha256(b.body).hexdigest(),
                    ",".join(a.callees),
                    ",".join(b.callees),
                    evidence,
                )
            )
        if args.deluxe:
            print(f"{release['edition']}: {len(matched)} verified instruction and callee matches", flush=True)
        else:
            right = Edition(args.research, release).decode()
            rows.extend(masked_rows(left, right, baseline, other, matched, labels))
    stream = io.StringIO(newline="")
    writer = csv.writer(stream, delimiter="\t", lineterminator="\n")
    writer.writerow(
        [
            "edition",
            "baseline_address",
            "address",
            "baseline_file_offset",
            "file_offset",
            "community_name",
            "label_line",
            "bytes",
            "baseline_sha256",
            "sha256",
            "baseline_callees",
            "callees",
            "comparison",
        ]
    )
    writer.writerows(sorted(rows))
    name = "classic-deluxe-matches.tsv" if args.deluxe else "classic-edition-matches.tsv"
    destination = ROOT / "research" / name
    if args.write:
        destination.write_bytes(stream.getvalue().encode())
    elif destination.read_text(encoding="utf-8") != stream.getvalue():
        raise ValueError(f"{name} differs from the original instruction comparison")


if __name__ == "__main__":
    main()
