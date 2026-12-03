"""Execute the Deluxe new-game strategy allocator, side resets and battle observer."""
import ctypes as ct
import struct
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX
from verify_assaults import far
from verify_originals import STACK

PLAN_BYTES = 1068
PLAN_BASE = STACK + 0xb500


class StrategicOpening:
    def __init__(self, opening):
        self.o=opening
        d=opening.d
        d.entries['resetPlans']=far(d,'acceptSettings',0x14ae-0x12cc)
        at=d.location('resetPlans')
        # The shorter scenario-file comparison stopped at this game subsystem.
        d.cpu.mem_write(at,b'\x55')
        sg,ip=d.entries['resetPlans']
        near=d.location('resetPlans',0xe)
        assert d.cpu.mem_read(near,1)==b'\xe8'
        d.entries['planAlloc']=(sg,ip+0x11+struct.unpack('<h',d.cpu.mem_read(near+1,2))[0])
        d.entries['resetPlan']=far(d,'resetPlans',0x2c)
        self.active=opening.ds+d.word(d.location('resetPlans',6))
        self.ptrs=opening.ds+d.word(d.location('planAlloc',0x28))
        self.side_calls=[]
        self.dice=[]
        self.seed_before=self.seed_after=None
        self.between=False
        self.allocations=0
        def allocate(cpu,*_):
            if struct.unpack('<I',d.args(4))[0]!=PLAN_BYTES: return
            side=7-self.allocations
            assert side>=0
            self.allocations+=1
            cpu.reg_write(UC_X86_REG_AX,0xb500+side*PLAN_BYTES)
            cpu.reg_write(UC_X86_REG_DX,STACK>>4)
        d.patch_call('planAlloc',0x15,allocate)
        def side(*_): self.side_calls.append(struct.unpack('<H',d.args(2))[0])
        where=d.location('resetPlan')
        d.cpu.hook_add(UC_HOOK_CODE,side,begin=where,end=where)
        def roll(*_):
            if self.between: self.dice.append(struct.unpack('<3h',d.args(6)))
        where=d.location('xDice')
        d.cpu.hook_add(UC_HOOK_CODE,roll,begin=where,end=where)
        rng=opening.ds+d.word(d.location('rand',6))
        def begin(*_):
            self.between=True
            self.seed_before=struct.unpack('<I',d.cpu.mem_read(rng,4))[0]
        def done(*_):
            self.between=False
            self.seed_after=struct.unpack('<I',d.cpu.mem_read(rng,4))[0]
        d.cpu.hook_add(UC_HOOK_CODE,begin,begin=at,end=at)
        where=d.location('mainMap')
        d.cpu.hook_add(UC_HOOK_CODE,done,begin=where,end=where)
        d.cpu.mem_write(PLAN_BASE,bytes(8*PLAN_BYTES))
        d.cpu.ctl_flush_tb()

    def compare(self,plans):
        d=self.o.d
        assert self.allocations==8 and self.side_calls==list(range(7,-1,-1)),(self.allocations,self.side_calls)
        assert len(self.dice)==24 and all(n==1 and add==0 for n,_,add in self.dice)
        assert self.seed_before==(self.o.clock_seconds & 65535)
        seed=self.seed_before
        for _ in range(24): seed=(0x015a4e35*seed+1)&0xffffffff
        assert self.seed_after==seed
        assert d.word(self.active)==1
        for i in range(8):
            off,seg=struct.unpack('<HH',d.cpu.mem_read(self.ptrs+4*i,4))
            assert seg*16+off==PLAN_BASE+i*PLAN_BYTES
            raw=ct.string_at(plans+i*PLAN_BYTES,PLAN_BYTES)
            original=bytes(d.cpu.mem_read(seg*16+off,PLAN_BYTES))
            assert raw==original,(i,[(hex(j),a,b) for j,(a,b) in enumerate(zip(raw,original)) if a!=b][:16])

    def compare_reset_inputs(self):
        """Reset already-used plans, four optional flag states and all difficulty branches."""
        o=self.o
        d=o.d
        ptr=ct.c_void_p
        seedptr=ct.POINTER(ct.c_uint32)
        fn=o.lib.w2d_resetComputerPlan
        fn.argtypes=[ptr,ptr,ct.c_int,seedptr]
        level_fn=o.lib.w2d_setComputerDifficulty
        level_fn.argtypes=[ptr,ct.c_int,seedptr]
        code=d.location('resetPlan',0xa68-0x919)
        sg,ip=d.entries['resetPlan']
        assert d.cpu.mem_read(code,1)==b'\xe8'
        d.entries['difficulty']=(sg,ip+0xa68-0x919+3+struct.unpack('<h',d.cpu.mem_read(code+1,2))[0])
        current=o.ds+d.word(d.location('resetPlan',0x923-0x919))
        d.cpu.mem_write(current,struct.pack('<HH',0xb500+3*PLAN_BYTES,STACK>>4))
        rng=o.ds+d.word(d.location('rand',6))
        plan_at=PLAN_BASE+3*PLAN_BYTES
        pattern=bytes((19*i+7)&255 for i in range(PLAN_BYTES))
        state=(ct.c_uint8*12003).from_buffer_copy(d.cpu.mem_read(o.gs,12003))
        bank=(ct.c_uint8*PLAN_BYTES)()
        for i,level in enumerate((-1,0,1,2,3)):
            for n in (0,1,100):
                for flags in range(4):
                    seed=ct.c_uint32(0x8000ff00+i+2*n+flags)
                    d.cpu.mem_write(rng,struct.pack('<I',seed.value))
                    ct.memmove(bank,pattern,len(pattern))
                    d.cpu.mem_write(plan_at,pattern)
                    for at,val in [(0x157b,n),(0xd6,int(level>=0)),(0xc6,level),(0x124,flags&1),(0x128,flags&2)]:
                        buf=struct.pack('<h',val)
                        state[at:at+2]=buf
                        d.cpu.mem_write(o.gs+at,buf)
                    d.run('resetPlan',3)
                    fn(bank,state,3,ct.byref(seed))
                    assert bytes(bank)==d.cpu.mem_read(plan_at,PLAN_BYTES)
                    assert seed.value==struct.unpack('<I',d.cpu.mem_read(rng,4))[0]
            d.cpu.mem_write(plan_at,pattern)
            ct.memmove(bank,pattern,len(pattern))
            seed=ct.c_uint32(0x11223344)
            d.cpu.mem_write(rng,struct.pack('<I',seed.value))
            d.run('difficulty',level)
            level_fn(bank,level,ct.byref(seed))
            assert bytes(bank)==d.cpu.mem_read(plan_at,PLAN_BYTES)
            assert seed.value==struct.unpack('<I',d.cpu.mem_read(rng,4))[0]


