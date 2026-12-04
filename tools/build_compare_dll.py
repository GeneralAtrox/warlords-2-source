"""Build warlords2_classic_compare.dll with MSVC cl and link, without CMake (for MAGNUS).

Usage: python tools/build_compare_dll.py OUTPUT_DIR [--vcvars PATH_TO_vcvars64.bat]
Compiles the sources CMakeLists.txt lists for the warlords2_classic_compare target and exports every
defined external w2c_ function (a .def file made from dumpbin /symbols), as WINDOWS_EXPORT_ALL_SYMBOLS does.
"""
import argparse
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src/modern/warlords2-classic"
VCVARS = r"C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"


def sources():
    text = (SOURCE / "CMakeLists.txt").read_text(encoding="utf-8")
    names = re.search(r"add_library\(warlords2_classic_compare SHARED EXCLUDE_FROM_ALL ([^)]*)\)", text).group(1).split()
    names += re.search(r"target_sources\(warlords2_classic_compare PRIVATE ([^)]*)\)", text).group(1).split()
    return [SOURCE / n for n in names]


def msvc(command, out, vcvars):
    """Run one command inside the vcvars environment, bounded, and fail loudly."""
    result = subprocess.run(f'call "{vcvars}" >nul && {command}', shell=True, cwd=out, timeout=600,
                            capture_output=True, text=True, env=dict(os.environ, TEMP=str(out), TMP=str(out)))
    if result.returncode:
        sys.exit(result.stdout[-3000:] + result.stderr[-2000:])
    return result.stdout


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=Path)
    parser.add_argument("--vcvars", default=VCVARS)
    args = parser.parse_args()
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    files = " ".join(f'"{s}"' for s in sources())
    msvc(f'cl /nologo /c /O2 /MD /W3 /std:c11 /D_CRT_SECURE_NO_WARNINGS /DW2C_COMPARE /I"{SOURCE}" {files}', out, args.vcvars)
    objects = sorted(out.glob("*.obj"))
    listing = msvc("dumpbin /nologo /symbols " + " ".join(f'"{o.name}"' for o in objects), out, args.vcvars)
    exports = sorted({m.group(1) for m in re.finditer(r"SECT\w+\s+notype \(\)\s+External\s+\|\s+(w2c_\w+)", listing)})
    (out / "warlords2_classic_compare.def").write_text("EXPORTS\n" + "".join(f"    {e}\n" for e in exports))
    msvc("link /nologo /DLL /DEF:warlords2_classic_compare.def /OUT:warlords2_classic_compare.dll "
         + " ".join(f'"{o.name}"' for o in objects), out, args.vcvars)
    for o in objects:
        o.unlink()
    print(f"{out / 'warlords2_classic_compare.dll'}: {len(exports)} w2c_ functions exported")


if __name__ == "__main__":
    main()
