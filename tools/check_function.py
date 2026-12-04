"""Run one original Classic DOS function and its rebuilt C function on the same generated inputs.

Usage:
  py -3.12 tools/check_function.py NAME [--edition 1.02|1.02a|1.11|all] [--cases N] [--seed S]
      [--c-symbol SYMBOL] --research R --install I --library warlords2_classic_compare.dll

Prints one line per edition, `NAME EDITION matches (N cases)` or `NAME EDITION differs: case K ...`.
Exit code 0 when every edition matches, 1 when one differs, 2 when the function cannot be checked.

The original is found through research/functions.tsv (edition, entry, compiled_name), or through the
`entries` column of its spec. A function becomes checkable by one row in research/check-specs.tsv:

  name       the C name, e.g. w2c_rand (NAME on the command line may omit the w2c_ prefix)
  prototype  the C prototype; it gives the C argument and return types
  inputs     `;`-separated generated values:  x=int(LO..HI)  x=pick(A,B,..)
             buffers: b=bytes(N[,LO..HI])  b=words(N[,LO..HI])  b=fixed(HEXBYTES)  b=file(PATH,OFF,N)
             (file() reads from the --install folder)
  globals    `;`-separated original memory blocks, seeded like buffers and compared after the call:
             g@LOCATION=GENERATOR.  LOCATION is ds:0xOFF (data segment), abs:SSSS:0xOFF (Ghidra
             segment), ref:FUNC+0xN (the data-segment word operand at that code byte), or
             segref:FUNC+0xN:0xOFF (segment taken from the code). Prefix EDITION= and join with | for
             edition-specific places: 1.02=ds:0x10|1.11=ds:0x12
  dos_args   comma-separated words pushed for the original (cdecl, first argument lowest):
             a plain value is one word, far(b) or far(b+N) pushes offset then segment, long(v) two words.
             Blank: inputs in order (integers as words, buffers as far pointers).
  c_args     comma-separated C arguments: values, ptr(b+N) for a pointer, pt(x,y) for a W2cPoint.
             Blank: inputs in order (buffers as pointers). Globals reach C only through ptr(g).
  setup      optional: fpu (route the x87 emulator interrupts), limit=N (instructions per call)
  entries    optional: 1.02=SSSS:OOOO 1.02a=... when research/functions.tsv has no compiled_name yet
  notes      free text

The C function gets each global as a pointer to a block with the original byte layout. Every buffer and
global is compared byte for byte after the call (buffers with guard bytes on both sides), and so is the
return value (AL, AX or DX:AX by the C return type). A write by the original outside the stack and the
declared blocks is reported as a difference, since the spec must then list that global.
"""
import argparse
import csv
import ctypes as ct
import hashlib
import random
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src/modern/warlords2-classic/tests"))
from unicorn import UC_HOOK_INTR, UC_HOOK_MEM_WRITE  # noqa: E402
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX, UC_X86_REG_SP  # noqa: E402
from compare_dos import Original, Point, STACK, VERSIONS  # noqa: E402
from overlay_dos import load_overlay  # noqa: E402
from distance_dos import install_distance  # noqa: E402

SPECS = ROOT / "research/check-specs.tsv"
FUNCTIONS = ROOT / "research/functions.tsv"
ARENA, ARENA_END, GUARD = 0xA0000, 0xF0000, 16  # Argument buffers live above the stack and STOP.
FILL = bytes([0xa7]) * GUARD
# C type -> (ctypes type, width of the original's result: AL, AX or DX:AX). DOS int is 16 bits.
TYPES = {"void": (None, 0), "char": (ct.c_int8, 8), "signed char": (ct.c_int8, 8), "int8_t": (ct.c_int8, 8),
         "unsigned char": (ct.c_uint8, 8), "uint8_t": (ct.c_uint8, 8), "short": (ct.c_int16, 16),
         "int16_t": (ct.c_int16, 16), "unsigned short": (ct.c_uint16, 16), "uint16_t": (ct.c_uint16, 16),
         "int": (ct.c_int, 16), "unsigned": (ct.c_uint, 16), "unsigned int": (ct.c_uint, 16),
         "long": (ct.c_long, 32), "int32_t": (ct.c_int32, 32), "unsigned long": (ct.c_ulong, 32),
         "uint32_t": (ct.c_uint32, 32)}


class SpecError(Exception):
    pass


def norm(value, kind):
    ctype, bits = kind
    value &= (1 << bits) - 1
    return value - (1 << bits) if ctype(-1).value < 0 and value >> (bits - 1) else value


