"""Classic call-graph helpers shared by the map verifier and integration audit."""
import csv
import hashlib
import struct

def read_table(path):
    with path.open(encoding="utf-8-sig", newline="") as stream:
        return list(csv.DictReader(stream, delimiter="\t"))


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


def indirect_calls(records, version, image=None, index=None):
    """Key fixed DS far pointers by their instruction evidence in calls.tsv."""
    targets = {}
    for row in records:
        if row["edition"] != version:
            continue
        ptr = int(row["pointer"].removeprefix("ds:"), 0)
        key = f"CALL FAR [ds:{ptr:#06x}]"
        if key in targets:
            raise ValueError(f"Duplicate dispatch pointer {version} {key}")
        targets[key] = row["target"]
        if image is None:
            continue
        entry, store = row["initializer"], row["store"]
        fn = index[entry]
        delta = int(store[5:], 16) - int(entry[5:], 16)
        pos = int(fn["original_file_offset"], 16) + delta
        # Startup stores the unrelocated segment first, then the offset.
        # Ghidra adds 1000h to resident segment addresses.
        seg, off = (int(x, 16) for x in row["target"].split(":"))
        expected = struct.pack("<6H", 0x06c7, ptr + 2, seg - 0x1000, 0x06c7, ptr, off)
        if (entry[:4] != store[:4] or not 0 <= delta <= int(fn["body_bytes"]) - 12
                or image[pos:pos + 12] != expected):
            raise ValueError(f"Incorrect {version} dispatch initialization at {store}")
    return targets


def classic_calls(folder, version, image, index, records, jumps, parents, dispatch):
    targets = indirect_calls(dispatch, version, image, index)
    used = set()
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
        if not target:
            # Ghidra also exports software interrupts as unresolved call sites.
            fn = index[caller]
            # Body size excludes gaps between ranges. Resident sites can
            # also be expressed through an equivalent segment:offset pair.
            delta = 16 * (int(site[:4], 16) - int(caller[:4], 16)) + int(site[5:], 16) - int(caller[5:], 16)
            pos = int(fn["original_file_offset"], 16) + delta
            if not 0 <= pos < len(image) or (fn["ranges"] == "1" and not 0 <= delta < int(fn["body_bytes"])):
                raise ValueError(f"Unknown Classic site {version} {site}")
            if image[pos] in (0xcc, 0xcd):  # INT3 or INT imm8
                continue
            if image[pos:pos + 2] == bytes.fromhex("ff 1e"):  # CALL FAR m16:16, direct DS displacement
                ptr, = struct.unpack_from("<H", image, pos + 2)
                key = f"CALL FAR [ds:{ptr:#06x}]"
                if key in targets:
                    target, proof = targets[key], key
                    used.add(key)
        if target in parents and target != parents[target]:
            raise ValueError(f"Unexpected call into a recovered Classic routine at {version} {site}")
        yield parents.get(caller, caller), site, target, proof
    if targets.keys() - used:
        raise ValueError(f"Unused dispatch pointers in {version}: {sorted(targets.keys() - used)}")
    if overrides:
        raise ValueError(f"Classic near-call site absent from the export for {version}: {sorted(overrides)}")
    if jumps:
        raise ValueError(f"Classic internal jump absent from the export for {version}: {sorted(jumps)}")


def unresolved_calls(calls, dispatch, editions):
    """A verified dispatch may point at a driver omitted from the function export."""
    from collections import Counter
    unresolved = Counter()
    targets = {edition: indirect_calls(dispatch, edition) for _, edition in editions}
    for row in calls:
        edition, target = row["edition"], row["callee_entry"].lower()
        proof = row["evidence"]
        if proof.startswith("CALL FAR [ds:"):
            if not target or targets[edition].get(proof) != target:
                raise ValueError(f"Stale dispatch at {edition} {row['site']}")
        elif target not in editions[row["family"], edition]:
            unresolved[edition, row["caller_entry"].lower()] += 1
    return unresolved
