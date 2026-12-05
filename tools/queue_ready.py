"""Readiness for make_rebuild_queue.py: a row is ready when the checker can run every callee for it.

A callee counts as built when
  * it has C (block form, checked by its spec row; or turn-model C, which a block-form caller reaches as the
    original code through W2C_CALLEE, see src/modern/warlords2-classic/block_hooks.h), or
  * it is a memory-manager call tools/check_hooks.py models (MODELED), or
  * it is any other "replaced natively" runtime routine that runs in the checker: no DOS or BIOS interrupt in it
    or in the runtime routines it calls (FPU-emulator interrupts 34h-3Dh are handled), and not in a DOS-service
    segment (file I/O, vectors, video, overlay manager).
Everything else blocks the row: a callee with no C yet (open, set aside or front-end), a runtime routine that
needs DOS, an unmodelled memory-manager routine, or a call site whose target is unresolved. The queue's
blocked_by column names them; leaf is yes and unbuilt_callees 0 exactly when nothing blocks.

Rows set aside in round 2 (2026-12-04) because of the memory manager or turn-model callees went back to open
when check_hooks.py arrived (REOPENED); their notes keep why they were set aside.
"""
import re
from collections import defaultdict

MODELED = {'1d28:011f': 'mem_alloc', '1d28:048e': 'mem_free', '1d28:069a': 'mem_lock', '1d28:07a9': 'mem_unlock'}
DOS_SEGS = {'170b', '1e8f', '1ea3', '2553', '25de'}
REOPEN_NOTE = ('reopened 2026-12-04: the checker now models the memory manager and runs turn-model callees as '
               'the original code (tools/check_hooks.py)')
REOPENED = {'1555:1b0a', '513d:1c1d', '558d:0000', '57ea:1581', '5db9:05b9', '5db9:063d', '5db9:0c83',
            '5e97:038d', '623c:1851', '67cc:2065', '6f8c:076d', '6f8c:07d3', '7087:11e2'}


def dos_interrupts(f):
    return {s for s in f['swi'] if not 0x34 <= int(s, 16) <= 0x3d}


def needs_dos(info, callees, skip):
    """Runtime (skip) routines that reach a DOS or BIOS interrupt through runtime routines only."""
    direct = {e for e, f in info.items() if f['status'] == skip and (dos_interrupts(f) or f['seg'] in DOS_SEGS)}
    callers = defaultdict(set)
    for e, cs in callees.items():
        for c in cs:
            callers[c].add(e)
    out, todo = set(direct), list(direct)
    while todo:
        for caller in callers[todo.pop()]:
            if caller not in out and caller in info and info[caller]['status'] == skip:
                out.add(caller)
                todo.append(caller)
    return out


def blockers(entry, callees, info, rebuilt, skip, dos):
    """Sorted labels of what keeps the checker from running entry's callees."""
    out, unresolved = set(), 0
    for c in callees.get(entry, []):
        if not c:
            unresolved += 1
            continue
        if c in rebuilt or c in MODELED:
            continue
        f = info.get(c)
        if f is not None and f['status'] == skip and not c.startswith('1d28:') and c not in dos:
            continue
        label = (f['label'] if f else '') or c
        out.add(label if c.replace(':', '_') in label else f'{label}@{c}')
    return sorted(out) + ([f'unresolved call x{unresolved}'] if unresolved else [])


def reopen(entry, row, aside):
    """The previous queue row's (status, notes) after this change, or None to classify it afresh."""
    # One-shot: a row set aside again in a later round stays set aside.
    later = row['notes'].startswith('set aside in round') and not row['notes'].startswith('set aside in round 2')
    if row['status'] == aside and entry in REOPENED and REOPEN_NOTE not in row['notes'] and not later:
        return 'open', row['notes'] + '; ' + REOPEN_NOTE
    if row['status'] == 'open' and REOPEN_NOTE in row['notes']:
        return 'open', row['notes']
    return None


def top_blockers(rows, n=5):
    count = defaultdict(int)
    for r in rows:
        for b in r:
            count[re.sub(r' x\d+$', '', b)] += 1
    return sorted(count.items(), key=lambda kv: -kv[1])[:n]
