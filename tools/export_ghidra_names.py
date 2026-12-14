"""Name, comment and prototype tables for the Warlords II Ghidra projects, and the indirect-call inventory.

Run: py -3.12 -I tools/export_ghidra_names.py [--dry-run | --write | --apply | --ghidra-inventory]
                                              [--edition E ...] [--out DIR] [--project-root DIR]

  --dry-run           (default) build every table and print the counts; nothing is written, no project opened.
  --write             also write <out>/<edition>.tsv (names) and <out>/<edition>-indirect.tsv (inventory).
  --apply             write the tables, then run tools/ghidra/ApplyW2Names.java on each edition's project
                      (renames functions, sets plate comments and prototypes, saves the project). The only mode
                      that changes a project; point --project-root at a copy to try it first.
  --ghidra-inventory  write the tables, then list every computed call with no call reference in each project,
                      read-only (-readOnly), into <out>/<edition>-ghidra-indirect.tsv.
Editions: Classic 1.02, 1.02a, 1.11 and Deluxe 2.2.4, 2.2.6 (default all five). Output goes to .work/ghidra-names.

A function's name is the first of, in order:
  1. original-symbol  donor-symbols.tsv (byte-identical Borland/SSG routine in a donor with debug symbols)
  2. linked-donor     linked-donor-symbols.tsv (routine linked between named donor routines)
  3. rebuilt          rebuilt-names.tsv and src/modern/<family>/name-map.tsv (the C function that rebuilds it)
  4. compiled         functions.tsv compiled_name
  5. evidence         functions.tsv evidence_label (its naming_evidence goes in the comment)
Functions with none keep their project name. A name used by two entries gets _<seg>_<off> on the later ones.
Prototypes come only from the community label file's DOS-level C prototypes (1.02, carried to 1.02a and 1.11
through classic-edition-matches.tsv): block-form C signatures take the checker's memory, not the DOS arguments.
The plate comment records the name's source and evidence, the C name and, for 1.02, the front-end disposition.

The indirect inventory takes calls.tsv's unresolved call sites (the 1,141 Classic records) and decodes the
instruction at each site from the original executable, sorting them by operand kind: register, global pointer
(a fixed data address), table (indexed memory), stack (bp-based), direct (an immediate target not indexed) or
interrupt n (a site Ghidra recorded at an INT instruction: Borland overlay-manager or FPU-emulator traps).
"""
import collections, csv, os, re, subprocess, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import make_rebuild_queue as mq
from queue_extra import edition_entries

ROOT = mq.ROOT
RES = mq.RES
W2 = mq.W2
GHIDRA = os.environ.get('GHIDRA_HOME', r'C:\Tools\ghidra_12.1.2_PUBLIC_20260605\ghidra_12.1.2_PUBLIC')
SCRIPTS = os.path.join(ROOT, 'tools', 'ghidra')
CLASSIC, DELUXE = 'warlords2-classic', 'warlords2-deluxe'
# edition -> (family, analysis folder, Ghidra project name, program in the project)
EDITIONS = {
    '1.02': (CLASSIC, 'classic-1.02', 'WarlordsII', 'analysis.exe'),
    '1.02a': (CLASSIC, 'classic-1.02a', 'WarlordsII', 'analysis.exe'),
    '1.11': (CLASSIC, 'classic-1.11', 'WarlordsII', 'analysis.exe'),
    '2.2.4': (DELUXE, 'deluxe-2.2.4', 'Deluxe-2.2.4', 'flat-analysis.exe'),
    '2.2.6': (DELUXE, 'deluxe-2.2.6', 'Deluxe-2.2.6', 'flat-analysis.exe'),
}
SOURCES = ['original-symbol', 'linked-donor', 'rebuilt', 'compiled', 'evidence']
BAD_CHARS = re.compile(r'[^A-Za-z0-9_@?$.]')
TIMEOUT = 1800


def tsv(path):
    if not os.path.exists(path):
        return []
    with open(path, encoding='utf-8', newline='') as f:
        return list(csv.DictReader(f, delimiter='\t'))


def clean(text):
    return re.sub(r'[\t\r\n]+', ' ', text).strip()


def load():
    data = {'funcs': tsv(os.path.join(RES, 'functions.tsv'))}
    for key, name in (('original-symbol', 'donor-symbols.tsv'), ('linked-donor', 'linked-donor-symbols.tsv')):
        data[key] = {}
        for r in tsv(os.path.join(RES, name)):
            data[key].setdefault((r['family'], r['edition'], r['address']), r['symbol'])
    rebuilt = {}
    for r in tsv(os.path.join(RES, 'rebuilt-names.tsv')):
        rebuilt.setdefault((r['family'], r['edition'], r['address'].lower()), r['name'])
    for family in (CLASSIC, DELUXE):
        for r in tsv(os.path.join(ROOT, 'src', 'modern', family, 'name-map.tsv')):
            if r.get('edition') and r.get('address') and r.get('name'):
                rebuilt.setdefault((family, r['edition'], r['address'].lower()), r['name'])
    data['rebuilt'] = rebuilt
    protos = {e: p.split('#')[0].strip() for e, p in mq.read_labels(mq.LABELS)[1].items()}   # drop trailing notes
    data['protos'] = {('1.02', e): p for e, p in protos.items()}
    for base, alt in edition_entries(data['funcs']).items():
        for ed, a in alt.items():
            if base in protos:
                data['protos'].setdefault((ed, a), protos[base])
    data['fe'] = {r['entry']: r for r in tsv(os.path.join(RES, mq.FE_CLASS))}
    data['calls'] = tsv(os.path.join(RES, 'calls.tsv'))
    return data


