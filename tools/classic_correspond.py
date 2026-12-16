"""Establish injective address correspondences separately from body equality."""

import itertools
from collections import Counter, defaultdict

from classic_decode import addr, location
from match_donor_symbols import ROOT, table


def groups(pairs):
    g = defaultdict(list)
    for a, k in pairs:
        g[k].append(a)
    return g


def unique(left, right):
    x, y = groups(left), groups(right)
    return {v[0]: y[k][0] for k, v in x.items() if len(v) == len(y[k]) == 1}


def consistent(pairs):
    p = set(pairs)
    l, r = Counter(a for a, b in p), Counter(b for a, b in p)
    return {a: b for a, b in sorted(p) if l[a] == r[b] == 1}


def same(f, g):
    return (
        f.signature == g.signature
        and f.tokens == g.tokens
        and tuple(i - f.ips[0] for i in f.ips) == tuple(i - g.ips[0] for i in g.ips)
        and f.values("switch") == g.values("switch")
    )


def votes(A, B, pairs, kind):
    return Counter(
        (x, y)
        for a, b in pairs.items()
        for x, y in zip(A.bodies[a].values(kind), B.bodies[b].values(kind), strict=True)
    )


def named(edition):
    # functions.tsv also contains the matches emitted by this tool. Only the
    # independent name-map can establish an interface for a changed callee.
    return [
        (r["address"].lower(), r["name"])
        for r in table(ROOT / "src/modern/warlords2-classic/name-map.tsv")
        if r["edition"] == edition
    ]


def segment_map(A, B, shapes):
    # Require agreement from exact skeletons, supplement with their ordered call sites.
    counts = Counter((A.coord[a][0], B.coord[b][0]) for a, b in shapes.items() if A.bodies[a].size >= 8)
    counts.update(
        (A.coord[a][0], B.coord[b][0])
        for a, b in votes(A, B, shapes, "code")
        if a in A.coord and b in B.coord
    )
    segs = consistent(counts)
    # Adjacent segments not reached by the graph may be located by identical layout
    # between already identified neighbours (including small library segments).
    aa, bb = list(A.ranges), list(B.ranges)
    fixed = [(aa.index(x), bb.index(y)) for x, y in sorted(segs.items())]
    for (i, j), (u, v) in itertools.pairwise(fixed):
        if u - i != v - j or u - i < 2:
            continue
        for x, y in zip(aa[i + 1 : u], bb[j + 1 : v]):
            if x not in segs and y not in segs.values() and A.ranges[x][3] == B.ranges[y][3]:
                segs[x] = y
    return segs


class Correspondence:
    def __init__(self, A, B, seeds):
        self.A, self.B = A, B
        self.seeds = seeds
        self.known = unique(named(A.ed), named(B.ed))
        self.mapping, self.reverse = {}, {}
        self.add(self.seeds)
        self.add(self.known)
        sig = lambda e: [(a, f.signature) for a, f in e.bodies.items()]
        shapes = unique(sig(A), sig(B))
        self.segs = segment_map(A, B, shapes)
        self.add({a: b for a, b in shapes.items() if self.compatible(a, b) and A.bodies[a].size >= 5})
        self.grow()

        # Disambiguate repeated bodies by mapped code segment and exact relative
        # entry position within an unchanged layout.
        def position(e, base):
            for a, f in e.bodies.items():
                s, ip = e.coord.get(a, location(a))
                lo, hi, _, _ = e.ranges[s]
                yield a, (self.segs.get(s) if base else s, hi - lo, ip - lo, f.signature)

        self.add(unique(position(A, True), position(B, False)))
        self.grow()
        # Resolve runs of duplicate bodies only when the two neighbouring
        # correspondences pin the same interval and every signature agrees.
        for s, t in sorted(self.segs.items()):
            L = sorted(a for a in A.entries if A.coord[a][0] == s)
            R = sorted(b for b in B.entries if B.coord[b][0] == t)
            cuts = [(i, R.index(self.mapping[a])) for i, a in enumerate(L) if self.mapping.get(a) in R]
            if any(j >= w for (_, j), (_, w) in itertools.pairwise(cuts)):
                continue
            for (i, j), (u, w) in itertools.pairwise(cuts):
                if u - i != w - j or u - i <= 1:
                    continue
                between = dict(zip(L[i + 1 : u], R[j + 1 : w]))
                if all(
                    a in A.bodies and b in B.bodies and same(A.bodies[a], B.bodies[b])
                    for a, b in between.items()
                ):
                    self.add(between)
        self.grow()
        self.pairs = self.equal()

    def compatible(self, a, b):
        s = self.A.coord.get(a, location(a))[0]
        t = self.B.coord.get(b, location(b))[0]
        return self.segs.get(s) == t

    def add(self, pairs):
        for a, b in sorted(pairs.items()):
            if a not in self.mapping and b not in self.reverse:
                self.mapping[a], self.reverse[b] = b, a

    def equal(self):
        x, y = self.A.bodies, self.B.bodies
        return {a: b for a, b in self.mapping.items() if a in x and b in y and same(x[a], y[b])}

    def grow(self):
        A, B = self.A, self.B
        while True:
            n = len(self.mapping)
            p = self.equal()
            refs = votes(A, B, p, "code") + votes(A, B, p, "ptr")
            self.add(
                {
                    a: b
                    for a, b in consistent(refs).items()
                    if self.compatible(a, b) and a in A.coord and b in B.coord
                }
            )

            def links(e, left):
                for a, f in e.bodies.items():
                    dest = f.values("code")
                    if not dest or not all(k in (self.mapping if left else self.reverse) for k in dest):
                        continue
                    yield a, (f.signature, tuple(self.mapping[k] for k in dest) if left else dest)

            self.add(
                {a: b for a, b in unique(links(A, True), links(B, False)).items() if self.compatible(a, b)}
            )
            if n == len(self.mapping):
                return


