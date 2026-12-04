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
             g@LOCATION=farptr(GENERATOR): the global is a far pointer (offset word, then segment word).
             The checker puts a guarded buffer from GENERATOR in its argument arena, stores its
             offset:segment at LOCATION, and compares both the buffer and the pointer afterwards.
             Any buffer may take overlays seeded separately: bytes(0xa560,0..8) +0xbc:words(16,-1..1)
             g@LOCATION=handle(GENERATOR): the global holds a memory handle to a block from GENERATOR;
             handle() holds 0. The 1d28 memory manager is modelled (check_hooks.py): mem_lock returns the
             block, C takes ptr(g) for the block or cell(g) for the pointer that stands for the handle.
  dos_args   comma-separated words pushed for the original (cdecl, first argument lowest):
             a plain value is one word, far(b) or far(b+N) pushes offset then segment, long(v) two words.
             Blank: inputs in order (integers as words, buffers as far pointers).
  c_args     comma-separated C arguments: values, ptr(b+N) for a pointer, pt(x,y) for a W2cPoint.
             Blank: inputs in order (buffers as pointers). Globals reach C only through ptr(g).
             A far-pointer global g: ptr(g+N) points into the buffer it points at, cell(g) points at a
             C pointer variable that holds the buffer's address (far(g+N) works in dos_args too).
  setup      optional: fpu (route the x87 emulator interrupts), limit=N (instructions per call)
  entries    optional: 1.02=SSSS:OOOO 1.02a=... when research/functions.tsv has no compiled_name yet
  notes      free text
  originals  optional: `;`-separated callees that run as the ORIGINAL code, `PROTOTYPE @ PLACE`, PLACE a label
             or 1.02=SSSS:OOOO|1.11=... The C calls them with W2C_CALL (block_hooks.h); the checker runs the
             original on the same blocks (check_hooks.py says how memory outside the blocks is compared).

The C function gets each global as a pointer to a block with the original byte layout. Every buffer and
global is compared byte for byte after the call (buffers with guard bytes on both sides), and so is the
return value (AL, AX or DX:AX by the C return type). A write by the original outside the stack and the
declared blocks is reported as a difference, since the spec must then list that global.

