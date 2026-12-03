"""Reproduce the DOS function and caller indexes using the local research collection."""
import argparse
import csv
import hashlib
import io
from pathlib import Path
import re
import struct
import sys

from classic_labels import hand_labels
from verify_linked_symbols import linked_names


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


def classic_routine_blocks(version, image, index, records):
    """Rejoin complete routines that the export divided at internal jump targets."""
    routines, jumps, parents = {}, {}, {}
    for r in records:
        if r["edition"] != version:
            continue
        entry, caller, site, target = (
            r[k] for k in ("routine_entry", "listed_caller", "site", "listed_target")
        )
        start, length = int(r["file_offset"], 16), int(r["full_bytes"])
        scope = start, length, r["full_sha256"]
        if entry in routines and routines[entry] != scope:
            raise ValueError(f"Inconsistent Classic routine span at {version} {entry}")
        routines[entry] = scope
        if any(a not in index for a in (entry, caller, target)) or (caller, site) in jumps:
            raise ValueError(f"Unknown or duplicated Classic block at {version} {site}")
        segment, first = entry.split(":")
        ip = int(site[5:], 16)
        pos = start + ip - int(first, 16)
        raw = image[pos : pos + 3]
        caller_first = int(caller[5:], 16)
        if (
            any(a[:4] != segment for a in (caller, site, target))
            or not start <= pos <= start + length - 3
            or not caller_first <= ip <= caller_first + int(index[caller]["body_bytes"]) - 3
            or raw != bytes.fromhex(r["original_bytes"])
            or raw[:1] != b"\xe9"
            or ((ip + 3 + struct.unpack("<h", raw[1:])[0]) & 0xffff) != int(target[5:], 16)
        ):
            raise ValueError(f"Incorrect Classic internal jump at {version} {site}")
        jumps[caller, site] = target
        for a in (caller, target):
            if a in parents and parents[a] != entry:
                raise ValueError(f"Conflicting Classic block ownership at {version} {a}")
            parents[a] = entry
    canonical = dict(index)
    for entry, (start, length, digest) in routines.items():
        if (
            int(index[entry]["original_file_offset"], 16) != start
            or hashlib.sha256(image[start : start + length]).hexdigest() != digest
        ):
            raise ValueError(f"Wrong original Classic routine at {version} {entry}")
        cursor = start
        for a in sorted(a for a in parents if parents[a] == entry):
            if int(index[a]["original_file_offset"], 16) != cursor or int(index[a]["ranges"]) != 1:
                raise ValueError(f"Noncontiguous Classic block at {version} {a}")
            cursor += int(index[a]["body_bytes"])
            if a != entry:
                del canonical[a]
        if cursor != start + length:
            raise ValueError(f"Classic fragments do not span the recovered routine at {version} {entry}")
        canonical[entry] = dict(index[entry], body_bytes=str(length))
    return canonical, jumps, parents


def classic_calls(folder, version, image, index, records, jumps, parents):
    overrides = {(r["caller"], r["site"]): r for r in records if r["edition"] == version}
    if len(overrides) != sum(r["edition"] == version for r in records):
        raise ValueError(f"Duplicate Classic near call for {version}")
    for caller, site, target, proof in normalize_calls(folder, "warlords2-classic"):
        if (caller, site) in jumps:
            if jumps.pop((caller, site)) != target:
                raise ValueError(f"Incorrect Classic export jump at {version} {site}")
            continue
        row = overrides.pop((caller, site), None)
        if row:
            segment, start = (int(v, 16) for v in caller.split(":"))
            cs, ip = (int(v, 16) for v in site.split(":"))
            within = ip - start
            function = index[caller]
            length = int(function["body_bytes"])
            pos = int(function["original_file_offset"], 16) + within
            raw = image[pos-1:pos+3]
            if (cs != segment or not 1 <= within <= length-3 or target != row["listed_target"] or
                    raw != bytes.fromhex(row["original_bytes"]) or raw[:2] != b"\x0e\xe8"):
                raise ValueError(f"Incorrect Classic near-call instructions or original listing at {version} {site}")
            offset = (ip + 3 + struct.unpack("<h", raw[2:])[0]) & 0xffff
            target = f"{segment:04x}:{offset:04x}"
            if target != row["runtime_target"] or target not in index:
                raise ValueError(f"Incorrect Classic near-call target at {version} {site}")
            proof = "Original PUSH CS; CALL rel16, executed by " + row["comparison"]
        if target in parents and target != parents[target]:
            raise ValueError(f"Unexpected call into a recovered Classic routine at {version} {site}")
        yield parents.get(caller, caller), site, target, proof
    if overrides:
        raise ValueError(f"Classic near-call site absent from the export for {version}: {sorted(overrides)}")
    if jumps:
        raise ValueError(f"Classic internal jump absent from the export for {version}: {sorted(jumps)}")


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


