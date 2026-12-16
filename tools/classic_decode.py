"""Read verified flat MZ images and walk reachable 16-bit instructions."""

import json
import re
from collections import Counter
from dataclasses import dataclass
from hashlib import sha256
from struct import pack, unpack_from

from capstone import CS_ARCH_X86, CS_MODE_16, Cs
from capstone.x86 import X86_REG_BP, X86_REG_DS
from match_donor_symbols import table

DIS = Cs(CS_ARCH_X86, CS_MODE_16)
DIS.detail = True


def word(data, pos):
    return unpack_from("<H", data, pos)[0]


def addr(s, off):
    return f"{s + 4096:04x}:{off:04x}"


def location(a):
    return int(a[:4], 16) - 4096, int(a[5:], 16)


@dataclass
class Body:
    signature: bytes
    ops: tuple
    size: int
    digest: str
    indirect: int
    count: int
    tokens: tuple
    ips: tuple

    def values(self, k):
        return tuple(v for kind, v in self.ops if kind == k)


class Bad(ValueError):
    pass


class Edition:
    def __init__(self, research, info):
        self.ed = edition = info["edition"]
        base = research / info["analysis"]
        meta = json.loads((base / "layout.json").read_bytes())
        flat = (base / "analysis.exe").read_bytes()
        self.raw = (research / info["original"]).read_bytes()
        if (
            sha256(self.raw).hexdigest() != info["sha256"]
            or sha256(flat).hexdigest() != meta["flat_sha256"]
            or meta["input_sha256"] != info["sha256"]
        ):
            raise ValueError("Image hash mismatch: " + edition)
        self.im = flat[16 * word(flat, 8) :]
        self.fix = {
            word(flat, p + 2) * 16 + word(flat, p)
            for p in range(word(flat, 24), word(flat, 24) + 4 * word(flat, 6), 4)
        }
        self.ds = word(self.im, 1)
        if self.ds + 4096 != int(meta["dgroup"], 16):
            raise ValueError("DGROUP mismatch")
        mapping = json.loads((base / "overlay-map.json").read_bytes())
        (self.dslen,) = [v["size"] for v in mapping["segments"] if v["seg"] == self.ds and not v["flags"]]
        self.data = self.im[self.ds * 16 : self.ds * 16 + self.dslen]
        self.ranges = {}
        for r in table(base / "segments.tsv"):
            self.ranges[int(r["ghidra_segment"], 16) - 4096] = (
                int(r["min_offset"], 16),
                int(r["end_offset_exclusive"], 16),
                int(r["original_file_offset_at_min"], 16),
                r["type"],
            )
        for o in mapping["overlays"]:
            for i, off in enumerate(o["entries"]):
                p = o["stub"] * 16 + 32 + 5 * i
                if self.im[p : p + 5] != pack("<BHH", 0xEA, off, o["code"]) or p + 3 not in self.fix:
                    raise ValueError("Bad overlay thunk")
        self.entries, self.coord, self.alias = {}, {}, {}
        for r in table(base / "functions.tsv"):
            a = r["address"]
            s, ip = location(a)
            linear = s * 16 + ip
            (s,) = [seg for seg, (lo, hi, _, _) in self.ranges.items() if lo <= linear - seg * 16 < hi]
            ip = linear - s * 16
            self.coord[a] = s, ip
            self.alias[addr(s, ip)] = a
            lo, hi, pos, _ = self.ranges[s]
            if not lo <= ip < hi or pos + ip - lo != int(r["original_file_offset"], 16):
                raise ValueError((edition, a, "invalid index"))
            self.entries[a] = pos + ip - lo
        self.bodies, self.bad = {}, {}

    def entry_bytes(self, a):
        """Contiguous entry run only. Stop-address translation must never span a gap."""
        f = self.bodies[a]
        start = end = self.coord[a][1]
        for ip, (_, raw, _) in zip(f.ips, f.tokens, strict=True):
            if ip < start:
                continue
            if ip != end:
                break
            end += len(raw)
        if start == end:
            raise ValueError(f"Missing entry instruction at {a}")
        pos = self.entries[a]
        return self.raw[pos : pos + end - start]

    def decode(self):
        for a in self.entries:
            try:
                self.bodies[a] = walk(self, a)
            except Bad as e:
                self.bad[a] = str(e)
        # Ghidra can omit real callees. Walk these for graph evidence only.
        missing = {v for f in self.bodies.values() for v in f.values("code")} - self.entries.keys()
        while missing:
            a = min(missing)
            missing.remove(a)
            if a in self.coord:
                continue
            s, ip = location(a)
            if s in self.ranges and self.ranges[s][0] <= ip < self.ranges[s][1]:
                self.coord[a] = s, ip
                try:
                    self.bodies[a] = walk(self, a)
                    missing.update(set(self.bodies[a].values("code")) - self.coord.keys())
                except Bad:
                    pass
        print(
            self.ed,
            len(self.entries),
            "indexed,",
            len(self.entries) - len(self.bad),
            "decoded, exclusions",
            dict(Counter(self.bad.values())),
            flush=True,
        )
        return self


