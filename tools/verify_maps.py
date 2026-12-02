"""Reproduce the DOS function and caller indexes using the local research collection."""
import argparse
import csv
import hashlib
import io
from pathlib import Path
import re
import struct
import sys


ROOT = Path(__file__).resolve().parents[1]
RESEARCH = ROOT / "research"
BASES = {"original-symbol", "runtime-equivalent", "w3-equivalent", "descriptive"}


def read_table(path):
    with path.open(encoding="utf-8-sig", newline="") as stream:
        return list(csv.DictReader(stream, delimiter="\t"))


def render(path, columns, rows, write):
    stream = io.StringIO(newline="")
    writer = csv.writer(stream, delimiter="\t", lineterminator="\n")
    writer.writerow(columns.split())
    writer.writerows(sorted(rows))
    data = stream.getvalue()
    if write:
        path.write_bytes(data.encode("utf-8"))
    elif data != path.read_text(encoding="utf-8"):
        raise ValueError(f"{path.name} differs from the original research export")


def normalize_calls(folder, family):
    if family.endswith("deluxe"):
        for r in read_table(folder / "direct-calls.tsv"):
            yield r["caller_entry"], "", r["callee_entry"], "Ghidra target pair"
    elif family == "warlords1":
        for r in read_table(folder / "calls.tsv"):
            yield r["caller"], r["callsite"], r["target"], "Ghidra call site"
    else:
        for r in read_table(folder / "calls.tsv"):
            yield r["caller"], r["call_site"], r["callee"], r["resolution"]


def evidence_labels(folder, family):
    if family.endswith("deluxe"):
        return {r["analysis_address"]: (r["name"], r["evidence"]) for r in read_table(folder / "anchors.tsv")}
    if family == "warlords1":
        return {r["ghidra_address"]: (r["behavior_label"], r["evidence"])
                for r in read_table(folder.parent / "verified-names.tsv") if r["edition"] == folder.name}
    return {r["address"]: (r["name"], r["evidence_type"]) for r in read_table(folder / "verified-names.tsv")}


def deluxe_checksum_calls(image, names, index, mapped):
    # Resolve two DOS near calls directly. Some Ghidra editions record only a pair,
    # and some miss the target entirely because its segmented address has an alias.
    by_name = {name: address for address, name in names.items()}
    worker = by_name["w2d_xorChecksumWords"]
    for name, displacement, length in (("w2d_xHandleCRC32", 0x26, 89), ("w2d_xDataCRC32", 0x3f, 121)):
        caller = by_name[name]
        start = int(index[caller]["input_file_offset"], 16)
        body = image[start:start + length]
        if hashlib.sha256(body).hexdigest() not in mapped[caller]["evidence"] or body[displacement] != 0xe8:
            raise ValueError(f"Unexpected checksum wrapper at {caller}")
        seg, off = caller.split(":")
        site = int(off, 16) + displacement
        target = (site + 3 + struct.unpack_from("<h", body, displacement + 1)[0]) & 0xffff
        if worker != f"{seg}:{target:04x}":
            raise ValueError(f"Incorrect checksum target at {caller}")
        yield caller, f"{seg}:{site:04x}", worker, "Original DOS relative CALL"


