"""Write research/rebuild-queue.tsv: every Classic 1.02 function not yet rebuilt, classified and ordered.

Run: py -3.12 -I tools/make_rebuild_queue.py [--candidates PATH]

Area/status are decided from evidence, in this order:
  1. skip     (replaced natively): segment 1000 runtime, donor/linked-donor symbol match, DOS/BIOS/EMS/video
              wrapper segments, any non-mouse INT wrapper outside the UI segments.
  2. reserved (front end): FRONTEND.md addresses, UI/sound segments, UI-ish labels, and any function that
              calls one of those (one level only), and any row already triaged in
              research/fe-classification.tsv (so rebuilding a routine never moves its callers).
  3. open     everything else.
Every front-end row of step 2 is then decided by research/fe-classification.tsv (DECOMPILE_RULES 4.3): skip driver
or skip runtime become "replaced natively" rows naming their native replacement, open rows stay open with area
front-end/UI (or sound) and sort after the set-aside rows. No row may stay reserved: an unclassified one stops the run.
A leaf (ready row) has nothing in blocked_by: every callee is one the checker can run for it, as
tools/queue_ready.py defines; an unresolved (blank) callee site is never a leaf.
Set-aside rows (status "set aside", a rebuild agent could not express or check them; the notes say why) are
kept the same way and come after the open rows.
Done rows (status done, hand-written notes) are read back from the existing queue and kept; a row whose
function has since been compiled is marked done too. Columns entry_1.02a / entry_1.11 give the matched entry in
the other editions (classic-edition-matches.tsv); the run also writes research/rebuilt-names.tsv, which names
every done function at those entries so that tools/verify_maps.py --write records them in functions.tsv for
check_function.py. `group` joins functions that write the same global data (tools/queue_groups.py explains
how); writes_shared lists written regions too widely shared to group on; far_globals lists far-pointer
globals the function loads. A label that Ghidra named from another image address becomes FUN_<entry>.
After a change run this script, then tools/verify_maps.py --write, then this script again.
The pilot list is hand-picked (PILOTS below) after reading each decompile; --candidates dumps the
auto-filtered candidates with their decompiled bodies for that review.
"""
import csv, os, re, sys
from collections import defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from queue_extra import (FAMILY, REBUILT_AS, edition_entries, entry_label, previous_queue, rebuilt_names,
                         write_rebuilt_names)
from queue_groups import groups, write_footprints
from queue_ready import blockers, needs_dos, reopen, top_blockers

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RES = os.path.join(ROOT, 'research')
W2 = os.environ.get('W2_RESEARCH', r'D:\Warlords 3 Darklords Rising Source\ResearchFiles\Warlords 2')
GHIDRA_C = os.path.join(W2, 'decompilation', 'classic-1.02', 'functions')
LABELS = os.path.join(W2, 'references', 'jstrand-classic', 'tools', 'ghidra', 'war2_labels.txt')
AUTO_LABELS = os.path.join(os.path.dirname(LABELS), 'war2_auto_labels.txt')
EDITION = '1.02'
SKIP = 'replaced natively \u2014 skip'
RESERVED = 'front-end \u2014 reserved'
OPEN = 'open'
ADDR = re.compile(r'\b([0-9a-f]{4}):([0-9a-f]{4})\b')

