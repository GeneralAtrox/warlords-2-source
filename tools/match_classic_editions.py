"""Match Classic edition routines using complete reachable instructions and their direct callees."""
import argparse
import csv
from collections import defaultdict
from dataclasses import dataclass
from hashlib import sha256
import io
from pathlib import Path
import re

from match_donor_symbols import ROOT, normalized, routine, table


LABEL_HASH = "dba564ccf68bcbffc99b9bcedecdd55e49816e41ea727636571920978bb5b3dd"


@dataclass
class Entry:
    address: str
    body: bytes
    callees: tuple
    file_offset: int


def load_release(research, release):
    image = (research / release["original"]).read_bytes()
    if sha256(image).hexdigest() != release["sha256"]:
        raise ValueError(f"Wrong executable for {release['edition']}")
    folder = research / release["analysis"]
    graph = {(r["caller"], r["call_site"]): r["callee"] for r in table(folder / "calls.tsv")}
    index = defaultdict(list)
    for row in table(folder / "functions.tsv"):
        offset = int(row["original_file_offset"], 16)
        result = routine(image, offset, min(4096, len(image) - offset), reject_indirect_calls=True)
        if not result:
            continue
        body, calls = result
        seg, ip = row["address"].split(":")
        callees = tuple(graph.get((row["address"], f"{seg}:{(int(ip, 16) + pos) & 65535:04x}"))
                        for pos, _, _ in calls)
        index[normalized(body, calls)].append(Entry(row["address"], body, callees, offset))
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


def hand_labels(research):
    source = research / "Warlords 2/references/jstrand-classic/tools/ghidra/war2_labels.txt"
    raw = source.read_bytes()
    if sha256(raw).hexdigest() != LABEL_HASH:
        raise ValueError("Unexpected version of the Classic 1.02 hand labels")
    labels = {}
    for number, line in enumerate(raw.decode("utf-8").splitlines(), 1):
        parsed = re.match(r"^([\da-fA-F]{4}):([\da-fA-F]{4})\s+func\s+([\w.]+)", line)
        if parsed:
            segment, ip, label = parsed.groups()
            address = f"{int(segment, 16) + 0x1000:04x}:{ip.lower()}"
            labels[address] = (label, number)
    return labels


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("research", type=Path)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    releases = [r for r in table(ROOT / "research/editions.tsv") if r["family"] == "warlords2-classic"]
    source, = [r for r in releases if r["edition"] == "1.02"]
    baseline = load_release(args.research, source)
    labels = hand_labels(args.research)
    rows = []
    for release in releases:
        if release == source:
            continue
        other = load_release(args.research, release)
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
    destination = ROOT / "research/classic-edition-matches.tsv"
    if args.write:
        destination.write_bytes(stream.getvalue().encode())
    elif destination.read_text(encoding="utf-8") != stream.getvalue():
        raise ValueError("Classic edition comparison table differs")


if __name__ == "__main__":
    main()