def c_type(decl):
    decl = re.sub(r"\bconst\b", "", decl).strip()
    if "*" in decl or "[" in decl:
        return ct.c_void_p, 32
    if re.search(r"\bW2cPoint\b", decl):
        return Point, 32
    words = decl.split()
    for n in (len(words), len(words) - 1):
        if " ".join(words[:n]) in TYPES:
            return TYPES[" ".join(words[:n])]
    raise SpecError(f"unsupported C type in '{decl}'")


def parse_prototype(text):
    m = re.fullmatch(r"\s*(.+?)\s*\b(\w+)\s*\((.*)\)\s*;?\s*", text)
    if not m:
        raise SpecError(f"cannot read prototype '{text}'")
    result, symbol, params = m.groups()
    if "*" in result:
        raise SpecError("pointer results are not supported")
    params = [p for p in params.split(",") if p.strip() not in ("", "void")]
    return symbol, c_type(result), [c_type(p)[0] for p in params]


class Ref:
    def __init__(self, block, offset=0):
        self.block, self.offset = block, offset

    def __add__(self, n):
        return Ref(self.block, self.offset + n)


class Block(Ref):
    """One buffer or global: original memory at seg:off and a C copy with the same bytes."""

    def __init__(self, name, seg, off, data, guard):
        super().__init__(self)
        self.name, self.seg, self.off, self.size, self.guard = name, seg, off, len(data), guard
        pad = FILL if guard else b""
        self.c = (ct.c_uint8 * (len(data) + 2 * len(pad))).from_buffer_copy(pad + bytes(data) + pad)
        self.start = 16 * seg + off - len(pad)

    def write(self, cpu):
        cpu.mem_write(self.start, bytes(self.c))

    def first_difference(self, cpu):
        dos, c = bytes(cpu.mem_read(self.start, len(self.c))), bytes(self.c)
        lead = GUARD if self.guard else 0
        for i, (a, b) in enumerate(zip(dos, c)):
            if a != b:
                where = f"{self.name}[{i - lead}]" if 0 <= i - lead < self.size else f"{self.name} guard {i - lead}"
                return f"{where} original 0x{a:02x} rebuilt 0x{b:02x}"
        return None


def generate(text, rng, edge, install):
    m = re.fullmatch(r"(\w+)\((.*)\)", text.strip())
    if not m:
        raise SpecError(f"cannot read generator '{text}'")
    kind, body = m.groups()
    if kind == "int":
        lo, hi = (int(v, 0) for v in body.split(".."))
        return (lo, hi)[edge] if edge is not None else rng.randint(lo, hi)
    if kind == "pick":
        values = [int(v, 0) for v in body.split(",")]
        return values[edge * (len(values) - 1)] if edge is not None else rng.choice(values)
    if kind == "fixed":
        return bytes.fromhex(body)
    if kind == "file":
        path, off, n = body.split(",")
        return (install / path.strip()).read_bytes()[int(off, 0):int(off, 0) + int(n, 0)]
    count, _, span = body.partition(",")
    lo, hi = (int(v, 0) for v in span.split("..")) if span else ((0, 255) if kind == "bytes" else (-32768, 32767))
    values = [rng.randint(lo, hi) for _ in range(int(count, 0))]
    if kind == "bytes":
        return bytes(v & 255 for v in values)
    if kind == "words":
        return b"".join(struct.pack("<H", v & 0xffff) for v in values)
    raise SpecError(f"unknown generator '{kind}'")


def split(text, sep):
    return [part.strip() for part in (text or "").split(sep) if part.strip()]


