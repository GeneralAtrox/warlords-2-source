"""Compare seeded Deluxe world creation from an accepted installed scenario."""
import argparse
import ctypes as ct
import hashlib
import itertools
import os
from pathlib import Path
import struct
from verify_new_scenario import BYTES, EDITIONS, Scenario, ScenarioOracle, U8, far, native_library
from verify_originals import HERE, read_rows


class WorldOracle(ScenarioOracle):
    def __init__(self, research, version, install, complete=False):
        super().__init__(research,version,install)
        d = self.d
        d.entries['mainMap'] = far(d,'acceptSettings',0x14b5-0x12cc)
        d.entries['worldSetup'] = far(d,'mainMap',0x24)
        d.entries['setupSites'] = far(d,'worldSetup',0x145)
        assert d.entries['scenarioDice'] == far(d,'setupSites',0x6b)
        assert d.entries['setupScenarioSites'] == d.entries['setupSites']
        assert d.entries['setupScenarioCities'] == (d.entries['worldSetup'][0],0x3c5)
        self.rng = self.ds + d.word(d.location('scenarioDice',0x2e1-0x2ba))
        divisor = self.ds + d.word(d.location('scenarioDice',0x31b-0x2ba))
        assert struct.unpack('<f',d.cpu.mem_read(divisor,4))[0] == 65536
        # Stop after the world coordinator finishes sites, capitals and city production.
        # Restore the scheduler entry, then return from it before its separate side-order phase.
        d.cpu.mem_write(d.location('mainMap'),b'\x55')
        d.cpu.mem_write(d.location('mainMap',0x3a if complete else 0x29),bytes.fromhex('5f5e5dcb'))
        if not complete:
            d.cpu.mem_write(d.location('worldSetup',0x1ba),bytes.fromhex('5f5ec9cb'))
        original=(research/'references/local-builds'/EDITIONS[version]/'W2.EXE').read_bytes()
        scope={r['full_routine_entry']:r for r in read_rows(HERE/'combat-coverage.tsv') if r['edition']==version}
        for name,delta in [('mainMap',0),('worldSetup',0),('worldSetup',0x66f),('setupSites',0x595),
                           ('setupSites',0x9e0),('setupSites',0xa11),('setupSites',0x11d1),('armyDefs',0x52a)]:
            seg,off=d.entries[name]
            r=scope[f'{seg+4096:04x}:{off+delta:04x}']
            start,size=int(r['original_file_offset'],16),int(r['full_routine_bytes'])
            assert hashlib.sha256(original[start:start+size]).hexdigest()==r['full_routine_sha256']

    def compare_dice(self, lib):
        d = self.d
        for seed,count,faces,modifier in itertools.product(
            (0,1,0xffff,0x12345678),(-1,0,1,2,3),(-32768,-17,-1,0,1,3,39,100,32767),(-32768,-1,0,32767)):
            state=ct.c_uint32(seed)
            d.cpu.mem_write(self.rng,struct.pack('<I',seed))
            result,_=d.run('scenarioDice',count,faces,modifier)
            actual=lib.w2d_scenarioDice(ct.byref(state),count,faces,modifier)
            assert (result,bytes(d.cpu.mem_read(self.rng,4))) == (actual&65535,struct.pack('<I',state.value)), (
                seed,count,faces,modifier,result,actual)

    def compare_world(self, lib, index, record, seed):
        d = self.d
        s = Scenario()
        name = record[60:68].split(b'\0')[0]
        assert lib.w2d_openScenario(os.fsencode(self.install),name,ct.byref(s))
        try:
            self.events.clear()
            self.dispatched = 0
            d.cpu.mem_write(self.army_cache,bytes(4))
            assert d.run('catalog',index,self.catalog_ptr,self.ds >> 4)[0] & 255
            assert d.run('loadInputs',0)[0] & 255
            d.cpu.mem_write(self.option_addr,self.defaults)
            local = ct.c_uint32(seed)
            d.cpu.mem_write(self.rng,struct.pack('<I',seed))
            sentinel = self.initial_army_bytes()
            armies = (U8*22000).from_buffer_copy(sentinel)
            d.cpu.mem_write(self.tile_ptr+34944,sentinel)
            options=(U8*11).from_buffer_copy(self.defaults)
            self.configure_scenario(s,options,seed)
            d.cpu.mem_write(self.option_addr,bytes(options))
            assert lib.w2d_acceptScenarioSides(ct.byref(s),options)
            self.prepare_strategy(lib,s)
            path = Path('SCENARIO')/s.prefix.decode()/(s.item_prefix.decode()+'.ITM')
            localfile=self.install/path
            if not localfile.is_file(): localfile=self.install/path.as_posix().lower()
            contents=localfile.read_bytes()
            items=(U8*len(contents)).from_buffer_copy(contents)
            if not lib.w2d_beginScenarioWorld(ct.byref(s),items,len(contents),ct.byref(local),armies):
                assert struct.unpack('<h',ct.string_at(ct.addressof(s.state.contents)+0x80f,2))[0] == 0, (name,seed)
                return False
            self.before_original()
            d.run('ready',0,instruction_limit=30000000)
            assert self.dispatched==1
            self.finish_world(lib,s,armies,local)
            for ref,native,length in (
                (self.gs,s.state,12003),(self.tile_ptr,s.tiles,34944),(self.road_ptr,s.roads,17472),
                (self.tile_ptr+34944,armies,22000)):
                original=bytes(d.cpu.mem_read(ref,length))
                actual=ct.string_at(native,length)
                if original!=actual:
                    offset=next(i for i in range(length) if original[i]!=actual[i])
                    raise AssertionError((name,seed,hex(ref),hex(offset),original[offset:offset+16],actual[offset:offset+16]))
            assert struct.unpack('<I',d.cpu.mem_read(self.rng,4))[0]==local.value,(name,seed,'seed')
            assert any(n.upper()==localfile.name.upper() for n,_,_ in self.events)
            return True
        finally:
            lib.w2d_freeScenario(ct.byref(s))

    def initial_army_bytes(self):
        return bytes((i*13+17)&255 for i in range(22000))

    def prepare_strategy(self,lib,scenario):
        pass

    def before_original(self):
        pass

    def configure_scenario(self, s, options, seed):
        if seed:
            options[3] = options[8] = 1

    def finish_world(self, lib, s, armies, local):
        pass


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('library',type=Path)
    parser.add_argument('--research',type=Path,required=True)
    parser.add_argument('--install',type=Path,required=True)
    args=parser.parse_args()
    if not __debug__: raise SystemExit('Run without -O.')
    lib=native_library(args.library)
    lib.w2d_scenarioDice.argtypes=[ct.POINTER(ct.c_uint32)]+[ct.c_int16]*3
    lib.w2d_scenarioDice.restype=ct.c_int16
    lib.w2d_openScenario.argtypes=[ct.c_char_p,ct.c_char_p,ct.POINTER(Scenario)]
    lib.w2d_freeScenario.argtypes=[ct.POINTER(Scenario)]
    lib.w2d_acceptScenarioSides.argtypes=[ct.POINTER(Scenario),BYTES]
    lib.w2d_beginScenarioWorld.argtypes=[ct.POINTER(Scenario),BYTES,ct.c_size_t,ct.POINTER(ct.c_uint32),BYTES]
    for version in EDITIONS:
        demo = version=='2.2.5-demo'
        install=args.research/'w2demo' if demo else args.install
        catalog=(install/('data/demoscen.dat' if demo else 'DATA/SCENARIO.ALL')).read_bytes()
        oracle=WorldOracle(args.research,version,install)
        oracle.compare_dice(lib)
        matched, guarded = 0, []
        for i in range(len(catalog)//84):
            row=catalog[84*i:84*(i+1)]
            for seed in (0,0xa05f):
                if oracle.compare_world(lib,i,row,seed): matched+=1
                else: guarded.append((row[60:68].split(b'\0')[0].decode(),seed))
        print(f'{version}: {matched} original new-world preparations matched, zero-site guards {guarded}.',flush=True)


if __name__ == '__main__': main()
