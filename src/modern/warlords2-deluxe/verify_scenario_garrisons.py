"""Compare the original Deluxe world coordinator through initial garrison placement."""
import argparse
import ctypes as ct
import hashlib
import os
import struct
import itertools
from pathlib import Path

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_SP
from verify_new_scenario import BYTES, EDITIONS, Scenario, U8, far, native_library
from verify_originals import DATA, STACK, HERE, read_rows
from verify_gameplay import Point
from verify_scenario_world import WorldOracle


ARMY_INPUT = ct.CFUNCTYPE(None,ct.c_void_p,BYTES,ct.c_int)


class Position(ct.Structure):
    _fields_ = [('visibility',U8*17472),('routes',U8*1200),('dirty',U8*81),
                ('context',ct.c_void_p),('army_input',ARMY_INPUT)]


class GarrisonOracle(WorldOracle):
    def __init__(self,research,version,install):
        super().__init__(research,version,install,complete=True)
        d = self.d
        d.entries['visibility'] = far(d,'worldSetup',0x1bf)
        d.entries['regionPhase'] = far(d,'worldSetup',0x1c4)
        d.entries['assignRegions'] = far(d,'regionPhase',4)
        d.entries['routeBuffer'] = far(d,'assignRegions',0x179-0x10b)
        d.entries['garrisons'] = far(d,'worldSetup',0x1e0)
        def near(label,source,delta):
            seg,off = d.entries[source]
            loc = d.location(source,delta)
            assert d.cpu.mem_read(loc,1)==b'\xe8'
            d.entries[label] = seg,off+delta+3+struct.unpack('<h',d.cpu.mem_read(loc+1,2))[0]
        near('regionQuery','assignRegions',0x473-0x10b)
        near('garrisonSelect','garrisons',0x25b-0x15c)
        near('garrisonRecruit','garrisons',0x2a6-0x15c)
        near('firstOrder','mainMap',0x2b)
        near('sideScheduler','mainMap',0x30)
        d.entries['initDiplomacy'] = far(d,'worldSetup',0x37f)
        self.routes_addr = self.ds + d.word(d.location('routeBuffer',0x6ce-0x6bc))
        self.dirty_addr = self.ds + d.word(d.location('visibility',0x1893-0x180c))
        self.scratch = []
        self.capturing_garrisons = False
        self.mode = 0
        def capture(cpu,*_):
            if not self.capturing_garrisons:
                return
            off,seg = struct.unpack('<HH',d.args(4))
            ret = d.word(STACK+cpu.reg_read(UC_X86_REG_SP))
            assert ret in (0x2d2,0x4a3),hex(ret)
            self.scratch.append((int(ret==0x2d2),bytes(cpu.mem_read(16*seg+off,22))))
        at = d.location('prepareNewArmy')
        d.cpu.hook_add(UC_HOOK_CODE,capture,begin=at,end=at)
        # The EMS visibility plane is resident at a fixed address in the fixture.
        d.cpu.mem_write(self.ds+d.word(d.location('visibility',0x1820-0x180c)),struct.pack('<HH',0,DATA>>4))
        for label,delta in [('visibility',0x1818-0x180c),('visibility',0x1978-0x180c),
                            ('visibility',0x198a-0x180c),('worldSetup',0x33a),
                            ('worldSetup',0x347),('worldSetup',0x351),
                            ('worldSetup',0x386),('worldSetup',0x3af)]:
            d.patch_call(label,delta,lambda *_: None)
        d.patch_call('installNewArmy',0x78,lambda cpu,*_: cpu.reg_write(UC_X86_REG_AX,0))

    def verify_entries(self,research,version):
        d = self.d
        for alias,name in [('regionQuery','findNearestCityInRegion'),('garrisonSelect','chooseGarrisonProduction'),
                           ('firstOrder','setScenarioTurnOrder'),('initDiplomacy','setInitialDiplomacy')]:
            assert d.entries[alias]==d.entries[name]
        raw=(research/'references/local-builds'/EDITIONS[version]/'W2.EXE').read_bytes()
        cover={r['full_routine_entry']:r for r in read_rows(HERE/'combat-coverage.tsv') if r['edition']==version}
        for name in ('garrisons','garrisonRecruit','visibility','assignRegions','regionPhase','sideScheduler'):
            seg,off=d.entries[name]
            row=cover[f'{seg+4096:04x}:{off:04x}']
            start,size=int(row['original_file_offset'],16),int(row['full_routine_bytes'])
            assert hashlib.sha256(raw[start:start+size]).hexdigest()==row['full_routine_sha256']

    def before_original(self):
        self.scratch.clear()
        self.capturing_garrisons = True

    def configure_scenario(self, s, options, seed):
        super().configure_scenario(s,options,seed)
        if seed:
            options[0] = 1 + seed % 3
            options[1] = options[10] = 1
        if self.mode:
            for i in range(8):
                for start,value in ((0xd0,0),(0xc0,3 if self.mode==2 and i!=7 else 2),(0xf0,1)):
                    self.d.cpu.mem_write(self.gs+start+2*i,struct.pack('<H',value))
                    offset = ct.addressof(s.state.contents)+start+2*i
                    ct.memmove(offset,struct.pack('<H',value),2)

    def finish_world(self, lib, s, armies, local):
        self.capturing_garrisons = False
        d = self.d
        position = Position()
        assert lib.w2d_readScenarioRoutes(os.fsencode(self.install),ct.byref(s),position.routes)
        # Exercise the program's normal zero scratch as well as recorded DOS stack bytes.
        clean = Scenario.from_buffer_copy(s)
        for name,size in [('state',12003),('tiles',34944),('roads',17472)]:
            setattr(clean,name,(U8*size).from_buffer_copy(ct.string_at(getattr(s,name),size)))
        clean_armies = type(armies).from_buffer_copy(armies)
        clean_pos = Position.from_buffer_copy(position)
        clean_seed = ct.c_uint32(local.value)
        assert lib.w2d_completeScenarioWorld(ct.byref(clean),clean_armies,ct.byref(clean_pos),ct.byref(clean_seed))
        expected = bytearray(d.cpu.mem_read(self.tile_ptr+34944,22000))
        for i,(neutral,scratch) in enumerate(self.scratch):
            base = 22*i
            if neutral:
                for field in (6,7,9,10,11):
                    assert expected[base+field]==scratch[field]
                    expected[base+field] = 0
            assert (expected[base+14],expected[base+15])==(scratch[14]&0xf0,scratch[15]&1)
            expected[base+14:base+16] = bytes(2)
        assert bytes(expected)==bytes(clean_armies),(s.prefix,'canonical garrisons')
        records = iter(self.scratch)
        consumed = []
        @ARMY_INPUT
        def incoming(ctx,army,kind):
            pair = next(records,None)
            consumed.append((kind, None if pair is None else pair[0]))
            if pair is not None: ct.memmove(army,pair[1],22)
        position.army_input = incoming
        assert lib.w2d_completeScenarioWorld(ct.byref(s),armies,ct.byref(position),ct.byref(local))
        for name,size in [('state',12003),('tiles',34944),('roads',17472)]:
            assert ct.string_at(getattr(clean,name),size)==ct.string_at(getattr(s,name),size)
        assert clean_seed.value==local.value
        for name in ('routes','visibility','dirty'):
            assert bytes(getattr(position,name))==bytes(getattr(clean_pos,name))
        assert len(consumed)==len(self.scratch) and all(a==b for a,b in consumed),(s.prefix,len(consumed),len(self.scratch))
        for addr,native in [(self.routes_addr,position.routes),(self.dirty_addr,position.dirty),(DATA,position.visibility)]:
            assert bytes(d.cpu.mem_read(addr,len(native)))==bytes(native),(s.prefix,hex(addr))
        assert ('AI.DAT',1200,1200) in [(name.upper(),req,read) for name,req,read in self.events]
        if s.prefix==b'ERYTHEA':
            # Direct callers can ask for regions other than the unassigned region (15).
            for x,y in [(0,0),(111,155),(86,8),(55,77)]:
                for region in (*range(8),15,255,256):
                    original=d.run('regionQuery',x,y,region)[0]
                    assert (lib.w2d_findNearestCityInRegion(ct.byref(s),Point(x,y),region)&65535)==original
            state = bytes(d.cpu.mem_read(self.gs,12003))
            side = struct.unpack_from('<h',state,0x110)[0]
            traits = (U8*174)()
            lib.w2d_buildArmyMovementAttributes(s.units,traits)
            for i,mode,advantage in itertools.product((0,7),range(7),range(2)):
                at = 0x157d+65*i
                city = (U8*65).from_buffer_copy(state[at:at+65])
                d.cpu.mem_write(self.gs+at,bytes(city))
                d.cpu.mem_write(self.gs+0xf0+2*side,struct.pack('<h',advantage))
                original = d.run('garrisonSelect',i,mode)[0]
                assert original==lib.w2d_chooseGarrisonProduction(city,mode,traits,advantage)
                assert bytes(city)==bytes(d.cpu.mem_read(self.gs+at,65))
            d.cpu.mem_write(self.gs,state)
        return position


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('library',type=Path)
    parser.add_argument('--research',type=Path,required=True)
    parser.add_argument('--install',type=Path,required=True)
    parser.add_argument('--edition',choices=EDITIONS)
    parser.add_argument('--scenario')
    args = parser.parse_args()
    if not __debug__: raise SystemExit('Enable Python assertions.')
    lib = native_library(args.library)
    S = ct.POINTER(Scenario)
    seed = ct.POINTER(ct.c_uint32)
    lib.w2d_openScenario.argtypes = [ct.c_char_p,ct.c_char_p,S]
    lib.w2d_freeScenario.argtypes = [S]
    lib.w2d_acceptScenarioSides.argtypes = [S,BYTES]
    lib.w2d_beginScenarioWorld.argtypes = [S,BYTES,ct.c_size_t,seed,BYTES]
    lib.w2d_completeScenarioWorld.argtypes = [S,BYTES,ct.POINTER(Position),seed]
    lib.w2d_readScenarioRoutes.argtypes = [ct.c_char_p,S,BYTES]
    lib.w2d_findNearestCityInRegion.argtypes = [S,Point,ct.c_uint]
    lib.w2d_chooseGarrisonProduction.argtypes = [BYTES,ct.c_int,BYTES,ct.c_int]
    lib.w2d_buildArmyMovementAttributes.argtypes = [BYTES,BYTES]
    for version in ([args.edition] if args.edition else EDITIONS):
        demo = version=='2.2.5-demo'
        install = args.research/'w2demo' if demo else args.install
        catalog = (install/('data/demoscen.dat' if demo else 'DATA/SCENARIO.ALL')).read_bytes()
        oracle = GarrisonOracle(args.research,version,install)
        oracle.verify_entries(args.research,version)
        results = 0
        for i in range(len(catalog)//84):
            row = catalog[84*i:84*(i+1)]
            name = row[60:68].split(b'\0')[0].decode().upper()
            if args.scenario and name!=args.scenario.upper(): continue
            cases = [(0,0),(0,0xa05f)]
            if name=='ERYTHEA':
                cases.extend([(1,0xa05e),(2,0xa060)])
            for oracle.mode,seed_value in cases:
                assert oracle.compare_world(lib,i,row,seed_value)
                results += 1
        assert results
        print(f'{version}: {results} seeded scenarios with complete visibility, regions and garrisons matched.',flush=True)


if __name__=='__main__': main()