def name_table(data, edition):
    family = EDITIONS[edition][0]
    rows = []
    for r in data['funcs']:
        if r['family'] != family or r['edition'] != edition:
            continue
        e = r['entry']
        key = (family, edition, e)
        cands = [('original-symbol', data['original-symbol'].get(key)), ('linked-donor', data['linked-donor'].get(key)),
                 ('rebuilt', data['rebuilt'].get((family, edition, e.lower()))), ('compiled', r['compiled_name']),
                 ('evidence', r['evidence_label'])]
        source, name = next(((s, n) for s, n in cands if n), ('', ''))
        name = BAD_CHARS.sub('_', name)
        notes = []
        if source:
            notes.append('W2 name source: %s' % source)
        if r['naming_evidence']:
            notes.append('evidence: ' + clean(r['naming_evidence'])[:400])
        if r['compiled_name'] and r['compiled_name'] != name:
            notes.append('C: ' + r['compiled_name'])
        fe = data['fe'].get(e) if edition == '1.02' else None
        if fe:
            notes.append('front end: %s (%s)%s' % (fe['disposition'], fe['subsystem'],
                                                   ', replaced by ' + fe['native_replacement']
                                                   if fe['native_replacement'] else ''))
        rows.append({'address': e, 'current_name': r['listing_label'], 'name': name, 'source': source,
                     'prototype': clean(data['protos'].get((edition, e), '')), 'comment': '; '.join(notes)})
    rows.sort(key=lambda x: (int(x['address'][:4], 16), int(x['address'][5:], 16)))
    seen, dupes = set(), 0
    for x in rows:
        if not x['name']:
            continue
        if x['name'] in seen:
            x['name'] += '_' + x['address'].replace(':', '_')
            dupes += 1
        seen.add(x['name'])
    return rows, dupes


def indirect_table(data, edition):
    """calls.tsv's unresolved sites for this edition, each decoded from the original executable."""
    family, folder = EDITIONS[edition][:2]
    sites = [r for r in data['calls'] if r['family'] == family and r['edition'] == edition and not r['callee_entry']]
    if not sites:
        return []
    from capstone import Cs, CS_ARCH_X86, CS_MODE_16
    from capstone.x86_const import X86_OP_REG, X86_OP_MEM, X86_OP_IMM, X86_REG_BP, X86_REG_SP
    dec = Cs(CS_ARCH_X86, CS_MODE_16)
    dec.detail = True
    original = next(r['original'] for r in tsv(os.path.join(RES, 'editions.tsv'))
                    if r['family'] == family and r['edition'] == edition)
    image = open(os.path.join(os.path.dirname(W2), original), 'rb').read()
    offsets = {r['address']: int(r['original_file_offset'], 16)
               for r in tsv(os.path.join(W2, 'decompilation', folder, 'functions.tsv'))}
    names = {r['entry']: r['listing_label'] for r in data['funcs'] if r['family'] == family and r['edition'] == edition}
    out = []
    for r in sorted(sites, key=lambda r: r['site']):
        caller, site = r['caller_entry'], r['site']
        text, kind = '', 'undecoded'
        if caller in offsets and site[:4] == caller[:4]:
            fo = offsets[caller] + int(site[5:], 16) - int(caller[5:], 16)
            ins = next(dec.disasm(image[fo:fo + 8], 0), None)
            if ins is not None:
                text = (ins.mnemonic + ' ' + ins.op_str).strip()
                op = ins.operands[0] if ins.operands else None
                if op is None:
                    kind = 'other'
                elif op.type == X86_OP_REG:
                    kind = 'register'
                elif op.type == X86_OP_IMM:
                    kind = 'direct'
                elif op.type == X86_OP_MEM and op.mem.base in (X86_REG_BP, X86_REG_SP):
                    kind = 'stack'
                elif op.type == X86_OP_MEM and not op.mem.base and not op.mem.index:
                    kind = 'global pointer'
                elif op.type == X86_OP_MEM:
                    kind = 'table'
                if ins.mnemonic == 'int' and op is not None and op.type == X86_OP_IMM:
                    kind = 'interrupt 0x%02x' % op.imm
                elif not ins.mnemonic.startswith(('call', 'lcall')):
                    kind = 'not a call: ' + ins.mnemonic
        out.append({'caller_entry': caller, 'caller_name': names.get(caller, ''), 'site': site,
                    'instruction': text, 'kind': kind})
    return out