def verified_classic_labels(research, editions, deluxe_sites):
    classic, = [e for e in editions if e["family"].endswith("classic") and e["edition"] == "1.02"]
    reference = (research / classic["original"]).read_bytes()
    classic_dir = research / classic["analysis"]
    offsets = {r["address"]: int(r["original_file_offset"], 16) for r in read_table(classic_dir / "functions.tsv")}
    labels = hand_labels(research)
    rows = read_table(RESEARCH / "classic-deluxe-matches.tsv")
    if {r["edition"] for r in rows} != {e["edition"] for e in editions if e["family"].endswith("deluxe")}:
        raise ValueError("Unexpected Classic/Deluxe comparison editions")
    source_calls = {(r["caller"], r["call_site"]): r["callee"] for r in read_table(classic_dir / "calls.tsv")}
    verified = {}
    for release in (e for e in editions if e["family"].endswith("deluxe")):
        version = release["edition"]
        target_image = (research / release["original"]).read_bytes()
        index = {r["ghidra_entry"]: int(r["input_file_offset"], 16)
                 for r in read_table(research / release["analysis"] / "functions.tsv")}
        matching = [r for r in rows if r["edition"] == version]
        mapped = {r["baseline_address"]: r["address"] for r in matching}
        target_calls = {}
        for call in deluxe_sites[version]:
            target_calls.setdefault(call["caller"], []).append(call)
        if len(matching) != len(mapped) or len(set(mapped.values())) != len(mapped):
            raise ValueError(f"Ambiguous Classic/Deluxe match for {version}")
        for row in matching:
            source, target = row["baseline_address"], row["address"]
            start, pos, size = offsets[source], index[target], int(row["bytes"])
            left, right = reference[start:start+size], target_image[pos:pos+size]
            name, line = labels.get(source, ("", ""))
            if (size < 16 or start != int(row["baseline_file_offset"], 16) or pos != int(row["file_offset"], 16)
                    or hashlib.sha256(left).hexdigest() != row["baseline_sha256"]
                    or hashlib.sha256(right).hexdigest() != row["sha256"]
                    or (name, str(line)) != (row["community_name"], row["label_line"])):
                raise ValueError(f"Classic/Deluxe name or function bytes differ at {version} {target}")
            lcallees = row["baseline_callees"].split(",") if row["baseline_callees"] else []
            rcallees = row["callees"].split(",") if row["callees"] else []
            if [mapped.get(a) for a in lcallees] != rcallees:
                raise ValueError(f"Classic/Deluxe callees differ at {version} {target}")
            allowed, observed = set(), []
            segment, ip = source.split(":")
            for call in target_calls.get(target, ()):
                at = int(call["original_file_offset"], 16) - pos
                width = len(bytes.fromhex(call["original_bytes"]))
                if 0 <= at and at + width <= size:
                    site = f"{segment}:{(int(ip, 16) + at) & 65535:04x}"
                    callee = source_calls.get((source, site))
                    if mapped.get(callee) != call["target"] or left[at] != right[at]:
                        raise ValueError(f"Classic/Deluxe call destination differs at {version} {target}+{at}")
                    observed.append(call["target"])
                    allowed.update(range(at + 1, at + width))
            if sorted(observed) != sorted(rcallees):
                raise ValueError(f"Unverified Classic/Deluxe call sites at {version} {target}")
            comparison = "complete original bytes" if left == right else "only direct call operands differ"
            if row["comparison"] != comparison or any(a != b and i not in allowed for i, (a, b) in enumerate(zip(left, right))):
                raise ValueError(f"Classic/Deluxe instructions differ at {version} {target}")
            if name:
                verified[version, target] = name
    return verified


