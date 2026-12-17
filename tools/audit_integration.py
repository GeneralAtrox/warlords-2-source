"""Inventory the Windows game targets. Run py -3 tools/audit_integration.py.

A DOS entry is live if its C function is reachable from the edition's main,
including callback references and referenced tables. A comparison must invoke
that symbol or a corresponding direct adapter. A separate, uncalled pilot
implementation does not prove an older live C implementation.

The static candidate records the upper bound. Current dos_check verdicts
can promote named entries to block-proven or a verified live state. Without
a current proof, retain the pilot, block and unreachable inventories.
The verdict column also reports results for comparisons lacking names.
"""
import collections
import concurrent.futures
import csv
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

from map_calls import unresolved_calls

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src/modern"
RESEARCH = ROOT / "research"
CLASSIC = "warlords2-classic"
DELUXE = "warlords2-deluxe"
FIELDS = ("family edition entry compiled_name state live_symbol live_file compiled_file "
          "spec_symbols spec_files checked_target static_candidate queue_status unresolved_calls verdict").split()
STATES = ("complete", "integrated", "block-proven", "weak_spec", "matched_low_coverage",
          "ungated", "named", "pilot-only", "block-only", "unreachable",
          "indexed", "set-aside", "skip")


def sources(family):
    """Read the literal Windows target lists, including Deluxe's object library.
    W2START, the probe, tests and compare DLL are never roots of live edges.
    """
    targets = collections.defaultdict(set)
    for directory in (SOURCE / family, SOURCE / "common"):
        cmake_files = [directory / "CMakeLists.txt", *sorted(directory.glob("*.cmake"))]
        cmake = "\n".join(p.read_text(encoding="utf-8") for p in cmake_files if p.exists())
        for args in re.findall(r"(?:add_library|add_executable|target_sources)\s*\(([^()]*)\)",
                               re.sub(r"#.*", "", cmake)):
            target, *words = args.replace('"', '').replace('${CMAKE_CURRENT_LIST_DIR}/', '').split()
            targets[target].update(directory / w for w in words if w.endswith(".c"))
    if family == CLASSIC:
        live = ("warlords2_classic_game", "warlords2_classic_core", "warlords2_common")
        compare = ("warlords2_classic_compare",)
    else:
        live = ("w2dplay", "warlords2_deluxe_objects")
        compare = ("warlords2_deluxe_objects", "warlords2_deluxe_compare")
    for target in live:
        if not targets[target]:
            raise ValueError(f"missing CMake sources for {target}")
    game = set.union(*(targets[t] for t in live))
    comp = set.union(*(targets[t] for t in compare))
    start = targets["warlords2_classic_start"] if family == CLASSIC else set()
    return sorted(game), sorted(comp), sorted(start - game)


def compiler():
    if exe := shutil.which("clang"):
        return exe
    where = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/Installer/vswhere.exe"
    result = subprocess.run([where, "-products", "*", "-find", "VC/Tools/Llvm/x64/bin/clang.exe"],
                            text=True, capture_output=True, check=True, timeout=30)
    if not result.stdout.strip():
        raise RuntimeError("Clang missing from PATH and Visual Studio")
    return result.stdout.splitlines()[0]


def ir(clang, path, compare):
    args = [clang, "-std=c99", "-O0", "-femit-all-decls", "-S", "-emit-llvm", "-o", "-",
            "-D_CRT_SECURE_NO_WARNINGS", "-DNDEBUG", f"-I{SOURCE / 'common'}", f"-I{path.parent}"]
    if compare:
        args.append("-DW2C_COMPARE")
    elif path.parent.name == DELUXE:
        args.append("-DW2D_NATIVE_FE")
    result = subprocess.run([*args, path], capture_output=True, timeout=90)
    if result.returncode:
        raise RuntimeError(f"{path}: {result.stderr.decode(errors='replace')}")
    return result.stdout.decode().replace("\r\n", "\n")


FUNCTION = re.compile(r"^define ([^@\n]*)@([\w.$]+)\(.*?\n\}", re.M | re.S)
GLOBAL = re.compile(r"^@([\w.$]+) = (.+)$", re.M)
SYMBOL = re.compile(r"@([\w.$]+)")
CALL = re.compile(r"\bcall [^@\n]*?@([\w.$]+)\(")