# Segments whose unbuilt functions are all DOS/runtime services (Ghidra segment numbers).
SKIP_SEGS = {
    '1000': 'Borland runtime / SSG asm helpers / sound-driver wrappers (resident segment 1000)',
    '170b': 'game file I/O wrapper (INT 21h)',
    '1d28': 'memory handle manager (alloc/lock, EMS/DOS)',
    '1e8f': 'DOS vector / timer wrapper',
    '1ea3': 'memory and video detection (INT 12h/10h, VGA ports)',
    '2553': 'BIOS/VGA wrapper',
    '25de': 'overlay manager (EMS/XMS)',
    '297c': 'Borland runtime',
    '2704': 'Borland floating-point emulation library',
}
# Segments that are UI, drawing, input, sound or start-up code.
UI_SEGS = set('''152a 1709 1719 1726 1771 177b 17be 18a9 1997 1a0a 1a4c 1c8c 1e68 1ec0 1ecc 1f00 2012 2133
216d 21b5 21e2 229d 22bf 2372 24b0 24d0 251d 255e 545c 54bd 54e0 54f6 5c52 64d2 6a35 6c1b 6d51 6ef3 7204
740d 7721 78a8 796c 79de 79fa 7ae8 7b20 7b4c 7bab 7dda 7ecb 7f77 8065 834b 8611 8961 89e0 8cc6'''.split())
SOUND_SEGS = {'255e', '7dda'}
SOUND_RE = re.compile(r'sound|music|midi|midpak|digpak|sample|advisor_(speak|subtitles)|xmi|speech|audio|massage|chime|_ding|chord', re.I)
UI_RE = re.compile(r'(^|_)(ui|tutorial|dialog|menu|mouse|font|draw|blit|palette|screen|button|cursor|click|redraw|'
                   r'panel|scroll|window|msgbox|show|display|picture|pck|progress|keyboard|key)(_|$)|^auto_(ui|tutorial)|'
                   r'blit|CopyPicture|copyPicture|MapCell', re.I)
SWI_OK_FOR_UI = {'0x33'}
# 7ecb is the string/keyboard/misc library (reserved as a whole) except three plain DOS service wrappers.
SKIP_OVERRIDE = {
    '7ecb:0375': 'file-exists wrapper (open/close)',
    '7ecb:0a1b': 'heap setup (mem_alloc of 150000 bytes)',
    '7ecb:0a7c': 'DOS clock read (gettime)',
}

# Memory-handle lock and unlock wrappers outside segment 1d28 (DECOMPILE_RULES 4.3, skip runtime). The native game
# keeps every table in plain memory: a lock is the block's own pointer and an unlock does nothing.
RUNTIME_STUBS = {
    '1555:1b0a': 'skip runtime: path handle lock (ds:0x3f86 into 0x3f7a after first-use path_init); '
                 'replaced by w2c_setMoveMemory plain blocks in path_cache.c',
    '1555:1b2e': 'skip runtime: path handle unlock (mem_unlock of ds:0x3f86); replaced by plain memory in path_cache.c',
    '5db9:05b9': 'skip runtime: computer side block unlock (handles at ds:0x40ca); replaced by W2cComputer in computer.c',
    '5db9:063d': 'skip runtime: computer shared block unlock (ds:0x40c6); replaced by W2cComputer in computer.c',
    '7087:11e2': 'skip runtime: army type handle unlock (ds:0xe88); replaced by the unit records table of game_files.c',
    '6f8c:076d': 'skip runtime: record buffer allocate and lock (ds:0xe4c into ds:0x4464); replaced by plain memory',
    '6f8c:07d3': 'skip runtime: record buffer unlock (ds:0xe4c); replaced by plain memory',
    '6f8c:07e5': 'skip runtime: record buffer lock returning its last byte; replaced by plain memory',
}


ASIDE = 'set aside'
FE_CLASS = 'fe-classification.tsv'

def tsv(name):
    with open(os.path.join(RES, name), encoding='utf-8', newline='') as f:
        return list(csv.DictReader(f, delimiter='\t'))


def ghidra_addr(seg, off):
    return '%04x:%s' % (int(seg, 16) + 0x1000, off)


def read_labels(path):
    labels, protos, sections, section = {}, {}, {}, ''
    if not os.path.exists(path):
        return labels, protos, sections
    for line in open(path, encoding='utf-8', errors='replace'):
        line = line.rstrip('\n')
        if line.startswith('#'):
            if line.startswith('# --') or re.match(r'# [A-Z]', line):
                section = line[1:].strip()
            continue
        m = re.match(r'([0-9a-f]{4}):([0-9a-f]{4})\s+func\s+(\S+)\s*(?:#[^|]*)?(?:\|\s*(.*))?$', line)
        if m:
            a = ghidra_addr(m[1], m[2])
            labels[a] = m[3]
            sections[a] = section
            if m[4]:
                protos[a] = m[4].strip()
    return labels, protos, sections


