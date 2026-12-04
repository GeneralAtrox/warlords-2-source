"""Global-data writes of every Classic 1.02 function, and the groups they form (used by make_rebuild_queue.py).

The code of each function (file offset and size from the analysis export) is decoded with Capstone and every
memory operand with a data-segment address is recorded:
  * absolute  ds:[disp]                       an exact scalar or table start, interval [disp, disp+width)
  * indexed   ds:[bx/si/di + disp], disp>=0x60  a table or record array, interval [disp, disp+0x40) so that
              different fields of one record array overlap (in the default data segment smaller displacements are
              fields reached through a pointer, not globals)
  * es:[...]  a write through a far pointer: attributed to the global the function loaded the pointer from
              (les/lds ds:[disp]); with no such load it is a caller-supplied buffer and is ignored
Stack, code and fs/gs accesses are ignored. Writes through a pointer argument to a global cannot be seen.
Two functions that write overlapping intervals are in the same group. A written region with more than
HUB writer functions is shared state (random seed, current side, map arrays): it does not force a group and
is listed in the row's writes_shared column instead.
"""
import csv
import os
from collections import defaultdict

from capstone import Cs, CS_ARCH_X86, CS_MODE_16, CS_AC_WRITE
from capstone.x86_const import (X86_OP_MEM, X86_OP_REG, X86_OP_IMM, X86_REG_BP, X86_REG_SP, X86_REG_ES,
                                X86_REG_DS, X86_REG_SS, X86_REG_CS, X86_REG_FS, X86_REG_GS)

HUB = 6
INDEXED_WINDOW = 0x40
INDEXED_MIN_DISP = 0x60


def analyse(image, offset, size):
    """Return (writes, far_globals): writes is a set of (kind, lo, hi), far_globals a set of displacements.

    kind is 'ds' for the default data segment, 's0168' for a segment set by `mov es/ds, imm` (the code
    loads an immediate into ax first), 'far' for a write through a pointer loaded from a global."""
    dec = Cs(CS_ARCH_X86, CS_MODE_16)
    dec.detail = True
    dec.skipdata = True
    writes, far, es_far = set(), set(), False
    consts, seg = {}, {X86_REG_ES: None, X86_REG_DS: 'ds'}
    pending = []   # es writes through a far pointer, resolved at the end (the les may follow in code order)
    for ins in dec.disasm(image[offset:offset + size], 0):
        if ins.id == 0 or not hasattr(ins, 'operands'):
            continue
        ops = ins.operands
        if ins.mnemonic == 'mov' and len(ops) == 2 and ops[0].type == X86_OP_REG:
            reg = ops[0].reg
            if reg in seg:
                known = consts.get(ops[1].reg) if ops[1].type == X86_OP_REG else None
                seg[reg] = 's%04x' % known if known is not None else None
            elif ops[1].type == X86_OP_IMM:
                consts[reg] = ops[1].imm & 0xffff
            else:
                consts.pop(reg, None)
        elif ins.mnemonic == 'pop' and ops and ops[0].type == X86_OP_REG and ops[0].reg == X86_REG_DS:
            seg[X86_REG_DS] = 'ds'
        elif ins.mnemonic in ('les', 'lds') and ops[1].type == X86_OP_MEM:
            m = ops[1].mem
            if m.base == 0 and m.index == 0 and m.segment in (0, X86_REG_DS):
                far.add(m.disp & 0xffff)
            seg[X86_REG_ES if ins.mnemonic == 'les' else X86_REG_DS] = 'far'
        elif ops and ops[0].type == X86_OP_REG and ops[0].access & CS_AC_WRITE:
            consts.pop(ops[0].reg, None)
        for op in ops:
            if op.type != X86_OP_MEM or ins.mnemonic == 'lea' or not op.access & CS_AC_WRITE:
                continue
            m = op.mem
            if m.base in (X86_REG_BP, X86_REG_SP) or m.segment in (X86_REG_SS, X86_REG_CS, X86_REG_FS, X86_REG_GS):
                continue
            kind = seg[m.segment if m.segment in seg else X86_REG_DS]
            if kind == 'far':
                es_far = True
                continue
            disp = m.disp & 0xffff
            if kind is None:
                continue      # a caller-supplied buffer
            if m.base == 0 and m.index == 0:
                writes.add((kind, disp, disp + max(op.size, 1)))
            elif kind != 'ds' or disp >= INDEXED_MIN_DISP:
                writes.add((kind, disp, disp + INDEXED_WINDOW))
    if es_far:
        writes.update(('far', d, d + 4) for d in far)
    return writes, far


def groups(writes_by_entry, order, prefix='G'):
    """Group ids by shared written regions. Returns ({entry: group id}, {entry: [shared regions]}, stats)."""
    # Merge overlapping intervals into regions with a sweep per kind.
    region_of = {}
    for kind in sorted({w[0] for ws in writes_by_entry.values() for w in ws}):
        items = sorted({w for ws in writes_by_entry.values() for w in ws if w[0] == kind}, key=lambda w: (w[1], w[2]))
        lo = hi = None
        members = []
        for w in items + [None]:
            if w is not None and hi is not None and w[1] < hi:
                hi = max(hi, w[2])
                members.append(w)
                continue
            for x in members:
                region_of[x] = (kind, lo, hi)
            if w is not None:
                lo, hi, members = w[1], w[2], [w]
    writers = defaultdict(set)
    for e, ws in writes_by_entry.items():
        for w in ws:
            writers[region_of[w]].add(e)
    hubs = {r for r, es in writers.items() if len(es) > HUB}
    parent = {e: e for e in order}

    def find(x):
        while parent[x] != x:
            parent[x] = parent[parent[x]]
            x = parent[x]
        return x
    for r, es in writers.items():
        if r in hubs:
            continue
        es = sorted(es)
        for e in es[1:]:
            parent[find(e)] = find(es[0])
    ids, count = {}, 0
    for e in order:
        root = find(e)
        if root not in ids:
            count += 1
            ids[root] = '%s%03d' % (prefix, count)
    shared = {e: sorted({region_label(region_of[w]) for w in writes_by_entry.get(e, ()) if region_of[w] in hubs})
              for e in order}
    size = defaultdict(int)
    for e in order:
        size[ids[find(e)]] += 1
    return {e: ids[find(e)] for e in order}, shared, dict(size), len(hubs)


def region_label(r):
    return ('far@0x%04x' % r[1]) if r[0] == 'far' else ('%s:0x%04x+%d' % (r[0], r[1], r[2] - r[1]))


def write_footprints(w2, edition_dir, image_path, entries):
    """For each entry in the 1.02 function index: (writes, far_globals)."""
    image = open(image_path, 'rb').read()
    rows = {}
    with open(os.path.join(w2, 'decompilation', edition_dir, 'functions.tsv'), encoding='utf-8', newline='') as f:
        for r in csv.DictReader(f, delimiter='\t'):
            rows[r['address']] = r
    out = {}
    for e in entries:
        r = rows.get(e)
        out[e] = analyse(image, int(r['original_file_offset'], 16), int(r['body_bytes'])) if r else (set(), set())
    return out