def live_graph(units):
    graph, locations = {}, {}
    for path, code in units:
        functions = list(FUNCTION.finditer(code))
        tables = GLOBAL.findall(code)
        local = {m[2] for m in functions if "internal " in m[1]}
        local.update(name for name, rhs in tables if rhs.startswith(("internal ", "private ")))

        # File-local definitions with the same spelling must remain separate.
        def key(name):
            return (path, name) if name in local else (None, name)

        for name, rhs in tables:
            if not rhs.startswith("external "):
                graph[key(name)] = {key(s) for s in SYMBOL.findall(rhs)}
        for m in functions:
            if "linkonce_odr " in m[1]:
                continue
            node = key(m[2])
            locations[node] = path
            graph[node] = {key(s) for s in SYMBOL.findall(m[0].partition("\n")[2])}
    pending = [node for node in locations if node[1] in ("main", "WinMain")]
    if len(pending) != 1:
        raise ValueError(f"expected one Windows game entry point, found {pending}")
    reached = set()
    while pending:
        node = pending.pop()
        if node not in reached:
            reached.add(node)
            pending.extend(graph.get(node, ()))
    counts = collections.Counter(name for _, name in locations)
    identified = {node: path for node, path in locations.items()
                  if not node[0] or counts[node[1]] == 1}
    live = {node[1]: path for node, path in identified.items() if node in reached}
    public = {name for scope, name in locations if not scope and (scope, name) in reached}
    return live, public, {node[1]: path for node, path in identified.items()}


def scan(clang, family):
    game, compare, start = sources(family)
    spec_files, calls = {}, {}
    with concurrent.futures.ThreadPoolExecutor(max_workers=6) as pool:
        def units(paths, dll):
            return zip(paths, pool.map(lambda path: ir(clang, path, dll), paths))

        live, public, defined = live_graph(units(game, False))
        # Locate legacy mappings like board_proc without adding W2START edges.
        for path, code in units(start, False):
            for m in FUNCTION.finditer(code):
                defined.setdefault(m[2], path)
        for path, code in units(compare, True):
            for m in FUNCTION.finditer(code):
                if "internal " in m[1] or "linkonce_odr " in m[1]:
                    continue
                spec_files[m[2]] = path
                calls[m[2]] = set(CALL.findall(m[0])) & public
    return live, defined, spec_files, calls, set(compare) - set(game)


def table(name):
    with (RESEARCH / (name + ".tsv")).open(encoding="utf-8", newline="") as stream:
        yield from csv.DictReader(stream, delimiter="\t")


def comparisons(family, edition, functions):
    """Follow check_editions.find_entry for this family's comparison DLL.
    An explicit entry overrides the default. Variant names can invoke the same
    prototype. Cross-family matches alone cannot prove the other DLL's C.
    """
    names = collections.defaultdict(list)
    for entry, row in functions.items():
        if row["compiled_name"]:
            names[row["compiled_name"]].append(entry)
    specs = collections.defaultdict(set)
    spec_tables = ["check-specs"] if family == CLASSIC else [
        "check-specs-deluxe",
        *(p.stem for p in sorted(RESEARCH.glob("check-specs-deluxe-lane*.tsv"))),
    ]
    for row in (r for st in spec_tables for r in table(st)):
        name = row["name"].partition("~")[0]
        if name.startswith("#"):
            continue
        entries = dict(item.split("=") for item in row["entries"].split())
        entry = entries.get(edition, "").lower()
        if not entry:
            if not names[name]:
                continue
            if len(names[name]) != 1:
                raise ValueError(f"{edition}: ambiguous spec {name}")
            entry, = names[name]
        if entry not in functions:
            raise ValueError(f"{edition}: unknown entry {entry} for {name}")
        specs[entry].add(re.search(r"(\w+)\s*\(", row["prototype"])[1])
    return specs


def relative(path):
    return path.relative_to(ROOT).as_posix()


def is_pilot(path):
    return path.name.startswith("pilot_") or "blocks" in path.parts


def checked_target(name, symbols, live, calls, older):
    if name not in live:
        return ""
    for symbol in sorted(symbols):
        if symbol == name:
            return name
        # Require the adapter for THIS operation to call it directly. Calls to
        # other live helpers (especially dice) do not integrate the pilot.
        if name in calls[symbol] and (symbol in (name + "Block", name + "Blocks")
                                      or (name, symbol) in older):
            return name
    return ""