def deluxe_calls(folder, image, index, records, checksum):
    flat = (folder / "flat-analysis.exe").read_bytes()
    header = struct.unpack_from("<H", flat, 8)[0] * 16
    exported = list(normalize_calls(folder, "warlords2-deluxe"))
    observed = {(caller, target) for caller, _, target, _ in exported}
    located = {}
    for row in records:
        caller, site, target = row["caller"], row["site"], row["target"]
        cs, ip = (int(part, 16) for part in site.split(":"))
        caller_cs, first = (int(part, 16) for part in caller.split(":"))
        original = bytes.fromhex(row["original_bytes"])
        relocated = bytes.fromhex(row["relocated_bytes"])
        pos = int(row["original_file_offset"], 16)
        offset = header + (cs-0x1000)*16 + ip
        if ((caller, target) not in observed or caller not in index or target not in index or cs != caller_cs or ip < first or
                pos != int(index[caller]["input_file_offset"], 16) + ip - first or
                image[pos:pos+len(original)] != original or flat[offset:offset+len(relocated)] != relocated):
            raise ValueError(f"Unverified Deluxe call bytes at {site}")
        if len(original) == 3 and original[0] == 0xe8 and original == relocated:
            destination = cs*16 + ((ip + 3 + struct.unpack_from("<h", original, 1)[0]) & 65535)
            proof = "Original DOS relative CALL"
        elif len(original) == len(relocated) == 5 and original[0] == relocated[0] == 0x9a:
            dest_ip, dest_seg = struct.unpack_from("<HH", relocated, 1)
            destination = (dest_seg+0x1000)*16 + dest_ip
            proof = "Original DOS far CALL" if original == relocated else "Original DOS far CALL with overlay fixup"
        else:
            raise ValueError(f"Unsupported Deluxe call at {site}")
        dest_seg, dest_ip = (int(part, 16) for part in target.split(":"))
        if destination != dest_seg*16 + dest_ip or (caller, site) in located:
            raise ValueError(f"Incorrect or duplicate Deluxe call at {site}")
        located[caller, site] = (target, proof)
    for caller, site, target, proof in checksum:
        previous = located.get((caller, site))
        if previous and previous[0] != target:
            raise ValueError(f"Conflicting checksum call at {site}")
        located[caller, site] = (target, proof)
    pairs = set()
    for (caller, site), (target, proof) in located.items():
        pairs.add((caller, target))
        yield caller, site, target, proof
    for record in exported:
        if (record[0], record[2]) not in pairs:
            yield record


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("research", type=Path, help="Local ResearchFiles directory")
    parser.add_argument("--write", action="store_true", help="Regenerate the repository indexes")
    args = parser.parse_args()
    editions = read_table(RESEARCH / "editions.tsv")
    deluxe_sites = {}
    for row in read_table(RESEARCH / "deluxe-call-sites.tsv"):
        deluxe_sites.setdefault(row["edition"], []).append(row)
    classic_matches = {}
    for row in read_table(RESEARCH / "classic-edition-matches.tsv"):
        for edition, prefix in ((row["edition"], ""), ("1.02", "baseline_")):
            key = (edition, row[prefix + "address"])
            evidence = (row["community_name"], int(row[prefix + "file_offset"], 16),
                        int(row["bytes"]), row[prefix + "sha256"])
            if key in classic_matches and classic_matches[key] != evidence:
                raise ValueError(f"Conflicting Classic edition evidence at {key}")
            classic_matches[key] = evidence
    donor_names = {}
    for record in read_table(RESEARCH / "donor-symbols.tsv"):
        key = (record["family"], record["edition"], record["address"])
        if key in donor_names:
            raise ValueError(f"Duplicate donor assignment for {key}")
        donor_names[key] = record
    maps = {}
    for family in {r["family"] for r in editions}:
        source = ROOT / "src/modern" / family
        rows = read_table(source / "name-map.tsv")
        code = "\n".join(f.read_text(encoding="utf-8") for f in source.rglob("*.c")
                         if "tests" not in f.relative_to(source).parts and not f.name.startswith("test_"))
        supported = {e["edition"] for e in editions if e["family"] == family}
        for row in rows:
            if row["edition"] not in supported or row["name_basis"] not in BASES or not all(row.values()):
                raise ValueError(f"Incomplete evidence for {row['name']} in {row['edition']}")
            if not re.search(r"\b" + re.escape(row["name"]) + r"\s*\([^;{}]*\)\s*\{", code):
                raise ValueError(f"No implementation of {row['name']}")
            entry = (family, row["edition"])
            address = row["address"].lower()
            if address in maps.setdefault(entry, {}) or not re.fullmatch("[0-9a-f]{4}:[0-9a-f]{4}", address):
                raise ValueError(f"Invalid or duplicate entry {entry} {address}")
            maps[entry][address] = row

    inventory, graph, ported, callers, coverage = [], [], [], [], []
    for edition in editions:
        family, version = edition["family"], edition["edition"]
        folder = args.research / edition["analysis"]
        image = (args.research / edition["original"]).read_bytes()
        if hashlib.sha256(image).hexdigest() != edition["sha256"]:
            raise ValueError(f"Unexpected binary for {family} {version}")
        entries = read_table(folder / "functions.tsv")
        index = {(r.get("address") or r["ghidra_entry"]).lower(): r for r in entries}
        if len(index) != len(entries):
            raise ValueError(f"Duplicate entry address in {folder}")
        mapped = maps[family, version]
        names = {address: m["name"] for address, m in mapped.items()}
        if set(names) - set(index):
            raise ValueError(f"Unknown entry addresses in {folder}: {set(names) - set(index)}")
        labels = evidence_labels(folder, family)
        for address, item in index.items():
            label, basis = labels.get(address, ("", ""))
            match = classic_matches.get((version, address)) if family.endswith("classic") else None
            if match:
                hand_name, start, length, digest = match
                if (start != int(item["original_file_offset"], 16) or
                        hashlib.sha256(image[start:start + length]).hexdigest() != digest):
                    raise ValueError(f"Classic edition comparison differs at {version} {address}")
                if hand_name and not label:
                    label = hand_name
                    basis = "Community hand label in 1.02; verified instruction and callee match (classic-edition-matches.tsv)"
            donor = donor_names.get((family, version, address))
            if donor:
                start = int(donor["file_offset"], 16)
                if start != int(item.get("input_file_offset") or item["original_file_offset"], 16):
                    raise ValueError(f"Unexpected file offset for {donor['symbol']}")
                if hashlib.sha256(image[start:start + int(donor["bytes"])]).hexdigest() != donor["sha256"]:
                    raise ValueError(f"Unexpected instructions for {donor['symbol']}")
                label = donor["symbol"]
                basis = "Original compiler symbol: " + donor["verification"] + " (donor-symbols.tsv)"
            inventory.append((family, version, address, item["name"], label, basis,
                              names.get(address, ""), item["body_bytes"]))
        if family.endswith("deluxe"):
            calls = deluxe_calls(folder, image, index, deluxe_sites[version],
                                 deluxe_checksum_calls(image, names, index, mapped))
        else:
            calls = normalize_calls(folder, family)
        incoming = set()
        for caller, site, callee, evidence in calls:
            caller, callee = caller.lower(), callee.lower()
            graph.append((family, version, caller, site, callee, evidence))
            if caller in names and callee in names:
                ported.append((family, version, names[caller], caller, site, names[callee], callee, evidence))
            elif caller in index and callee in names:
                incoming.add(caller)
                callers.append((family, version, caller, index[caller]["name"], site, callee, names[callee], evidence))
        coverage.append((family, version, len(index), len(names), len(index) - len(names), len(incoming)))

    render(RESEARCH / "functions.tsv", "family edition entry listing_label evidence_label naming_evidence compiled_name indexed_bytes", inventory, args.write)
    render(RESEARCH / "calls.tsv", "family edition caller_entry site callee_entry evidence", graph, args.write)
    render(RESEARCH / "call-map.tsv", "family edition caller caller_entry site callee callee_entry evidence", ported, args.write)
    render(RESEARCH / "callers.tsv", "family edition unported_entry listing_label site callee_entry compiled_callee evidence", callers, args.write)
    render(RESEARCH / "coverage.tsv", "family edition indexed compiled remaining direct_callers_remaining", coverage, args.write)
    print(f"Checked {len(editions)} executables, {len(inventory)} function entries, {sum(r[3] for r in coverage)} "
          f"compiled entries and {len(graph)} original call records.")


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError) as error:
        sys.exit(str(error))