Far-pointer globals follow the same rule: rebuilt C takes what the original reaches through the pointer.
A function that only reads or writes through it takes the data pointer, `const uint8_t *workspace` with
ptr(g), the way every other global is passed. A function that reads, moves or stores the pointer itself
takes `uint8_t **workspace` with cell(g); after the call the C pointer is turned back into offset:segment
(same segment, offset moved by the same number of bytes) and compared with the original's 4 bytes. NULL is
0000:0000. A rebuilt pointer outside the buffer and its guards is a difference. Not supported: a pointer
to another segment the original loads itself, far pointers stored inside the pointed-to buffer (pointer to
pointer), huge-pointer normalisation (an offset carried into the segment) and buffers over 64 KB.
"""
import argparse
import csv
import ctypes as ct
import hashlib
import random
import sys
from pathlib import Path

import check_hooks as hooks
from check_values import (ARENA, ARENA_END, GUARD, ROOT, Block, FarPointer, Ref, SpecError, generate, norm,
                          parse_prototype, split)
from unicorn import UC_HOOK_INTR, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX, UC_X86_REG_SP
from compare_dos import Original, Point, STACK, VERSIONS
from overlay_dos import load_overlay
from distance_dos import install_distance

SPECS = ROOT / "research/check-specs.tsv"
FUNCTIONS = ROOT / "research/functions.tsv"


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
        self.bridging, self.callee_sp, self.bridge_problem, self.blocks = False, None, None, []
        self.limit = int(self.setup.get("limit", 2000000))
        self.dos.cpu.hook_add(UC_HOOK_INTR, self.interrupt)
        self.dos.cpu.hook_add(UC_HOOK_MEM_WRITE, self.memory_write)
        self.lib = ct.CDLL(str(Path(library).resolve()))
        self.function = getattr(self.lib, self.symbol)
        self.function.argtypes, self.function.restype = self.params, self.result[0]
        self.memory = hooks.MemoryModel(self)
        self.callees = [hooks.Callee(self, text) for text in split(spec.get("originals"), ";")]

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

    def callee_entry(self, place):
        places = dict((p.split("=", 1) if "=" in p else ("", p)) for p in place.split("|"))
        text = places.get(self.edition, places.get(""))
        if text is None:
            raise SpecError(f"no {self.edition} place for an original callee in '{place}'")
        if ":" in text:
            seg, off = (int(v, 16) for v in text.split(":"))
            return seg - 0x1000, off
        if text.removeprefix("w2c_") not in self.names:
            raise SpecError(f"unknown original callee '{text}'")
        return self.names[text.removeprefix("w2c_")]

    def all_blocks(self):
        return self.blocks + self.memory.allocs

    def resolve(self, address):
        return hooks.resolve(self.all_blocks(), address)

    def lookup(self, seg, off):
        return hooks.lookup(self.all_blocks(), seg, off)

    def sync_to_dos(self):
        problem = next(filter(None, (far.sync(self.resolve) for far in self.far)), None)
        for block in self.all_blocks():
            block.write(self.dos.cpu)
        return problem

    def sync_from_dos(self):
        for block in self.all_blocks():
            ct.memmove(block.c, bytes(self.dos.cpu.mem_read(block.start, len(block.c))), len(block.c))
        return next(filter(None, (far.back(self.lookup) for far in self.far)), None)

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
        if self.memory.clock_read(self, cpu, number):
            return
        if "fpu" in self.setup and 0x34 <= number <= 0x3d:
            self.fpu_sp = cpu.reg_read(UC_X86_REG_SP)  # The emulator's own work is not the function's.
            return
        self.foreign_int = number
        cpu.emu_stop()

    def memory_write(self, cpu, access, address, size, value, data):
        if self.bridging or 16 * STACK <= address < 16 * STACK + 0x10000 or ARENA <= address < ARENA_END:
            return
        if self.callee_sp is not None:  # An original callee's writes are compared with the rebuilt side's.
            if cpu.reg_read(UC_X86_REG_SP) <= self.callee_sp:
                return
            self.callee_sp = None
        if self.fpu_sp is not None:
            if cpu.reg_read(UC_X86_REG_SP) < self.fpu_sp:
                return
            self.fpu_sp = None
        if not any(b.start <= address < b.start + len(b.c) for b in self.globals):
            self.stray.append(address)

    def make_case(self, rng, edge):
        values, blocks, self.globals, self.stray, arena = {}, [], [], [], ARENA
        self.far, self.global_names = [], set()
        self.memory.reset()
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
            name, gen = name.strip(), gen.strip()
            self.global_names.add(name)
            if gen.startswith(("farptr(", "handle(")) and gen.endswith(")"):
                inner, where = gen[7:-1].strip(), self.location(place.strip())
                data = generate(inner, rng, None, self.install) if inner or gen[0] == "f" else None
                if gen[0] == "f":
                    far = FarPointer(name, where, data, arena)
                else:
                    far, self.memory.strict = hooks.HandleSlot(self.memory, name, where, data, arena), True
                arena += (len(far.target.c) + 15) & ~15
                if arena > ARENA_END:
                    raise SpecError("argument buffers do not fit in the arena")
                self.far.append(far)
                self.globals.append(far.slot)
                blocks += [far.target] if data is not None else []
                values[name] = far.target
                continue
            block = Block(name, *self.location(place.strip()), generate(gen, rng, None, self.install), False)
            self.globals.append(block)
            values[name] = block
        self.memory.arena = arena
        return values, blocks + self.globals

    def arguments(self, values):
        def far(ref):
            return [ref.block.off + ref.offset, ref.block.seg]
        def long(v):
            return [v & 0xffff, (v >> 16) & 0xffff]
        def ptr(ref):
            lead = GUARD if ref.block.guard else 0
            return ct.c_void_p(ct.addressof(ref.block.c) + lead + ref.offset)
        def cell(ref):
            if ref.block.far is None:
                raise SpecError(f"cell({ref.block.name}): not a farptr global")
            return ct.c_void_p(ct.addressof(ref.block.far.cell))
        env = {"__builtins__": {}, "far": far, "long": long, "ptr": ptr, "cell": cell, "pt": Point, **values}
        inputs = [v for k, v in values.items() if k not in self.global_names]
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
                         for k, v in values.items() if k not in self.global_names)
        cpu, self.blocks = self.dos.cpu, blocks
        for block in blocks:
            block.write(cpu)
        before = hooks.snapshot(cpu) if self.callees else None
        self.foreign_int = self.callee_sp = self.bridge_problem = None
        try:
            self.dos.run("self", *words, instruction_limit=self.limit)
        except AssertionError:
            return shown, self.memory.problem or (
                "original used INT %02xh, not checkable" % self.foreign_int if self.foreign_int is not None
                else "original did not return (instruction limit or stack)")
        ax, dx = (cpu.reg_read(r) for r in (UC_X86_REG_AX, UC_X86_REG_DX))
        if self.stray:
            at = self.stray[0] - 16 * self.dos.ds
            where = f"ds:0x{at:04x}" if 0 <= at < 0x10000 else f"linear 0x{self.stray[0]:05x}"
            return shown, f"original wrote undeclared memory at {where}; list it in globals"
        after = hooks.snapshot(cpu) if before else None
        if before:  # The rebuilt side's original callees start from the same memory.
            cpu.mem_write(0, before)
        self.memory.phase, self.memory.clock = "c", 0
        try:
            result = self.function(*c_args)
        except OSError as error:
            return shown, f"rebuilt C crashed: {error}"
        problem = self.bridge_problem or self.memory.problem
        rebuilt = hooks.snapshot(cpu) if before else None
        if before:
            cpu.mem_write(0, after)
        for far in self.far:
            problem = problem or far.sync(self.resolve)
        released, freed_problem = self.memory.finish()
        problem = problem or freed_problem
        if problem:
            return shown, problem
        if self.result[0] is not None:
            original = norm(ax | (dx << 16), self.result)
            rebuilt_result = norm(int(getattr(result, "value", result)), self.result)
            if original != rebuilt_result:
                return shown, f"original returns {original} rebuilt returns {rebuilt_result}"
        for block in self.all_blocks():
            difference = None if block.name in released else block.first_difference(cpu)
            if difference:
                return shown, difference
        return shown, (hooks.memory_difference(after, rebuilt, self.all_blocks()) if before else None)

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