def inventory(family, edition, functions, scan_result, queue, unresolved, older, records):
    live, defined, spec_files, calls, compare_only = scan_result
    specs = comparisons(family, edition, functions)
    for entry, row in functions.items():
        name = row["compiled_name"]
        symbols = specs[entry]
        missing = symbols - spec_files.keys()
        if missing:
            raise ValueError(f"{edition} {entry}: comparison symbols missing: {sorted(missing)}")
        paths = {spec_files[s] for s in symbols}
        compiled_file = defined.get(name, spec_files.get(name))
        target = checked_target(name, symbols, live, calls, older)
        status = queue.get((edition, entry), "")
        count = unresolved[edition, entry]
        candidate = ""
        if status.endswith("skip") or status.startswith("skip "):
            state = "skip"
        elif status == "set aside":
            state = "set-aside"
        elif target:
            state = "ungated"
            if row["evidence_label"] and row["naming_evidence"]:
                candidate = "integrated" if count else "complete"
        elif name in live and not symbols:
            state = "named"
        elif (paths and paths <= compare_only) or compiled_file in compare_only:
            state = "block-only"
        elif any(is_pilot(path) for path in paths) or (compiled_file and is_pilot(compiled_file)):
            state = "pilot-only"
        elif name in defined or symbols:
            state = "unreachable"
        elif name:
            raise ValueError(f"{edition} {entry}: cannot locate compiled name {name}")
        else:
            state = "indexed"
        verdict = ""
        if symbols and state not in ("skip", "set-aside"):
            if not target and name and row["evidence_label"] and row["naming_evidence"]:
                candidate = "block-proven"
            # Never let a different adapter at this address certify the live operation.
            results = {v for symbol, actual, v in records.get(entry, ()) if symbol in symbols and
                       (not target or (actual == target and checked_target(name, [symbol], live, calls, older)))}
            verdict = next((v for v in ("matches", "weak_spec", "matched_low_coverage") if v in results), "ungated")
            if candidate and verdict != "ungated":
                state = candidate if verdict == "matches" else verdict
        yield (family, edition, row["entry"], name, state, name if name in live else "",
               relative(live[name]) if name in live else "", relative(compiled_file) if compiled_file else "",
               " ".join(sorted(symbols)), " ".join(sorted(map(relative, paths))), target, candidate, status, count, verdict)


def valid_gates(record, plan, specs):
    """Require all planned faults and a reason for every surviving fault."""
    blocks, hit = record.get("blocks"), record.get("hit")
    missed, waived = record.get("missing"), record.get("waived")
    if not (type(blocks) is int and type(hit) is int and 0 < hit <= blocks
            and isinstance(missed, list) and isinstance(waived, list)
            and hit + len(missed) + len(waived) == blocks):
        return False
    if len(missed) * 10 > blocks and not (blocks >= 3 and len(missed) == 1):
        return False
    notes = "\n".join(s.get("notes") or "" for s in specs)
    outcomes = record.get("mutants")
    if not isinstance(outcomes, list) or len(outcomes) != len(plan):
        return False
    for expected, result in zip(plan, outcomes):
        if not isinstance(result, dict) or any(result.get(k) != v for k, v in expected.items()):
            return False
        if result.get("kind") == "survived":
            reason = re.search(r"\bequivalent=" + re.escape(expected["symbol"]) + r"[ \t]+([^\n;]+)", notes)
            if not reason or not reason[1].strip() or reason[1].strip() != result.get("equivalent"):
                return False
        elif result.get("kind") not in ("differs", "crash", "timeout"):
            return False
    return (record.get("coverage_ok") is True and record.get("weak") is False
            and record.get("killed") == sum(m["kind"] != "survived" for m in outcomes))


