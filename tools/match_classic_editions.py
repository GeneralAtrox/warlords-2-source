"""Match Classic edition routines using complete reachable instructions and their direct callees."""
import argparse
import csv
from collections import defaultdict
from dataclasses import dataclass
from hashlib import sha256
import io
from pathlib import Path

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
        callees = tuple(graph.get((address, f"{seg}:{(int(ip, 16) + pos) & 65535:04x}"))
                        for pos, _, _ in calls)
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


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("research", type=Path)
    parser.add_argument("--write", action="store_true")
    parser.add_argument("--deluxe", action="store_true", help="Compare Deluxe with Classic 1.02")
    args = parser.parse_args()
    releases = table(ROOT / "research/editions.tsv")
    source, = [r for r in releases if r["family"] == "warlords2-classic" and r["edition"] == "1.02"]
    family = "warlords2-deluxe" if args.deluxe else "warlords2-classic"
    baseline = load_release(args.research, source, bound_by_entry=args.deluxe)
    sites = defaultdict(list)
    if args.deluxe:
        for row in table(ROOT / "research/deluxe-call-sites.tsv"):
            sites[row["edition"]].append(row)
    labels = hand_labels(args.research)
    rows = []
    for release in releases:
        if release == source or release["family"] != family:
            continue
        other = load_release(args.research, release, bound_by_entry=args.deluxe,
                             deluxe_sites=sites[release["edition"]] if args.deluxe else None)
        matched = match(baseline, other)
        for signature, a in baseline.items():
            if a.address not in matched:
                continue
            b = other[signature]
            label, line = labels.get(a.address, ("", ""))
            evidence = "complete original bytes" if a.body == b.body else "only direct call operands differ"
            rows.append((release["edition"], a.address, b.address, hex(a.file_offset), hex(b.file_offset),
                         label, line, len(a.body), sha256(a.body).hexdigest(), sha256(b.body).hexdigest(),
                         ",".join(a.callees), ",".join(b.callees), evidence))
        print(f"{release['edition']}: {len(matched)} verified instruction and callee matches", flush=True)
    stream = io.StringIO(newline="")
    writer = csv.writer(stream, delimiter="\t", lineterminator="\n")
    writer.writerow("edition baseline_address address baseline_file_offset file_offset community_name label_line bytes baseline_sha256 sha256 baseline_callees callees comparison".split())
    writer.writerows(sorted(rows))
    name = "classic-deluxe-matches.tsv" if args.deluxe else "classic-edition-matches.tsv"
    destination = ROOT / "research" / name
    if args.write:
        destination.write_bytes(stream.getvalue().encode())
    elif destination.read_text(encoding="utf-8") != stream.getvalue():
        raise ValueError(f"{name} differs from the original instruction comparison")


if __name__ == "__main__":
    main()