def frontend_addrs():
    out = set()
    for doc in ('FRONTEND.md',):
        text = open(os.path.join(ROOT, 'docs', doc), encoding='utf-8').read()
        for m in re.finditer(r'\b([0-9a-f]{4}):([0-9a-f]{4})((?:/[0-9a-f]{4})*)', text):
            out.add('%s:%s' % (m[1], m[2]))
            for extra in filter(None, m[3].split('/')):
                out.add('%s:%s' % (m[1], extra))
    return out


def clean_code(text):
    lines = [l.rstrip() for l in text.split('\n') if l.strip()]
    return '\n'.join(lines)


# Pilot list in rank order: entry -> check hint. Scenario-image offsets (seg 3c04) have no prefix, as in the
# 0x157d city-record convention; (DGROUP) marks DAT_4125_ offsets; "map" arrays are the separate tile arrays.
PILOTS = {
    '4c49:0fed': 'args: x1,y1,x2,y2 int(-20..200); globals: none; returns max(abs(x1-x2), abs(y1-y2)) (Chebyshev distance)',
    '4c49:1016': 'args: x int(-2..115), y int(-2..160) with 0, 0x6f, 0x9b over-sampled; globals: none; returns 3/0/1/2 for the left/top/right/bottom map edge else 0xffff',
    '1b62:0024': 'args: type int(0..20) with 15 over-sampled; globals: none; returns an army-type record offset (0x60b + 0x1d*type, 0x6f3 for 15)',
    '623c:0d88': 'args: lim_x,lim_y int(-5..160); buffers: two int16 cells x,y seeded -5..160; increments each cell by 1 while below its limit; globals: none',
    '4bed:0470': 'args: none; buffers: two int16 cells x,y seeded -50..250; clamps x to 0..0x6f and y to 0..0x9b in place; globals: none',
    '1b62:0906': 'args: buffer 8 bytes (two words then a signed byte at +5), seed words 0 about half the time; returns 0xff if both words are 0 else the sign-extended byte at +5; globals: none',
    '5db9:09ab': 'args: none; globals: 0x0110:2 (current side 0..7) read, 0xd0:16 (8 side-type words, 1 = computer) read, 0x0836:2 (DGROUP flag) read; returns 0/1',
    '6087:0600': 'args: site int(-1..40); globals: 0x080f:2 (site count 0..30) read, 0x0829:930 (site records, 0x1f bytes, byte +0 type, 1 counts) read; returns count of type-1 sites below site (max 4) or -1',
    '5db9:0481': 'args: flag int(-2..2); globals: 0x0137:16 (8 words, any zero/nonzero mix) read, 0xd0:16 (8 side-type words) read/written; writes (flag != 0) at the highest index whose 0x137 word is nonzero',
    '1550:002e': 'args: src buffer and dst buffer (byte buffers sized count*(5+stride)), count int(1..8), unused int, src_stride,dst_stride int(0..6); copies count 5-byte records (2 words + 1 byte); return value is stray AX, compare the dst buffer only; globals: none',
    '623c:1626': 'args: x int(0..111), y int(0..155); buffers: three int16 outputs (zeroed then counted); globals: 0x0181:2 (army count 0..60) read, 0x8880:1320 (army records 0x16 bytes: x +0, y +2, type +4, strength +8) read; seed some records onto (x,y)',
    '1b62:0044': 'args: off int, seg int (0x2e1d or other); pointer-pair argument for an army record; globals: 0x0181:2 (army count 0..60) read; returns the index k whose record address 0x8880 + 0x16*k equals off (seg 0x2e1d), else 0; in C this is an army-record pointer compare',
    '1b62:064c': 'args: x int(0..111), y int(0..155), type int(0..30 or 100); globals: 0x0181:2 (army count 0..60) read, 0x8880:1320 (army records: x +0, y +2, type byte +4) read; returns 1 for the first army on (x,y) that has the given type (100 = any) or whose type is not 5/8/9, else 0',
    '1b62:0928': 'args: buffer int16[8] of army indices (valid 0..59 first, 0xffff trailing); globals: 0x8880:1320 (army records, type byte +4) read; sorts the buffer in place, descending by army type byte',
    '1b62:024e': 'args: buffer int16[2] x,y; globals: 0x0181:2 (army count 0..60) read, 0x8880:1320 (army x/y words) read, map flag bytes y*0xe0+x*2+1 (map terrain-word array 156 rows x 224 bytes) written (&= 0xef) when no army is on the tile; returns the lowest matching army record offset or 0',
    '5132:006b': 'args: none; globals: 0x0185:142 (8 side records, 0x14 stride, one word each) written, 0x3d84:4 rand seed and 0x2678:1 dice_seeded (DGROUP) read/written via the rebuilt dice(); seed both identically in the oracle',
    '513d:1104': 'args: city int(0..99); globals: 0x157d:6500 (city records, 65 bytes each, byte +0x15 compared with 0x0f) read, 0x02d6,0x02d8,0x02da,0x02de:2 each (DGROUP option words) read, 0x3d84:4 rand seed (DGROUP) via rebuilt dice(); returns 0..9',
    '7563:1a9b': 'args: none; globals: 0x0668:168 (28 records of 6 bytes, byte +0 nonzero = available; data seg 451b, a static table not a pointer) read, 0x3d84:4 rand seed (DGROUP) via rebuilt dice(); returns an available index (0x19 if none)',
    '1a8b:0b9a': 'args: x int(0..111), y int(0..155), buffer int16[9] output, unused int; globals: 0x2b26:38 (DGROUP direction delta words, y table then x table) read, 0x0710:256 (DGROUP terrain-type table) read, map flag bytes y*0x70+x (112 x 156) and map terrain bytes y*0xe0+x*2 (156 rows x 224) read; returns 1',
    '513d:09b3': 'args: buffer int16[2] x,y (0..110, 0..154), type int(0..11); globals: map words y*0xe0+x*2 (156 rows x 224 bytes), a 2x2 block of tile words written (terrain byte 0x62+2*type, or 0x80+2*(type-6) for type 6+, then +1, +0x10, +0x11; flag bytes zeroed); compare the whole map array after',
    '513d:05e3': 'args: none; globals: map terrain bytes y*0xe0+x*2 (156 rows x 224 bytes, seed some 0x60 tiles) read, 0x157b:2 (city count) and 0x157d:6500 (city records: x +0, y +2, byte +0x14 random, byte +0x15 = 0x0f) written, 0x3d84:4 rand seed (DGROUP) via rebuilt dice()',
    '57ea:1c9d': 'args: army int(0..59), x int(0..111), y int(0..155); buffers: three int16 (state seeded 0 or 2, then x and y outputs); globals: 0x8880:1320 (army records, flag word +0xc bit 0x1000) read, map flag bytes y*0x70+x (112 x 156, bit 0x20) read',
    '6087:056d': 'args: x int(0..111), y int(0..155); buffer int16 output; calls the rebuilt site_at; globals: 0x0710:256 (DGROUP terrain-type table) read, 0x0829:930 (site records, 0x1f bytes, byte +0 type) read, map terrain bytes y*0xe0+x*2 and flag bytes y*0x70+x (+bit 0x40) read; returns site index or -1',
    '6087:1736': 'args: record int(0..30); calls the rebuilt visibleNearArmy and city_at; globals: 0xcff:930 (records 0x1d bytes: flag byte +0 == 1, x word +3, y word +5) read, 0x0110:2 (current side) read, 0x157d:6500 (city records, owner byte +0x15) read, 0x0710:256 (DGROUP terrain table) and map terrain bytes read; returns 0/1',
    '4e47:0099': 'RELAXED (global far pointer): globals: 451b:002a (far pointer, 4 bytes) to a random-map workspace block >= 0x1f56 bytes; reads words +0x1f54 and +0x1f52; returns (word1f54 <= word1f52); the checker must supply the pointed-to block',
    '5311:0a7f': 'RELAXED (global far pointer): args: x int(0..111), y int(0..155); globals: 451b:002a (far pointer) to a workspace block of 0xa560 bytes, tile bytes at +0x6120 + y*0x70 + x read; returns 1 if the tile is 4, 5 or 7',
    '4c49:117d': 'RELAXED (global far pointer): args: x int(-1..112), y int(-1..156); globals: 451b:002a (far pointer) to a workspace block of 0xa560 bytes: 8 neighbour deltas (word pairs, stride 4) at +0xbc seeded -1..1, tiles at +0x6120 + y*0x70 + x; returns 1 if any in-range neighbour tile is 7',
    '4c49:11f5': 'RELAXED (global far pointer): args: x int(-1..112), y int(-1..156), type int(0..11); globals: 451b:002a (far pointer) to a workspace block of 0xa560 bytes: 8 neighbour deltas (word pairs, stride 4) at +0xbc seeded -1..1, tiles at +0x6120 + y*0x70 + x; returns 1 if any in-range neighbour tile equals type (hand label terrain_near)',
    '4fef:0d4f': 'RELAXED (global far pointer): args: x int(-1..112), y int(-1..156); globals: 451b:002a (far pointer) to a workspace block of 0xa560 bytes: 8 neighbour deltas at +0xbc seeded -1..1, tiles at +0x6120 + y*0x70 + x; returns an 8-bit mask of neighbours that are tile 4 or off the map',
    '4fef:0dcb': 'RELAXED (global far pointer): args: x int(-1..112), y int(-1..156); globals: 451b:002a (far pointer) to a workspace block of 0xa560 bytes: 8 neighbour deltas at +0xbc seeded -1..1, tiles at +0x6120 + y*0x70 + x; returns an 8-bit mask of neighbours that are tile 6 or off the map',
}
for _e, _t in PILOTS.items():
    PILOTS[_e] = _t.replace('451b:002a (far pointer', 'data address 451b:002a, not code (far pointer')
