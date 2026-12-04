"""Helpers for make_rebuild_queue.py: the previous queue, entry labels, the other editions' entries."""
import csv
import os
import re

FAMILY = 'warlords2-classic'
FUN = re.compile(r'FUN_([0-9a-f]{4})_([0-9a-f]{4})$')
REBUILT_AS = re.compile(r'rebuilt as (w2c_\w+)')


def read_tsv(path):
    if not os.path.exists(path):
        return []
    with open(path, encoding='utf-8-sig', newline='') as f:
        return list(csv.DictReader(f, delimiter='\t'))


def previous_queue(path):
    """The existing queue by entry: its done rows and their hand-written notes must survive a regeneration."""
    return {r['entry']: r for r in read_tsv(path)}


def entry_label(entry, label, notes):
    """A row's label must name its entry. Ghidra sometimes names resident or overlay code from another
    image address (FUN_21b5_02d7 for the code at 21e2:0007); such a label becomes FUN_<entry> and the
    old name moves to the notes."""
    m = FUN.match(label)
    if m and '%s:%s' % m.groups() != entry:
        seg, off = entry.split(':')
        alias = 'same code as Ghidra label %s (another image address)' % label
        return 'FUN_%s_%s' % (seg, off), (notes + '; ' if notes else '') + alias
    return label, notes


def edition_entries(function_rows):
    """{1.02 entry: {'1.02a': entry, '1.11': entry}} from classic-edition-matches.tsv, restricted to entries
    that exist in functions.tsv for that edition. Unmatched functions have no key."""
    known = {(r['edition'], r['entry']) for r in function_rows if r['family'] == FAMILY}
    out = {}
    for r in read_tsv(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                                   'research', 'classic-edition-matches.tsv')):
        if (r['edition'], r['address']) in known and ('1.02', r['baseline_address']) in known:
            out.setdefault(r['baseline_address'], {})[r['edition']] = r['address']
    return out


def rebuilt_names(res, editions, done_names):
    """Rows (family, edition, address, name) for research/rebuilt-names.tsv: the compiled name of every
    done function and of every function in name-map.tsv, recorded at its 1.02a and 1.11 entry as well
    whenever classic-edition-matches.tsv matches it. Rows already in name-map.tsv are left out; the
    verifier merges this file with that one."""
    root = os.path.dirname(res)
    mapped = read_tsv(os.path.join(root, 'src', 'modern', 'warlords2-classic', 'name-map.tsv'))
    have = {(r['edition'], r['address'].lower()) for r in mapped}
    names = {r['address'].lower(): r['name'] for r in mapped if r['edition'] == '1.02'}
    names.update(done_names)
    rows = set()
    for entry, name in names.items():
        targets = [('1.02', entry)] + sorted((ed, a) for ed, a in editions.get(entry, {}).items())
        rows.update((FAMILY, ed, a, name) for ed, a in targets if (ed, a) not in have)
    return sorted(rows)


def write_rebuilt_names(res, rows):
    with open(os.path.join(res, 'rebuilt-names.tsv'), 'w', encoding='utf-8', newline='') as f:
        w = csv.writer(f, delimiter='\t', lineterminator='\n')
        w.writerow(['family', 'edition', 'address', 'name'])
        w.writerows(rows)