def write(path, rows, cols):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'w', encoding='utf-8', newline='') as f:
        w = csv.DictWriter(f, fieldnames=cols, delimiter='\t', lineterminator='\n')
        w.writeheader()
        w.writerows(rows)


def run_bounded(args, log_path):
    """Run analyzeHeadless with a timeout; on timeout stop the whole process tree by its PID."""
    with open(log_path, 'w', encoding='utf-8') as log:
        proc = subprocess.Popen([str(a) for a in args], stdin=subprocess.DEVNULL, stdout=log,
                                stderr=subprocess.STDOUT)
        try:
            return proc.wait(timeout=TIMEOUT)
        except subprocess.TimeoutExpired:
            subprocess.run(['taskkill', '/PID', str(proc.pid), '/T', '/F'], capture_output=True)
            return 'timeout'


def run_ghidra(edition, mode, table, report, project_root):
    family, folder, project, program = EDITIONS[edition]
    pdir = os.path.join(project_root, folder, 'project')
    if any(part.startswith('.') for part in re.split(r'[\\/]', os.path.abspath(pdir))[1:]):
        sys.exit('Ghidra refuses a project path with a folder starting with "." (%s); for a copy in .work, map it '
                 'to a drive first (subst X: <copy>) and pass --project-root X:\\' % pdir)
    if not os.path.exists(os.path.join(pdir, project + '.gpr')):
        sys.exit('no Ghidra project %s.gpr in %s' % (project, pdir))
    args = [os.path.join(GHIDRA, 'support', 'analyzeHeadless.bat'), pdir, project, '-process', program,
            '-noanalysis', '-max-cpu', '2', '-scriptPath', SCRIPTS,
            '-postScript', 'ApplyW2Names.java', mode, table, report]
    if mode == 'indirect':
        args.insert(6, '-readOnly')
    status = run_bounded(args, report + '.log')
    print('  ghidra %s %s: exit %s, report %s' % (mode, edition, status, report))


def main():
    argv = sys.argv[1:]
    mode = next((m for m in ('--apply', '--ghidra-inventory', '--write', '--dry-run') if m in argv), '--dry-run')
    eds = [argv[i + 1] for i, a in enumerate(argv) if a == '--edition'] or list(EDITIONS)
    out = argv[argv.index('--out') + 1] if '--out' in argv else os.path.join(ROOT, '.work', 'ghidra-names')
    project_root = (argv[argv.index('--project-root') + 1] if '--project-root' in argv
                    else os.path.join(W2, 'decompilation'))
    for e in eds:
        if e not in EDITIONS:
            sys.exit('unknown edition %s (one of %s)' % (e, ', '.join(EDITIONS)))
    out = os.path.abspath(out)
    data = load()
    total = collections.Counter()
    for ed in eds:
        rows, dupes = name_table(data, ed)
        src = collections.Counter(r['source'] for r in rows if r['source'])
        named = sum(src.values())
        renames = sum(1 for r in rows if r['name'] and r['name'] != r['current_name'])
        protos = sum(1 for r in rows if r['prototype'])
        comments = sum(1 for r in rows if r['comment'])
        ind = indirect_table(data, ed)
        kinds = collections.Counter(r['kind'] for r in ind)
        print('%-6s %4d functions, %4d named (%s), %4d renames, %4d already named, %4d left as is, '
              '%3d prototypes, %4d comments, %d duplicate names suffixed' % (
                  ed, len(rows), named, ', '.join('%s %d' % (s, src[s]) for s in SOURCES),
                  renames, named - renames, len(rows) - named, protos, comments, dupes))
        if ind:
            print('       %d unresolved indirect call sites: %s' % (
                len(ind), ', '.join('%s %d' % kv for kv in sorted(kinds.items(), key=lambda kv: -kv[1]))))
        total.update(functions=len(rows), named=named, renames=renames, prototypes=protos, indirect=len(ind))
        if mode != '--dry-run':
            table = os.path.join(out, ed + '.tsv')
            write(table, rows, ['address', 'current_name', 'name', 'source', 'prototype', 'comment'])
            if ind:
                write(os.path.join(out, ed + '-indirect.tsv'), ind,
                      ['caller_entry', 'caller_name', 'site', 'instruction', 'kind'])
            if mode == '--apply':
                run_ghidra(ed, 'apply', table, os.path.join(out, ed + '-applied.tsv'), project_root)
            elif mode == '--ghidra-inventory':
                run_ghidra(ed, 'indirect', table, os.path.join(out, ed + '-ghidra-indirect.tsv'), project_root)
    print('total: %(functions)d functions, %(named)d named, %(renames)d renames, %(prototypes)d prototypes, '
          '%(indirect)d unresolved indirect call sites' % total)
    if mode == '--dry-run':
        print('dry run: nothing written, no Ghidra project opened (--write, --apply or --ghidra-inventory to act)')


if __name__ == '__main__':
    main()
