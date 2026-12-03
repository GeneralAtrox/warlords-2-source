"""Drive the six original new-game overlays with the local Deluxe installation."""
import argparse
import ctypes as ct
import hashlib
import os
from pathlib import Path
import struct

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DS
from verify_assaults import far
from verify_gameplay import BYTES, EDITIONS, Gameplay, U8, native_library
from verify_originals import HERE, read_rows


class Scenario(ct.Structure):
    _fields_ = [('state', BYTES), ('tiles', BYTES), ('roads', BYTES), ('units', U8 * 1798),
                ('title', ct.c_char * 21), ('prefix', ct.c_char * 9),
                ('terrain', ct.c_char * 9), ('army_set', ct.c_char * 9), ('item_prefix', ct.c_char * 9),
                ('plans', ct.c_void_p), ('runtime_seed', ct.c_uint32)]


class ScenarioDos(Gameplay):
    def io_callback(self, cpu, address, size, user):
        # The checksum fixture shares the DOS file reader. ScenarioOracle supplies
        # handles and variable read sizes for this run.
        if self.callbacks[address] != 'read':
            super().io_callback(cpu, address, size, user)


class ScenarioOracle:
    def __init__(self, research, version, install):
        d = self.d = ScenarioDos(research, version)
        self.install, self.ds = install, d.cpu.reg_read(UC_X86_REG_DS) * 16
        data = research / 'decompilation' / ('deluxe-' + version)
        rows = read_rows(data / 'functions.tsv')
        calls = read_rows(data / 'direct-calls.tsv')
        def addr(text):
            seg, off = (int(v, 16) for v in text.split(':'))
            return seg - 0x1000, off
        def unique(name, offset, length):
            row, = [r for r in rows if r['ghidra_entry'].endswith(':' + offset) and int(r['body_bytes']) == length]
            d.entries[name] = addr(row['ghidra_entry'])
        def callsite(label, offset, source):
            seg, off = d.entries[source]
            d.entries[label] = (seg, off + offset)
        demo = version == '2.2.5-demo'
        unique('loadInputs', '0ba1' if demo else '0bf2', 527)
        callsite('setupDialog', -264, 'loadInputs')
        callsite('mapAndRoads', 527, 'loadInputs')
        callsite('acceptSettings', 0x12cc - 0xbf2, 'loadInputs')
        callsite('ready', 0x1269 - 0xbf2, 'loadInputs')
        d.entries['armyDefs'] = far(d, 'loadInputs', 0xd25 - 0xbf2)
        d.entries['resetCities'] = far(d, 'loadInputs', 0xd8f - 0xbf2)
        d.entries['resources'] = far(d, 'loadInputs', 0xd20 - 0xbf2)
        d.entries['terrainName'] = far(d, 'resources', 0x12)
        # The selector accepts the current catalog row. The DOS callback pops the chooser
        # dialog before calling Setup(fresh=1, read_from_disk=1, kind=0).
        sg, of = d.entries['setupDialog']
        setup_va = f'{sg + 4096:04x}:{of:04x}'
        chooser, = [c for c in calls if c['callee_entry'] == setup_va and
                    any(r['ghidra_entry'] == c['caller_entry'] and r['body_bytes'] == '38' for r in rows)]
        d.entries['chooserStart'] = addr(chooser['caller_entry'])
        assert far(d, 'chooserStart', 0x1c) == d.entries['setupDialog']
        unique('catalog', '0595', 106 if demo else 127)
        self.catalog_ptr = d.word(d.location('loadInputs', 0xc6f - 0xbf2)) - 60
        self.unit_ptr = self.ds + d.word(d.location('armyDefs', 0x12b5 - 0x1138))
        self.gs = d.word(d.location('loadInputs', 0xcd6 - 0xbf2)) * 16
        self.tile_ptr = d.word(d.location('mapAndRoads', 0xe71 - 0xe01)) * 16
        self.road_ptr = d.word(d.location('mapAndRoads', 0xedd + 1 - 0xe01)) * 16
        self.option_addr = self.ds + d.word(d.location('acceptSettings', 0x1401 - 0x12cc))
        self.defaults = bytes(d.cpu.mem_read(self.option_addr, 11))
        assert self.defaults == bytes((0,0,0,0,1,0,15,0,0,1,0))
        tutorial_defaults = self.ds + d.word(d.location('setupDialog', 0xb81 - 0xaea))
        assert bytes(d.cpu.mem_read(tutorial_defaults, 11)) == self.defaults
        self.events, self.handles = [], {}
        def string(seg, off):
            return bytes(d.cpu.mem_read(16 * seg + off, 160)).split(b'\0')[0].decode('ascii')
        def find_path(group, off, seg):
            group_name = {0:'', 1:'TERRAIN', 2:'ARMY', 6:'SCENARIO', 8:'DATA'}[group]
            rel = (Path(group_name) / string(seg, off).replace('\\','/')).as_posix()
            p = install / rel.upper()
            return p if p.exists() else install / rel.lower()
        def open_handle(path):
            handle = -1
            if path.is_file():
                handle = 31 + len(self.handles)
                self.handles[handle] = [path.read_bytes(), 0, path.name]
            d.cpu.reg_write(UC_X86_REG_AX, handle & 65535)
        def file_open(*_):
            group, off, seg, mode = struct.unpack('<4H', d.args(8))
            assert mode == 0x8001
            open_handle(find_path(group, off, seg))
        def catalog_open(*_):
            off, seg, mode = struct.unpack('<3H', d.args(6))
            assert mode == 0x8001
            open_handle(find_path(0, off, seg))
        def exists(*_):
            group, off, seg = struct.unpack('<3H', d.args(6))
            d.cpu.reg_write(UC_X86_REG_AX, int(find_path(group, off, seg).is_file()))
        def read(*_):
            handle, off, seg, amount = struct.unpack('<4H', d.args(8))
            data, pos, name = self.handles[handle]
            chunk = data[pos:pos + amount]
            if chunk: d.cpu.mem_write(seg * 16 + off, chunk)
            self.handles[handle][1] += len(chunk)
            self.events.append((name, amount, len(chunk)))
            d.cpu.reg_write(UC_X86_REG_AX, len(chunk))
        def close(*_):
            handle, = struct.unpack('<H', d.args(2))
            del self.handles[handle]
        d.patch_call('loadInputs', 0xc90 - 0xbf2, file_open)
        d.patch_call('loadInputs', 0xcde - 0xbf2, read)
        d.patch_call('loadInputs', 0xcf5 - 0xbf2, close)
        d.patch_call('armyDefs', 0x1180 - 0x1138, exists)
        d.patch_call('catalog', (0x5b6 if demo else 0x5cb) - 0x595, catalog_open)
        # Run the original terrain-name lookup. Stop resource initialization before it
        # installs palettes, sprites, and sound. All stock terrain sets supply SCEN00.PCX.
        d.cpu.mem_write(d.location('resources', 0xb6 - 0x9c), bytes.fromhex('5f5ec9cb'))
        self.terrain_ptr = self.ds + d.word(d.location('resources', 0xa8 - 0x9c))
        for name, disp in [('loadInputs', 0xd1b - 0xbf2), ('loadInputs', 0xda2 - 0xbf2),
                           ('setupDialog', 0xb06 - 0xaea), ('setupDialog', 0xb40 - 0xaea),
                           ('setupDialog', 0xb64 - 0xaea), ('setupDialog', 0xbb2 - 0xaea),
                           ('setupDialog', 0xbc6 - 0xaea), ('setupDialog', 0xbcf - 0xaea),
                           ('setupDialog', 0xbd4 - 0xaea), ('setupDialog', 0xbd7 - 0xaea),
                           ('setupDialog', 0xbe6 - 0xaea), ('loadInputs', 0xc11 - 0xbf2),
                           ('loadInputs', 0xc58 - 0xbf2), ('loadInputs', 0xc60 - 0xbf2),
                           ('loadInputs', 0xc67 - 0xbf2), ('acceptSettings', 0x1320 - 0x12cc),
                           ('acceptSettings', 0x14a8 - 0x12cc), ('acceptSettings', 0x14ae - 0x12cc),
                           ('acceptSettings', 0x1305 - 0x12cc), ('setupDialog', 0xba1 - 0xaea)]:
            d.patch_call(name, disp, lambda *_: None)
        def local_user(*_): d.cpu.reg_write(UC_X86_REG_AX, 0)
        d.patch_call('setupDialog', 0xbb5 - 0xaea, local_user)
        def start_world(*_):
            assert d.args(2) == b'\1\0'
            self.dispatched += 1
        d.patch_call('acceptSettings', 0x14b5 - 0x12cc, start_world)
        def before_accept(*_):
            self.before = bytes(d.cpu.mem_read(self.gs, 12003))
        at = d.location('acceptSettings')
        d.cpu.hook_add(UC_HOOK_CODE, before_accept, begin=at, end=at)
        # The original reads the mounted catalog, using DAT on the limited edition.
        if not demo:
            d.cpu.mem_write(self.ds + d.word(d.location('catalog', 0x59f - 0x595)), b'\x01')
        self.army_cache = self.ds + d.word(d.location('armyDefs', 0x1143 - 0x1138))
        original = (research/'references/local-builds'/EDITIONS[version]/'W2.EXE').read_bytes()
        coverage = {r['full_routine_entry']: r for r in read_rows(HERE/'combat-coverage.tsv') if r['edition'] == version}
        for label in ('catalog','loadInputs','chooserStart','setupDialog','mapAndRoads',
                      'terrainName','armyDefs','ready','acceptSettings'):
            seg, off = d.entries[label]
            row = coverage[f'{seg+4096:04x}:{off:04x}']
            begin, size = int(row['original_file_offset'],16), int(row['full_routine_bytes'])
            assert hashlib.sha256(original[begin:begin+size]).hexdigest() == row['full_routine_sha256']
        assert d.entries['resetCities'] == d.entries['resetScenarioCities']

    def compare(self, lib, index, record):
        d = self.d
        prefix = record[60:68].split(b'\0')[0]
        s = Scenario()
        assert lib.w2d_openScenario(os.fsencode(self.install), prefix, ct.byref(s)), prefix
        assert s.title == record[:20].split(b'\0')[0]
        try:
            self.dispatched = 0
            self.before = None
            self.events.clear()
            d.cpu.mem_write(self.army_cache, bytes(4))
            d.cpu.mem_write(self.option_addr, self.defaults)
            d.cpu.mem_write(self.gs, bytes([0xa3]) * 12003)
            d.cpu.mem_write(self.tile_ptr + 34944, b'\xab' * 22)
            d.cpu.mem_write(self.ds + d.word(d.location('chooserStart', 0x79f + 2 - 0x795)), bytes(2))
            result, _ = d.run('catalog', index, self.catalog_ptr, self.ds >> 4)
            assert result & 255 and bytes(d.cpu.mem_read(self.ds + self.catalog_ptr, 84)) == record
            d.run('chooserStart', instruction_limit=1500000)
            def same(offset, buf, length):
                actual = bytes(d.cpu.mem_read(offset, length))
                expected = ct.string_at(buf, length)
                if actual != expected:
                    i = next(j for j in range(length) if expected[j] != actual[j])
                    raise AssertionError((prefix, hex(offset), hex(i), expected[i:i+10], actual[i:i+10]))
            if self.before is None:
                same(self.gs, s.state, 12003)
                assert not self.dispatched
            else:
                # The tutorial bypasses the player dialog and accepts its fixed options.
                assert s.state[0x12e] and self.before == ct.string_at(s.state,12003) and self.dispatched == 1
                assert lib.w2d_acceptScenarioSides(ct.byref(s),(U8*11).from_buffer_copy(self.defaults))
                same(self.gs, s.state, 12003)
                ct.memmove(s.state,self.before,12003)
            same(self.tile_ptr, s.tiles, 34944)
            same(self.road_ptr, s.roads, 17472)
            same(self.unit_ptr, s.units, 1798)
            assert bytes(d.cpu.mem_read(self.tile_ptr + 34944, 22)) == b'\xab' * 22
            terrain = bytes(d.cpu.mem_read(self.terrain_ptr,9)).split(b'\0')[0].upper()
            rel = 'TERRAIN/' + s.terrain.decode() + '/SCEN00.PCX'
            assert terrain == s.terrain and any((self.install/n).is_file() for n in (rel,rel.lower()))
            for suffix, order, size in ((b'.SCN',12003,12001),(b'.MAP',34944,34944),(b'.RD',17472,17472)):
                assert ((prefix + suffix).decode().upper(),order,size) in [(n.upper(),a,b) for n,a,b in self.events]
            assert (s.army_set.decode() + '.DAT',1798,1798) in [(n.upper(),a,b) for n,a,b in self.events]
            original = ct.string_at(s.state, 12003)
            for mask, options in ((255,self.defaults),(0,self.defaults),(0x55,bytes(range(11)))):
                state = bytearray(original)
                for side in range(8):
                    if not mask & (1 << side): struct.pack_into('<H',state,0xc0 + 2*side,3)
                ct.memmove(s.state,bytes(state),12003)
                d.cpu.mem_write(self.gs,bytes(state))
                d.cpu.mem_write(self.option_addr,options)
                self.dispatched = 0
                d.run('ready',0)
                accepted = lib.w2d_acceptScenarioSides(ct.byref(s),(U8*11).from_buffer_copy(options))
                assert accepted == self.dispatched
                same(self.gs, s.state, 12003)
            assert not self.handles
        finally:
            lib.w2d_freeScenario(ct.byref(s))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('library',type=Path)
    parser.add_argument('--research',type=Path,required=True)
    parser.add_argument('--install',type=Path,required=True)
    args=parser.parse_args()
    if not __debug__: raise SystemExit('Run without -O.')
    lib=native_library(args.library)
    lib.w2d_openScenario.argtypes = [ct.c_char_p,ct.c_char_p,ct.POINTER(Scenario)]
    lib.w2d_freeScenario.argtypes = [ct.POINTER(Scenario)]
    lib.w2d_acceptScenarioSides.argtypes = [ct.POINTER(Scenario),BYTES]
    lib.w2d_resetScenarioCities.argtypes = [BYTES]
    for version in EDITIONS:
        demo = version == '2.2.5-demo'
        install = args.research/'w2demo' if demo else args.install
        catalog=(install/('data/demoscen.dat' if demo else 'DATA/SCENARIO.ALL')).read_bytes()
        assert len(catalog) % 84 == 0
        o=ScenarioOracle(args.research,version,install)
        poisoned = bytes((23*i+19) & 255 for i in range(12003))
        state = (U8*12003).from_buffer_copy(poisoned)
        o.d.cpu.mem_write(o.gs,poisoned)
        o.d.run('resetCities')
        lib.w2d_resetScenarioCities(state)
        assert bytes(o.d.cpu.mem_read(o.gs,12003)) == bytes(state)
        for index in range(len(catalog)//84):
            o.compare(lib,index,catalog[84*index:84*(index+1)])
        print(f'{version}: {len(catalog)//84} original new-game loads and {3*len(catalog)//84} setup decisions matched.',flush=True)


if __name__ == '__main__': main()