def deluxe_calls(folder, image, index, records, checksum, strategy_ranges):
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
        # The original dispatch tables hide some neutral-army calls from Ghidra.
        # Those sites are traced by the executable comparison and must be inside
        # the complete hashed caller recorded for this release.
        traced = (caller, target) not in observed
        if traced:
            scope = strategy_ranges.get(caller)
            if not scope:
                raise ValueError(f"Missing traced Deluxe caller at {site}")
            first_byte, size, digest = scope
            if (pos < first_byte or pos + len(original) > first_byte + size or
                    hashlib.sha256(image[first_byte:first_byte+size]).hexdigest() != digest):
                raise ValueError(f"Traced Deluxe call is outside its verified caller at {site}")
        if (caller not in index or target not in index or cs != caller_cs or ip < first or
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
        if traced:
            proof += " (executed neutral-order caller)"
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
    shared_labels = verified_classic_labels(args.research, editions, deluxe_sites)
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
    recovered = linked_names(args.research, editions, donor_names,
                             read_table(RESEARCH / "linked-donor-symbols.tsv"),
                             read_table(args.research / "Warlords 2/decompilation/symbols/index.tsv"))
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

    strategy_ranges = {}
    for row in read_table(ROOT / "src/modern/warlords2-deluxe/combat-coverage.tsv"):
        if "verify_neutral_orders.py" in row["comparison"]:
            scope = (int(row["original_file_offset"], 16), int(row["full_routine_bytes"]), row["full_routine_sha256"])
            strategy_ranges.setdefault(row["edition"], {})[row["full_routine_entry"]] = scope
    classic_near_calls = read_table(ROOT / "src/modern/warlords2-classic/near-calls.tsv")
    classic_jumps = read_table(ROOT / "src/modern/warlords2-classic/internal-jumps.tsv")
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
        if family.endswith("classic"):
            index, jumps, block_parents = classic_routine_blocks(version, image, index, classic_jumps)
        mapped = maps[family, version]
        names = {address: m["name"] for address, m in mapped.items()}
        if set(names) - set(index):
            raise ValueError(f"Unknown entry addresses in {folder}: {set(names) - set(index)}")
        labels = evidence_labels(folder, family)
        if family.endswith("classic"):
            for row in read_table(ROOT / "src/modern/warlords2-classic/graphics-labels.tsv"):
                if row["edition"] != version:
                    continue
                address = row["address"]
                entry = index[address]
                start, size = int(row["file_offset"], 16), int(row["bytes"])
                if (int(entry["original_file_offset"], 16) != start or int(entry["body_bytes"]) != size
                        or hashlib.sha256(image[start:start + size]).hexdigest() != row["sha256"]):
                    raise ValueError(f"Incorrect graphics driver at {version} {address}")
                if address not in labels:
                    labels[address] = row["name"], row["evidence"] + " Verified by board_frame_dos.py."
        for address, item in index.items():
            label, basis = labels.get(address, ("", ""))
            if family.endswith("deluxe") and not label and (version, address) in shared_labels:
                label = shared_labels[version, address]
                basis = "Community hand label from Classic 1.02; complete instruction and callee match (classic-deluxe-matches.tsv)"
            match = classic_matches.get((version, address)) if family.endswith("classic") else None
            if match:
                hand_name, start, length, digest = match
                if (start != int(item["original_file_offset"], 16) or
                        hashlib.sha256(image[start:start + length]).hexdigest() != digest):
                    raise ValueError(f"Classic edition comparison differs at {version} {address}")
                if hand_name and not label:
                    label = hand_name
                    basis = "Community hand label in 1.02; verified instruction and callee match (classic-edition-matches.tsv)"
            key = family, version, address
            donor = donor_names.get(key) or recovered.get(key)
            if donor:
                start = int(donor["file_offset"], 16)
                if start != int(item.get("input_file_offset") or item["original_file_offset"], 16):
                    raise ValueError(f"Unexpected file offset for {donor['symbol']}")
                if hashlib.sha256(image[start:start + int(donor["bytes"])]).hexdigest() != donor["sha256"]:
                    raise ValueError(f"Unexpected instructions for {donor['symbol']}")
                label = donor["symbol"]
                basis = ("Original compiler symbol: " + donor["verification"] + " (donor-symbols.tsv)"
                         if key in donor_names else "Original Borland compiler symbol with matching instructions and named references (linked-donor-symbols.tsv)")
            inventory.append((family, version, address, item["name"], label, basis,
                              names.get(address, ""), item["body_bytes"]))
        if family.endswith("deluxe"):
            calls = deluxe_calls(folder, image, index, deluxe_sites[version],
                                 deluxe_checksum_calls(image, names, index, mapped), strategy_ranges[version])
        elif family.endswith("classic"):
            calls = classic_calls(folder, version, image, index, classic_near_calls, jumps, block_parents)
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