class Checker:
    def __init__(self, spec, edition, research, install, library, c_symbol=None):
        self.spec, self.edition, self.install = spec, edition, install
        self.symbol, self.result, self.params = parse_prototype(spec["prototype"])
        self.symbol = c_symbol or self.symbol
        self.setup = dict((s.split("=") + [""])[:2] for s in split(spec.get("setup"), " "))
        directory, digest = VERSIONS[edition]
        self.binary = (research / "references/local-builds" / directory / "WARLORD2.EXE").read_bytes()
        if hashlib.sha256(self.binary).hexdigest() != digest:
            raise SpecError(f"Classic {edition} executable hash mismatch")
        self.folder = research / "decompilation" / ("classic-" + edition)
        self.dos = Original(self.binary, edition)
        self.names = self.label_entries()
        entry = self.find_entry()
        self.dos.entries["self"] = self.names["self"] = entry
        self.load_code(entry)
        if "fpu" in self.setup:
            install_distance(self.dos, self.binary)
        self.foreign_int, self.fpu_sp, self.globals, self.stray = None, None, [], []
        self.dos.cpu.hook_add(UC_HOOK_INTR, self.interrupt)
        self.dos.cpu.hook_add(UC_HOOK_MEM_WRITE, self.memory_write)
        self.function = getattr(ct.CDLL(str(Path(library).resolve())), self.symbol)
        self.function.argtypes, self.function.restype = self.params, self.result[0]

    def label_entries(self):
        names = dict(self.dos.entries)
        with FUNCTIONS.open(encoding="utf-8") as stream:
            for row in csv.DictReader(stream, delimiter="\t"):
                if row["family"] == "warlords2-classic" and row["edition"] == self.edition:
                    seg, off = (int(v, 16) for v in row["entry"].split(":"))
                    for label in (row["listing_label"], row["evidence_label"], row["compiled_name"]):
                        if label:
                            names.setdefault(label.removeprefix("w2c_"), (seg - 0x1000, off))
        return names

    def find_entry(self):
        for item in split(self.spec.get("entries"), " "):
            edition, _, address = item.partition("=")
            if edition == self.edition:
                seg, off = (int(v, 16) for v in address.split(":"))
                return seg - 0x1000, off
        name = self.spec["name"].removeprefix("w2c_")
        with FUNCTIONS.open(encoding="utf-8") as stream:
            for row in csv.DictReader(stream, delimiter="\t"):
                if row["edition"] == self.edition and row["compiled_name"] == self.spec["name"]:
                    seg, off = (int(v, 16) for v in row["entry"].split(":"))
                    return seg - 0x1000, off
        raise SpecError(f"no Classic {self.edition} entry for {name} in functions.tsv or the spec")

    def load_code(self, entry):
        """Load the overlay segments of the function and of everything it calls."""
        callees = {}
        with (self.folder / "calls.tsv").open(encoding="utf-8") as stream:
            for row in csv.DictReader(stream, delimiter="\t"):
                if row["callee"]:
                    callees.setdefault(row["caller"], []).append(row["callee"])
        todo, seen = [f"{entry[0] + 0x1000:04x}:{entry[1]:04x}"], set()
        while todo:
            address = todo.pop()
            if address not in seen:
                seen.add(address)
                todo.extend(callees.get(address, ()))
        segments = set()
        for address in sorted(seen):
            if address[:4] in segments:
                continue
            segments.add(address[:4])
            self.dos.entries["@" + address] = (int(address[:4], 16) - 0x1000, int(address[5:], 16))
            try:
                load_overlay(self.dos, self.binary, self.folder, "@" + address, full_segment=True)
            except (ValueError, StopIteration):
                pass  # Resident code is already in the image.

    def location(self, text):
        places = dict((p.split("=", 1) if "=" in p else ("", p)) for p in text.split("|"))
        if places.get(self.edition, places.get("")) is None:
            raise SpecError(f"no {self.edition} place in '{text}'")
        text = places.get(self.edition, places.get(""))
        kind, _, rest = text.partition(":")
        word = lambda at: int.from_bytes(self.dos.cpu.mem_read(at, 2), "little")
        def code(expr):
            name, _, n = expr.partition("+")
            if name not in self.names:
                raise SpecError(f"unknown function '{name}' in location")
            seg, off = self.names[name]
            return 16 * seg + off + (int(n, 0) if n else 0)
        if kind == "ds":
            return self.dos.ds, int(rest, 0)
        if kind == "abs":
            seg, off = rest.split(":")
            return int(seg, 16) - 0x1000, int(off, 0)
        if kind == "ref":
            return self.dos.ds, word(code(rest))
        if kind == "segref":
            expr, off = rest.rsplit(":", 1)
            return word(code(expr)), int(off, 0)
        raise SpecError(f"unknown location '{text}'")

    def interrupt(self, cpu, number, data):
        if "fpu" in self.setup and 0x34 <= number <= 0x3d:
            self.fpu_sp = cpu.reg_read(UC_X86_REG_SP)  # The emulator's own work is not the function's.
            return
        self.foreign_int = number
        cpu.emu_stop()

    def memory_write(self, cpu, access, address, size, value, data):
        if 16 * STACK <= address < 16 * STACK + 0x10000 or ARENA <= address < ARENA_END:
            return
        if self.fpu_sp is not None:
            if cpu.reg_read(UC_X86_REG_SP) < self.fpu_sp:
                return
            self.fpu_sp = None
        if not any(b.start <= address < b.start + len(b.c) for b in self.globals):
            self.stray.append(address)

    def make_case(self, rng, edge):
        values, blocks, self.globals, self.stray, arena = {}, [], [], [], ARENA
        for item in split(self.spec.get("inputs"), ";"):
            name, _, gen = item.partition("=")
            value = generate(gen, rng, edge, self.install)
            if isinstance(value, bytes):
                value = Block(name.strip(), arena >> 4, GUARD, value, True)
                arena += (len(value.c) + 15) & ~15
                blocks.append(value)
            values[name.strip()] = value
        for item in split(self.spec.get("globals"), ";"):
            head, _, gen = item.rpartition("=")  # Edition-specific places contain '=' too.
            name, _, place = head.partition("@")
            block = Block(name.strip(), *self.location(place.strip()), generate(gen, rng, None, self.install), False)
            self.globals.append(block)
            values[name.strip()] = block
        return values, blocks + self.globals

    def arguments(self, values):
        def far(ref):
            return [ref.block.off + ref.offset, ref.block.seg]
        def long(v):
            return [v & 0xffff, (v >> 16) & 0xffff]
        def ptr(ref):
            lead = GUARD if ref.block.guard else 0
            return ct.c_void_p(ct.addressof(ref.block.c) + lead + ref.offset)
        env = {"__builtins__": {}, "far": far, "long": long, "ptr": ptr, "pt": Point, **values}
        inputs = [v for v in values.values() if not (isinstance(v, Block) and not v.guard)]
        if self.spec.get("dos_args", "").strip():
            raw = eval("(" + self.spec["dos_args"] + ",)", env)
        else:
            raw = [far(v) if isinstance(v, Ref) else v for v in inputs]
        words = []
        for item in raw:
            words.extend(item if isinstance(item, list) else [item & 0xffff])
        if self.spec.get("c_args", "").strip():
            c_args = list(eval("(" + self.spec["c_args"] + ",)", env))
        else:
            c_args = [ptr(v) if isinstance(v, Ref) else v for v in inputs]
        if len(c_args) != len(self.params):
            raise SpecError(f"{len(c_args)} C arguments for {len(self.params)} parameters")
        return words, c_args

    def run_case(self, rng, edge):
        values, blocks = self.make_case(rng, edge)
        words, c_args = self.arguments(values)
        shown = " ".join(f"{k}={v}" if not isinstance(v, Block) else f"{k}={bytes(v.c)[GUARD:GUARD + 12].hex()}"
                         for k, v in values.items() if not (isinstance(v, Block) and not v.guard))
        for block in blocks:
            block.write(self.dos.cpu)
        self.foreign_int = None
        try:
            self.dos.run("self", *words, instruction_limit=int(self.setup.get("limit", 2000000)))
        except AssertionError:
            return shown, ("original used INT %02xh, not checkable" % self.foreign_int if self.foreign_int
                           is not None else "original did not return (instruction limit or stack)")
        ax, dx = (self.dos.cpu.reg_read(r) for r in (UC_X86_REG_AX, UC_X86_REG_DX))
        if self.stray:
            at = self.stray[0] - 16 * self.dos.ds
            where = f"ds:0x{at:04x}" if 0 <= at < 0x10000 else f"linear 0x{self.stray[0]:05x}"
            return shown, f"original wrote undeclared memory at {where}; list it in globals"
        try:
            result = self.function(*c_args)
        except OSError as error:
            return shown, f"rebuilt C crashed: {error}"
        if self.result[0] is not None:
            original = norm(ax | (dx << 16), self.result)
            rebuilt = norm(int(getattr(result, "value", result)), self.result)
            if original != rebuilt:
                return shown, f"original returns {original} rebuilt returns {rebuilt}"
        for block in blocks:
            difference = block.first_difference(self.dos.cpu)
            if difference:
                return shown, difference
        return shown, None

    def check(self, cases, seed):
        rng = random.Random(seed)
        for k in range(cases):
            edge = k if k < 2 else None
            shown, problem = self.run_case(rng, edge)
            if problem:
                return f"differs: case {k} input {shown or '(globals only)'}: {problem}"
        return f"matches ({cases} cases)"