def install_saved_plans(o):
    # 7ee9:05d8 reads roads, visibility and two little-endian long sizes
    # followed by their low-word-sized payloads; 73a3:0fee then reads the banks.
    d=o.d
    pos=86+12003+56944+2*17472
    for _ in range(2): pos+=4+struct.unpack_from('<H',o.payload,pos)[0]
    records=o.payload[pos:pos+8*PLAN_BYTES]
    assert pos==115591 and len(records)==8*PLAN_BYTES
    assert records==ct.string_at(o.player.plans,len(records))
    sg,ip=d.entries['observeBattle']
    at=d.location('observeBattle',0xb89-0xab2)
    assert d.cpu.mem_read(at,1)==b'\xe8'
    d.entries['getPlan']=(sg,ip+(0xb89-0xab2)+3+struct.unpack('<h',d.cpu.mem_read(at+1,2))[0])
    active=o.ds+d.word(d.location('observeBattle',0xac6-0xab2))
    table=o.ds+d.word(d.location('getPlan',0x6b6-0x699))
    d.cpu.mem_write(active,b'\x01\x00')
    for side in range(8):
        d.cpu.mem_write(table+side*4,struct.pack('<HH',0xb500+side*PLAN_BYTES,STACK>>4))
    d.cpu.mem_write(PLAN_BASE,records)

def compare_saved_plans(o):
    actual=ct.string_at(o.player.plans,8*PLAN_BYTES)
    original=bytes(o.d.cpu.mem_read(PLAN_BASE,len(actual)))
    assert actual==original,[(i,a,b) for i,(a,b) in enumerate(zip(actual,original)) if a!=b][:12]

def complete_save_reader(d,ds):
    """Continue the actual retail save loader through AI records and the route table."""
    d.entries['readSavedPlans']=far(d,'loadSave',0x94c-0x5d8)
    d.entries['getPlan']=far(d,'readSavedPlans',0x10)
    active=ds+d.word(d.location('getPlan',5))
    table=ds+d.word(d.location('getPlan',0x6b6-0x699))
    d.cpu.mem_write(active,b'\1\0')
    for side in range(8):
        d.cpu.mem_write(table+4*side,struct.pack('<HH',0xb500+side*PLAN_BYTES,STACK>>4))
    # The EMS manager maps visibility and the two exported history streams.
    d.cpu.mem_write(ds+d.word(d.location('loadSave',0x821-0x5d8)),struct.pack('<HH',0x4400,STACK>>4))
    d.cpu.mem_write(ds+d.word(d.location('loadSave',0x83e-0x5d8)),struct.pack('<HH',0x800,STACK>>4))
    for displacement in [0x812,0x834,0x87a,0x884,0x8a4,0x8af,0x939]:
        d.patch_call('loadSave',displacement-0x5d8,lambda *_:None)
    d.patch_call('readSavedPlans',0x103b-0xfee,lambda *_:None)
    # Return immediately after the genuine reader comes back with all nine records.
    assert d.cpu.mem_read(d.location('loadSave',0x952-0x5d8),1)==b'\x6a'
    d.cpu.mem_write(d.location('loadSave',0x952-0x5d8),b'\xcb')