# Borland bounded jump tables. The count is the inclusive maximum plus one.
GUARD = re.compile(rb"(?:\x83\xfb(.)|\x81\xfb(..))(?:\x76\x03\xe9..|\x77.)\xd1\xe3$", re.DOTALL)


SPARSE = re.compile(
    rb"\xb9(..)\xbb(..)(\x66?)\x2e\x8b\x07\3\x3b\x46."
    rb"\x74[\x07\x08]\x83\xc3([\x02\x04])\xe2[\xf1\xf3]"
    rb"(?:\xe9..|\xeb.)(\x03\xc9\x03\xd9)?\Z",
    re.DOTALL,
)


def walk(e, a):
    s, start = e.coord[a]
    low, high, raw, _ = e.ranges[s]
    base = s * 16
    todo, done, tables = [start], {}, []
    indirect = 0
    while todo:
        ip = todo.pop()
        if ip in done:
            continue
        if not low <= ip < high:
            raise Bad("outside code")
        for ins in DIS.disasm(e.im[base + ip : base + min(ip + 192, high)], ip):
            ip = ins.address
            if ip in done:
                break
            end = ip + ins.size
            b, m = ins.bytes, ins.mnemonic
            # Capstone 5 detail view avoids copying all operands on every step.
            x = ins._raw.detail.contents.arch.x86
            enc = x.encoding
            refs = []
            stop = m.startswith(("ret", "iret", "lret"))
            if m in ("int3", "hlt", "ud2"):
                raise Bad("trap")
            if m in ("lcall", "ljmp") and b[0] in (0x9A, 0xEA):
                if len(b) != 5 or base + ip + 3 not in e.fix:
                    raise Bad("far target without relocation")
                refs.append(("code", addr(word(b, 3), word(b, 1))))
                b[1:] = bytes(4)
                stop = m == "ljmp"
            elif m == "call" and b[0] == 0xE8:
                refs.append(("code", addr(s, (end + word(b, 1)) & 65535)))
                b[1:] = bytes(2)
            elif b[:3] == b"\x2e\xff\x67":
                g = SPARSE.search(e.im[max(base + low, base + ip - 30) : base + ip])
                if not g:
                    raise Bad("unknown sparse switch")
                n, u = word(g[1], 0), word(g[2], 0)
                width = g[4][0]
                if not n or b[3] != n * 2 or (bool(g[3]), bool(g[5])) != ((width == 4),) * 2:
                    raise Bad("sparse switch bounds")
                t = u + width * n
                if not low <= u < t + 2 * n <= high:
                    raise Bad("sparse switch outside code")
                at = ip - len(g[0]) + 3
                if at not in done or done[at][0][1][0] != 0xBB:
                    raise Bad("missing switch base")
                done[at] = (("mov", b"\xbb\0\0", ("table",)), [("table", u - start)])
                tables.append((u, t + 2 * n))
                keys = e.im[base + u : base + t]
                targets = unpack_from(f"<{n}H", e.im, base + t)
                refs.append(("switch", (u - start, keys, tuple(v - start for v in targets))))
                todo.extend(targets)
                stop = True
            elif b[:3] == b"\x2e\xff\xa7":
                g = GUARD.search(e.im[max(base + low, base + ip - 11) : base + ip])
                if not g:
                    raise Bad("unknown switch")
                n = int.from_bytes(g[1] or g[2], "little") + 1
                t = word(b, 3)
                if not low <= t < t + 2 * n <= high:
                    raise Bad("switch outside code")
                tables.append((t, t + 2 * n))
                targets = unpack_from(f"<{n}H", e.im, base + t)
                todo.extend(targets)
                refs.append(("switch", (t - start, tuple(v - start for v in targets))))
                b[3:] = bytes(2)
                stop = True
            elif b[:2] == b"\xff\x26" and len(b) == 4:
                refs.append(("ds", word(b, 2)))
                b[2:] = bytes(2)
                indirect += 1
                stop = True
            elif m.startswith(("j", "loop", "ljmp")):
                if x.operands[0].type != 2 or m == "ljmp":
                    raise Bad("indirect jump")
                todo.append(x.operands[0].imm & 65535)
                stop = m == "jmp"
            else:
                if m in ("call", "lcall"):
                    indirect += 1
                if enc.disp_size == 2:
                    mem = next((op.mem for op in x.operands[: x.op_count] if op.type == 3), None)
                    if mem is not None and mem.segment in (0, X86_REG_DS) and mem.base != X86_REG_BP:
                        p = enc.disp_offset
                        refs.append(("ds", word(b, p)))
                        b[p : p + 2] = bytes(2)
                if enc.imm_size == 2 and enc.imm_offset:
                    p = enc.imm_offset
                    v = word(b, p)
                    if base + ip + p in e.fix:
                        refs.append(("seg", v))
                        b[p : p + 2] = bytes(2)
                    elif m in ("mov", "push", "add") and 0x100 <= v:
                        # Tentative only. Unequal literals must later prove to be addresses.
                        refs.append(("imm", v))
                        b[p : p + 2] = bytes(2)
            token = (m, bytes(b), tuple(k for k, v in refs))
            done[ip] = (token, refs)
            if stop:
                break
        else:
            if ip not in done or end == high or end <= ip:
                raise Bad("decode failure")
            todo.append(end)
    sig, digest = sha256(), sha256()
    size, prev = 0, low
    ops, tokens = [], []
    last_seg = None
    for ip, (token, refs) in sorted(done.items()):
        if last_seg is not None and prev == ip and refs and refs[-1][0] == "imm":
            target = addr(last_seg, refs[-1][1])
            if target in e.alias:
                refs[-1] = ("ptr", e.alias[target])
                token = token[:2] + (tuple(k for k, v in refs),)
        last_seg = next((v for k, v in refs if k == "seg" and v in e.ranges), None)
        n = len(token[1])
        if ip < prev or any(ip < hi and ip + n > lo for lo, hi in tables):
            raise Bad("overlap")
        prev = ip + n
        sig.update(repr((ip - start, token)).encode())
        digest.update(e.raw[raw + ip - low : raw + ip - low + n])
        size += n
        ops.extend(refs)
        tokens.append(token)
    ops = [(k, e.alias.get(v, v) if k == "code" else v) for k, v in ops]
    return Body(
        sig.digest(),
        tuple(ops),
        size,
        digest.hexdigest(),
        indirect,
        len(done),
        tuple(tokens),
        tuple(sorted(done)),
    )