def load_spec(name):
    with SPECS.open(encoding="utf-8") as stream:
        rows = [r for r in csv.DictReader(stream, delimiter="\t") if not r["name"].startswith("#")]
    for row in rows:
        if row["name"] in (name, "w2c_" + name):
            return row
    raise SpecError(f"{name} has no row in {SPECS.relative_to(ROOT)}")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("name")
    parser.add_argument("--edition", default="1.02", choices=[*VERSIONS, "all"])
    parser.add_argument("--cases", type=int, default=200)
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--c-symbol", help="call this C function instead of the spec's (for a negative check)")
    parser.add_argument("--research", type=Path, required=True)
    parser.add_argument("--install", type=Path, required=True)
    parser.add_argument("--library", type=Path, required=True)
    args = parser.parse_args()
    status = 0
    for edition in (VERSIONS if args.edition == "all" else [args.edition]):
        try:
            spec = load_spec(args.name)
            checker = Checker(spec, edition, args.research, args.install, args.library, args.c_symbol)
            verdict = checker.check(args.cases, args.seed)
        except SpecError as error:
            print(f"{args.name} {edition} cannot be checked: {error}")
            return 2
        print(f"{args.name} {edition} {verdict}")
        status |= verdict.startswith("differs")
    return status


if __name__ == "__main__":
    sys.exit(main())