def proofs(edition):
    """Index by spec group, never by DOS entry alone. Recompute the kit's content key."""
    sys.path.insert(0, str(ROOT / "tools/dos_check"))
    from dos_check import config
    config.configure(ROOT, edition, None, None)
    from dos_check.mutate import generate, resolve
    from dos_check.runner import address, groups
    from dos_check.values import parse_prototype, SpecError
    from dos_check.verdict import audit_record, build_for, key_for

    found = collections.defaultdict(list)
    cached = collections.defaultdict(list)
    for path in (config.WORK / "verdicts").glob("*.json"):
        try:
            data = json.loads(path.read_text(encoding="utf8"))
            if (data["edition"] == edition and data["key"] == path.stem
                    and type(data["cases"]) is int and data["cases"] >= 200 and type(data["seed"]) is int):
                cached[data["entry"], data["symbol"], tuple(data["names"])].append(data)
        except (KeyError, TypeError, ValueError):
            continue
    if not cached:
        return found
    build = build_for(config.release["family"])
    for _, entry, specs in groups([], True):
        if entry is None:
            continue
        at = address(entry)
        symbol = parse_prototype(specs[0]["prototype"])[0]
        records = cached.get((at, symbol, tuple(s["name"] for s in specs)))
        if not records:
            continue
        try:
            wrapper, live = resolve(build, symbol, at)
        except SpecError:
            continue
        for record in records:
            if (record.get("live_symbol") != live.name or
                    record.get("live_file") != live.path.relative_to(ROOT).as_posix()):
                continue
            job = dict(entry=entry, specs=specs, cases=record["cases"], seed=record["seed"])
            # The kit hashes the timeout but omits it from the record. argparse
            # uses int 10 by default and float 10.0 for an explicit --timeout 10.
            if not any(key_for(job, build, wrapper, live, t) == record["key"] for t in (10, 10.0, 60.0)):
                continue
            if audit_record(record["key"]) != record:
                continue
            verdict = record.get("verdict")
            if verdict == "matches":
                if not valid_gates(record, generate(wrapper, live)[2], specs):
                    continue
            elif verdict not in ("weak_spec", "matched_low_coverage"):
                continue
            found[at].append((symbol, live.name, verdict))
    return found


def edition_proofs(edition):
    # dos_check binds one profile at import time. Keep edition caches isolated.
    if not (ROOT / ".work/dos_check/verdicts").is_dir():
        return {}
    python = ROOT / ".work/checker/venv/Scripts/python.exe"
    result = subprocess.run([python if python.exists() else sys.executable, __file__, "--proofs", edition],
                            check=True, stdout=subprocess.PIPE, timeout=600)
    return json.loads(result.stdout)


def main():
    editions = collections.defaultdict(dict)
    for row in table("functions"):
        functions = editions[row["family"], row["edition"]]
        entry = row["entry"].lower()
        if entry in functions:
            raise ValueError(f"duplicate function: {row}")
        functions[entry] = row
    queue = {(r["edition"], r["entry"].lower()): r["status"] for r in table("rebuild-queue")}
    unresolved = unresolved_calls(table("calls"), list(table("indirect-calls")), editions)
    older = {(r["old_name"], r["block_name"]) for r in table("proven-older")}
    clang = compiler()
    scans = {family: scan(clang, family) for family in (CLASSIC, DELUXE)}
    for name, path in scans[CLASSIC][1].items():
        if name.startswith("w2c_"):
            scans[DELUXE][1].setdefault(name, path)
    for name, path in scans[CLASSIC][2].items():
        if name.startswith("w2c_"):
            scans[DELUXE][2].setdefault(name, path)
    rows = []
    print("Current dos_check verdicts for section 5(a), (b), (c)")
    print("\t".join(("family", "edition", *STATES, "total", "complete_candidates", "unresolved_calls")))
    for (family, edition), functions in editions.items():
        records = edition_proofs(edition)
        group = list(inventory(family, edition, functions, scans[family], queue, unresolved, older, records))
        rows.extend(group)
        counts = collections.Counter(row[FIELDS.index("state")] for row in group)
        candidates = sum(row[FIELDS.index("static_candidate")] == "complete" for row in group)
        total = sum(row[FIELDS.index("unresolved_calls")] for row in group)
        print(family, edition, *(counts[state] for state in STATES), len(group), candidates, total, sep="\t")
    with (RESEARCH / "integration.tsv").open("w", encoding="utf-8", newline="") as stream:
        writer = csv.writer(stream, delimiter="\t", lineterminator="\n")
        writer.writerow(FIELDS)
        writer.writerows(rows)


if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] == "--proofs":
        print(json.dumps(proofs(sys.argv[2])))
    else:
        main()