def corroborated(A, B, x, y, ds):
    """A changed imm16 is not presumed to be a pointer."""
    if not (x < A.dslen and y < B.dslen):
        return None
    if ds.get(x) == y:
        return "direct"
    if x in ds or y in ds.values():
        return None
    # Identical initialized contents, with nontrivial context, at the two addresses.
    u, v = A.data[x : x + 12], B.data[y : y + 12]
    if len(u) == 12 and u == v and len(set(u)) >= 4 and u[0] != 0:
        return "data"
    if A.data[x - 6 : x + 6] == B.data[y - 6 : y + 6] and len(set(A.data[x - 6 : x + 6])) >= 4:
        return "context"
    # Interpolate only within a run of independently observed DS operands.
    lower = max((a for a in ds if a < x), default=None)
    upper = min((a for a in ds if a > x), default=None)
    if lower is not None and upper is not None and ds[lower] - lower == ds[upper] - upper == y - x:
        return "bracket"
    return None


class Verified:
    def __init__(self, c):
        self.c = c
        A, B, p = c.A, c.B, c.pairs
        seg = votes(A, B, p, "seg")
        seg[A.ds, B.ds] += 1
        self.seg = consistent(seg)
        self.ds = consistent(votes(A, B, p, "ds"))
        self.imm = {(x, y): corroborated(A, B, x, y, self.ds) for x, y in votes(A, B, p, "imm") if x != y}
        for (x, y), why in self.imm.items():
            if (
                why
                or x in self.ds
                or y in self.ds.values()
                or min(x, y) < 0x200
                or x >= A.dslen
                or y >= B.dslen
            ):
                continue
            if any(abs(a - x) <= 0x180 and b - a == y - x for a, b in self.ds.items()):
                self.imm[x, y] = "neighbour"
        # Recognize explicit far data pointers and near CRT callbacks.
        self.near = {}
        for a, b in p.items():
            f, g = A.bodies[a], B.bodies[b]
            j = 0
            for i, (_, raw, kinds) in enumerate(f.tokens):
                for kind in kinds:
                    x, y = f.ops[j][1], g.ops[j][1]
                    j += 1
                    if kind != "imm" or x == y or self.imm[x, y]:
                        continue
                    prev = f.tokens[i - 1][1] if i else b""
                    nxt = f.tokens[i + 1][1] if i + 1 < f.count else b""
                    if (
                        x < A.dslen
                        and y < B.dslen
                        and (
                            (prev == b"\x1e" and raw[0] == 0x68)
                            or (prev == b"\x8c\xda" and raw[0] == 0xB8)
                            or (
                                raw[0] == 5
                                and nxt == b"\x1e"
                                and i + 2 < f.count
                                and f.tokens[i + 2][1] == b"\x50"
                            )
                        )
                    ):
                        self.imm[x, y] = "DS pointer"
                    elif raw[0] == 0xB8 and nxt == b"\x50":
                        u, w = addr(A.coord[a][0], x), addr(B.coord[b][0], y)
                        if c.mapping.get(u) == w:
                            self.near[a, j - 1] = (u, w)
        self.data = consistent(list(self.ds.items()) + [k for k, v in self.imm.items() if v])
        self.reject = {}
        self.local = {}
        for a, b in p.items():
            reason = self.check(a, b)
            if reason:
                self.reject[a] = reason
            else:
                self.local[a] = b
        # Greatest fixed point. Differing implementations can serve as independently
        # identified interfaces only via a unique shared compiled name (W1 rule).
        self.closed = self.local.copy()
        while True:
            drop = [
                a
                for a in self.closed
                if any(self.closed.get(x) != y and c.known.get(x) != y for x, y in self.targets(a))
            ]
            if not drop:
                drop = self.unsupported()
            if not drop:
                break
            for a in drop:
                del self.closed[a]
        self.audit()

    def offsets(self, a):
        A, B = self.c.A, self.c.B
        for j, ((k, x), (_, y)) in enumerate(
            zip(A.bodies[a].ops, B.bodies[self.c.mapping[a]].ops, strict=True)
        ):
            if k == "ds" or (k == "imm" and x != y and (a, j) not in self.near):
                yield x, y, "memory" if k == "ds" else self.imm[x, y]

    def unsupported(self):
        # A shifted address in the strict set needs support outside its own
        # function, or matching initialized contents at the proposed location.
        support = defaultdict(set)
        for a in self.closed:
            for x, y, _ in self.offsets(a):
                support[x].add(a)
        keys = sorted(support)
        deltas = {x: self.data[x] - x for x in keys}
        drop = []
        for a in self.closed:
            for x, y, why in self.offsets(a):
                if x == y or support[x] - {a} or why in ("data", "context"):
                    continue
                if any(abs(z - x) <= 0x180 and deltas[z] == y - x and support[z] - {a} for z in keys):
                    continue
                lo = next((z for z in reversed(keys) if z < x and support[z] - {a}), None)
                hi = next((z for z in keys if z > x and support[z] - {a}), None)
                if lo is not None and hi is not None and deltas[lo] == deltas[hi] == y - x:
                    continue
                if corroborated(self.c.A, self.c.B, x, y, {}) not in ("data", "context"):
                    drop.append(a)
                    break
        return drop

    def targets(self, a):
        c = self.c
        f, g = c.A.bodies[a], c.B.bodies[c.mapping[a]]
        for j, ((k, x), (_, y)) in enumerate(zip(f.ops, g.ops, strict=True)):
            if k in ("code", "ptr"):
                yield x, y
            elif (a, j) in self.near:
                yield self.near[a, j]

    def check(self, a, b):
        c = self.c
        f, g = c.A.bodies[a], c.B.bodies[b]
        if not same(f, g):
            return "shape"
        for j, ((k, x), (q, y)) in enumerate(zip(f.ops, g.ops, strict=True)):
            if k != q:
                return "operand kind"
            if k in ("code", "ptr") and c.mapping.get(x) != y:
                return "target"
            if k == "table" and x != y:
                return "switch base"
            if k == "seg" and self.seg.get(x) != y:
                return "relocation"
            if k == "ds" and self.data.get(x) != y:
                return "DGROUP"
            if (
                k == "imm"
                and x != y
                and (a, j) not in self.near
                and (not self.imm.get((x, y)) or self.data.get(x) != y)
            ):
                return "unverified literal"
        return ""

    def audit(self):
        c = self.c
        if len(set(c.mapping.values())) != len(c.mapping):
            raise ValueError("Function collision")
        for a, b in c.seeds.items():
            if self.closed.get(a) != b:
                raise ValueError(("Missing or contradictory anchor", c.B.ed, a, b, self.reject.get(a)))
        for kind, mp in [("seg", self.seg), ("ds", self.data), ("code", c.mapping), ("ptr", c.mapping)]:
            if len(mp) != len(set(mp.values())):
                raise ValueError("Noninjective " + kind)
            for x, y in votes(c.A, c.B, self.local, kind):
                if mp.get(x) != y:
                    raise ValueError((kind, x, y))
        for a in self.closed:
            for x, y in self.targets(a):
                if self.closed.get(x) != y and c.known.get(x) != y:
                    raise ValueError(("Open edge", a, x, y))
        for a, b in self.local.items():
            if self.check(a, b):
                raise ValueError((a, b, "verification failed"))

    def indexed(self, mp):
        return {a: b for a, b in mp.items() if a in self.c.A.entries and b in self.c.B.entries}