PILOT_ORDER = list(PILOTS)


def main():
    cand_path = sys.argv[sys.argv.index('--candidates') + 1] if '--candidates' in sys.argv else None
    allfuncs = tsv('functions.tsv')
    funcs = [r for r in allfuncs if r['family'] == FAMILY and r['edition'] == EDITION]
    out_path = os.path.join(RES, 'rebuild-queue.tsv')
    # Export artifacts (research/export-artifacts.tsv) leave functions.tsv; their old queue rows go with them.
    known = {r['entry'] for r in funcs}
    prev = {e: r for e, r in previous_queue(out_path).items() if e in known}
    compiled = {r['entry']: r['compiled_name'] for r in funcs if r['compiled_name']}
    # Done rows keep their hand-written notes. A queue row whose function has since been compiled is done too.
    done = {e for e, r in prev.items() if r['status'] == 'done'} | {e for e in compiled if e in prev}
    done_names = {}
    for e in done:
        m = REBUILT_AS.search(prev[e]['notes'])
        if m or e in compiled:
            done_names[e] = m.group(1) if m else compiled[e]
    rebuilt = set(compiled) | done
    calls = [r for r in tsv('calls.tsv') if r['family'] == FAMILY and r['edition'] == EDITION]
    deluxe = {r['baseline_address'] for r in tsv('classic-deluxe-matches.tsv')}
    donor = {}
    for name in ('donor-symbols.tsv', 'linked-donor-symbols.tsv'):
        for r in tsv(name):
            if r['family'] == FAMILY and r['edition'] == EDITION:
                donor.setdefault(r['address'], r['symbol'])
    labels, protos, sections = read_labels(LABELS)
    auto_labels = read_labels(AUTO_LABELS)[0]
    fe = frontend_addrs()

    callees = defaultdict(list)   # caller -> list of callee entries ('' = unresolved site)
    callers = defaultdict(set)
    for r in calls:
        callees[r['caller_entry']].append(r['callee_entry'])
        if r['callee_entry']:
            callers[r['callee_entry']].add(r['caller_entry'])

    info = {}
    for r in funcs:
        e = r['entry']
        if e in compiled and e not in done:
            continue
        seg, off = e.split(':')
        label = r['evidence_label'] or labels.get(e) or auto_labels.get(e) or r['listing_label'] or ''
        path = os.path.join(GHIDRA_C, '%s_%s.c' % (seg, off))
        code = open(path, encoding='utf-8', errors='replace').read() if os.path.exists(path) else ''
        names = ' '.join(x for x in (r['evidence_label'], labels.get(e, ''), auto_labels.get(e, ''),
                                     r['listing_label'], sections.get(e, '')) if x)
        info[e] = dict(entry=e, seg=seg, label=label, names=names, code=code, size=int(r['indexed_bytes'] or 0),
                       swi=set(re.findall(r'swi\((0x[0-9a-f]+)\)', code)), proto=protos.get(e, ''))

    # Pass 1: skip and own-evidence reserved.
    for e, f in info.items():
        seg = f['seg']
        sound = seg in SOUND_SEGS or bool(SOUND_RE.search(f['names']))
        f['area'], f['status'], f['why'] = 'game rules', OPEN, ''
        if e in RUNTIME_STUBS:
            f['status'], f['why'], f['area'] = SKIP, RUNTIME_STUBS[e], 'DOS/runtime'
        elif e in done:
            f['status'], f['area'], f['why'] = 'done', prev[e]['area'], prev[e]['notes']
        elif e in prev and reopen(e, prev[e], ASIDE):
            (f['status'], f['why']), f['area'] = reopen(e, prev[e], ASIDE), prev[e]['area']
        elif e in prev and prev[e]['status'] == ASIDE:
            f['status'], f['area'], f['why'] = ASIDE, prev[e]['area'], prev[e]['notes']
        elif seg in SKIP_SEGS:
            f['status'], f['why'] = SKIP, SKIP_SEGS[seg]
            f['area'] = 'sound' if sound else 'DOS/runtime'
        elif e in SKIP_OVERRIDE:
            f['status'], f['why'], f['area'] = SKIP, SKIP_OVERRIDE[e], 'DOS/runtime'
        elif e in donor:
            f['status'], f['why'], f['area'] = SKIP, 'Borland/donor symbol ' + donor[e], 'DOS/runtime'
        elif f['swi'] - SWI_OK_FOR_UI and seg not in UI_SEGS and f['size'] <= 400:
            f['status'], f['why'], f['area'] = SKIP, 'DOS/BIOS interrupt wrapper (INT %s)' % ','.join(sorted(f['swi'])), 'DOS/runtime'
        else:
            why = ''
            if e in fe:
                why = 'listed in FRONTEND.md'
            elif seg in UI_SEGS:
                why = 'UI/start-up segment %s' % seg
            elif '0x33' in f['swi']:
                why = 'mouse driver (INT 33h)'
            elif UI_RE.search(f['names']):
                why = 'UI-style label'
            elif sound:
                why = 'sound/music'
            if why:
                f['status'], f['why'] = RESERVED, why
                f['area'] = 'sound' if sound else 'front-end/UI'
    # Pass 2: one level of propagation: a function calling an own-evidence reserved function is reserved.
    r0 = {e for e, f in info.items() if f['status'] == RESERVED}
    for e, f in info.items():
        if f['status'] == OPEN and any(c in r0 for c in callees.get(e, [])):
            hit = next(c for c in callees[e] if c in r0)
            f['status'], f['why'], f['area'] = RESERVED, 'calls front-end routine ' + hit, 'front-end/UI'
    # A row once triaged as front end stays front end after the routines that reserved it are rebuilt.
    triaged = {r['entry'] for r in tsv(FE_CLASS)}
    for e, f in info.items():
        if f['status'] == OPEN and e in triaged:
            f['status'], f['why'], f['area'] = RESERVED, 'triaged in ' + FE_CLASS, 'front-end/UI'

    fe_open = classify_front_end(info)
    dos = needs_dos(info, callees, SKIP)
    for e, f in info.items():
        cs = callees.get(e, [])
        unres = sum(1 for c in cs if not c)
        f['blocked'] = blockers(e, callees, info, rebuilt, SKIP, dos)
        f['unbuilt'] = len(f['blocked']) - (unres > 0) + unres
        f['leaf'] = not f['blocked']
        f['callers'] = len(callers.get(e, ()))
        f['deluxe'] = 'yes' if e in deluxe else 'no'
        f['callee_list'] = sorted({c for c in cs if c})
        f['nres'] = unres

    if cand_path:
        dump_candidates(info, rebuilt, cand_path)

    for e in PILOT_ORDER:
        if e not in done and (e not in info or info[e]['status'] != OPEN or not info[e]['leaf'] or not 20 <= info[e]['size'] <= 200):
            sys.exit('pilot %s is not an open leaf of 20-200 bytes' % e)
    pilots = [e for e in PILOT_ORDER if e in info]
    rest = [e for e in info if e not in set(pilots)]
    done_rest = sorted((e for e in rest if e in done), key=lambda e: int(prev[e]['rank']))
    rest = [e for e in rest if e not in done]
    game = [e for e in rest if e not in fe_open]
    open_leaf = sorted((e for e in game if info[e]['status'] == OPEN and info[e]['leaf']),
                       key=lambda e: (-info[e]['callers'], info[e]['size'], e))
    open_non = sorted((e for e in game if info[e]['status'] == OPEN and not info[e]['leaf']),
                      key=lambda e: (info[e]['unbuilt'], info[e]['size'], e))
    reserved = sorted(fe_open, key=lambda e: (info[e]['unbuilt'], info[e]['size'], e))
    skips = sorted((e for e in rest if info[e]['status'] == SKIP), key=lambda e: (info[e]['seg'], e))
    aside = sorted((e for e in rest if info[e]['status'] == ASIDE), key=lambda e: (info[e]['seg'], e))
    order = pilots + done_rest + open_leaf + open_non + aside + reserved + skips

    editions = edition_entries(allfuncs)
    write_rebuilt_names(RES, rebuilt_names(RES, editions, done_names))
    image = os.path.join(W2, 'references', 'local-builds', 'classic-dos-1.02', 'WARLORD2.EXE')
    foot = write_footprints(W2, 'classic-1.02', image, order)
    # Groups: rows that can be rebuilt now (game-rule open, done) and front-end/skip rows are grouped separately.
    live = [e for e in order if info[e]['status'] in (OPEN, 'done') and e not in fe_open]
    other = [e for e in order if e not in set(live)]
    group_of, shared, gsize, nhubs = groups({e: foot[e][0] for e in live}, live)
    g2, s2, size2, _ = groups({e: foot[e][0] for e in other}, other, 'R')
    group_of.update(g2), shared.update(s2), gsize.update(size2)

    cols = ['rank', 'pilot', 'edition', 'entry', 'entry_1.02a', 'entry_1.11', 'label', 'bytes', 'leaf',
            'unbuilt_callees', 'blocked_by', 'callers', 'also_in_deluxe', 'area', 'status', 'group', 'writes_shared',
            'far_globals', 'notes']
    rows = []
    for i, e in enumerate(order, 1):
        f = info[e]
        if e in done:
            notes = prev[e]['notes']
            if e in compiled and not REBUILT_AS.search(notes) and 'rebuilt as ' + compiled[e] not in notes:
                notes += ('; ' if notes else '') + 'rebuilt as ' + compiled[e]
        elif e in PILOTS:
            notes = PILOTS[e]
        else:
            notes = f['why']
            if f['proto'] and 'proto: ' not in notes:
                notes = (notes + '; ' if notes else '') + 'proto: ' + f['proto']
        label, notes = entry_label(e, f['label'], notes)
        alt = editions.get(e, {})
        rows.append([i, 'yes' if e in PILOTS else '', EDITION, e, alt.get('1.02a', ''), alt.get('1.11', ''), label,
                     f['size'], 'yes' if f['leaf'] else 'no', f['unbuilt'], ' '.join(f['blocked']), f['callers'], f['deluxe'], f['area'],
                     f['status'], group_of[e], ' '.join(shared[e]),
                     ' '.join('0x%04x' % d for d in sorted(foot[e][1])), notes])
    with open(out_path, 'w', encoding='utf-8', newline='') as fh:
        w = csv.writer(fh, delimiter='\t', lineterminator='\n')
        w.writerow(cols)
        w.writerows(rows)
    tot = lambda s: sum(1 for f in info.values() if f['status'] == s)
    print('rows', len(order), 'leaves', sum(1 for f in info.values() if f['leaf']),
          'open', tot(OPEN), 'open leaves', sum(1 for f in info.values() if f['leaf'] and f['status'] == OPEN),
          'reserved', tot(RESERVED), 'skip', tot(SKIP), 'done', len(done), 'front-end open', len(fe_open))
    lsz = [v for k, v in gsize.items() if k[0] == 'G']
    print('groups (open and done rows)', len(lsz), 'with 2+ functions', sum(1 for v in lsz if v > 1),
          'largest', max(lsz), 'shared regions', nhubs)
    nxt = [r for r in rows if r[14] == OPEN][:100]
    print('next 100 open: leaves', sum(1 for r in nxt if r[8] == 'yes'), 'with far-pointer globals',
          sum(1 for r in nxt if r[17]), 'with a group of 2+', sum(1 for r in nxt if gsize[r[15]] > 1))
    opened = [f for f in info.values() if f['status'] == OPEN]
    print('open', len(opened), 'ready', sum(1 for f in opened if f['leaf']), 'set aside', tot(ASIDE),
          'blocked by:', ', '.join(f'{b} {n}' for b, n in top_blockers(f['blocked'] for f in opened)))


