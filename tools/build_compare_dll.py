"""Build warlords2_classic_compare.dll (or with --family deluxe warlords2_deluxe_compare.dll) with MSVC cl and
link, without CMake (for MAGNUS).

Usage: python tools/build_compare_dll.py OUTPUT_DIR [--family classic|deluxe] [--vcvars PATH_TO_vcvars64.bat]
Compiles the sources CMakeLists.txt lists for the warlords2_classic_compare target (Deluxe: the
warlords2_deluxe_objects library, which holds the block-form pilot_dx.c) and exports every defined external
w2c_ or w2d_ function (a .def file made from dumpbin /symbols), as WINDOWS_EXPORT_ALL_SYMBOLS does. File lists go
to cl and link through @ response files and to dumpbin in batches, so a long source list does not overflow the
command line (cmd.exe stops at 8191 characters).
"""
import argparse
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TREES = {"classic": ROOT / "src/modern/warlords2-classic", "deluxe": ROOT / "src/modern/warlords2-deluxe"}
VSWHERE = r"C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe"


def sources(family):
    text = (TREES[family] / "CMakeLists.txt").read_text(encoding="utf-8")
    if family == "deluxe":
        names = re.search(r"add_library\(warlords2_deluxe_objects OBJECT ([^)]*)\)", text).group(1).split()
        return [TREES[family] / n for n in names]
    names = re.search(r"add_library\(warlords2_classic_compare SHARED EXCLUDE_FROM_ALL ([^)]*)\)", text).group(1).split()
    for more in re.findall(r"target_sources\(warlords2_classic_compare PRIVATE ([^)]*)\)", text):
        names.extend(more.split())
    return [TREES[family] / n for n in names]


def find_vcvars():
    path = subprocess.run([VSWHERE, "-latest", "-products", "*", "-property", "installationPath"],
                          capture_output=True, text=True, timeout=60).stdout.strip()
    return str(Path(path) / "VC/Auxiliary/Build/vcvars64.bat")


def msvc(command, out, vcvars):
    """Run one command inside the vcvars environment, bounded, and fail loudly."""
    env = dict(os.environ, TEMP=str(out), TMP=str(out))
    env["PATH"] = str(Path(VSWHERE).parent) + os.pathsep + os.environ["PATH"]
    result = subprocess.run(f'call "{vcvars}" >nul && {command}', shell=True, cwd=out, timeout=600,
                            capture_output=True, text=True, env=env)
    if result.returncode:
        sys.exit(result.stdout + result.stderr)
    return result.stdout


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=Path)
    parser.add_argument("--family", choices=sorted(TREES), default="classic")
    parser.add_argument("--vcvars")
    args = parser.parse_args()
    args.vcvars = args.vcvars or find_vcvars()
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    files, flags = sources(args.family), []
    if args.family == "classic":
        sys.path.insert(0, str(ROOT / "tools/dos_check"))
        from dos_check.build import classic_lanes
        _, extra, flags = classic_lanes(TREES["classic"])
        files.extend(TREES["classic"] / n for n in extra)
    name = f"warlords2_{args.family}_compare"
    (out / "sources.rsp").write_text(subprocess.list2cmdline([*flags, *map(str, files)]) + "\n", encoding="utf-8")
    # The paused Deluxe tree still has narrowing diagnostics at /W4.
    warnings = "/W4 /WX" if args.family == "classic" else "/W3"
    msvc(f'cl /nologo /c /O2 /MD {warnings} /MP4 /std:c11 /D_CRT_SECURE_NO_WARNINGS /DW2C_COMPARE /I"{TREES[args.family]}" @sources.rsp',
         out, args.vcvars)
    objects = sorted(out.glob("*.obj"))
    listing = "".join(msvc("dumpbin /nologo /symbols " + " ".join(f'"{o.name}"' for o in objects[i:i + 40]), out,
                           args.vcvars) for i in range(0, len(objects), 40))
    exports = sorted({m.group(1) for m in re.finditer(r"SECT\w+\s+notype \(\)\s+External\s+\|\s+(w2[cd]_\w+)", listing)})
    (out / f"{name}.def").write_text("EXPORTS\n" + "".join(f"    {e}\n" for e in exports))
    (out / "objects.rsp").write_text("\n".join(f'"{o.name}"' for o in objects) + "\n", encoding="utf-8")
    msvc(f"link /nologo /DLL /DEF:{name}.def /OUT:{name}.dll @objects.rsp", out, args.vcvars)
    for o in [*objects, out / "sources.rsp", out / "objects.rsp"]:
        o.unlink()
    print(f"{out / (name + '.dll')}: {len(exports)} functions exported")


if __name__ == "__main__":
    main()