def classify_front_end(info):
    """Apply fe-classification.tsv to every reserved row; returns the front-end rows left open."""
    fe = {r['entry']: r for r in tsv(FE_CLASS)}
    missing = sorted(e for e, f in info.items() if f['status'] == RESERVED and e not in fe)
    if missing:
        sys.exit('%d front-end rows have no line in research/%s (DECOMPILE_RULES 4.3): %s'
                 % (len(missing), FE_CLASS, ' '.join(missing)))
    fe_open = set()
    for e, f in info.items():
        if f['status'] != RESERVED:
            continue
        c = fe[e]
        if c['disposition'] in ('skip driver', 'skip runtime'):
            f['status'], f['area'] = SKIP, 'sound' if f['area'] == 'sound' else 'DOS/runtime'
            f['why'] = '%s (%s): replaced by %s; %s' % (c['disposition'], c['subsystem'], c['native_replacement'],
                                                       c['evidence'])
        elif c['disposition'] == OPEN:
            f['status'] = OPEN
            f['why'] = 'front end (%s), was reserved: %s; %s' % (c['subsystem'], f['why'], c['evidence'])
            fe_open.add(e)
        else:
            sys.exit('%s: unknown disposition %r in research/%s' % (e, c['disposition'], FE_CLASS))
    return fe_open


def dump_candidates(info, rebuilt, path):
    """Pilot candidates (and why others fail the auto filter) with decompiled bodies, for reading."""
    bad = re.compile(r'swi\(|\b(in|out)\(|float|double|unaff_|in_[A-Z]{2,3}\b|extraout_|\(code \*\)|__F_'
                     r'|s_[A-Za-z0-9_]+_[0-9a-f]{4}_[0-9a-f]{4}')
    n = 0
    with open(path, 'w', encoding='utf-8') as fh:
        for e, f in sorted(info.items(), key=lambda kv: (kv[1]['seg'], kv[0])):
            if f['status'] == SKIP or not f['leaf'] or not 20 <= f['size'] <= 200:
                continue
            m = bad.search(f['code'])
            segs = set(re.findall(r'DAT_([0-9a-f]{4})_[0-9a-f]{4}', f['code'])) - {'4125', '3c04'}
            reject = (m.group(0) if m else '') + (' seg ' + ','.join(sorted(segs)) if segs else '')
            n += 1
            fh.write('## %s %d bytes %s [%s] label=%s callers=%d callees=%s REJECT=%s\n%s\n' % (
                e, f['size'], f['status'][:8], f['why'][:30], f['label'], f['callers'],
                ','.join(f['callee_list']) or '-', reject, clean_code(f['code'])))
    print('candidates', n)



if __name__ == '__main__':
    main()
