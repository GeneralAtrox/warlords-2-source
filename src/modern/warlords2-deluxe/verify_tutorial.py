"""Observe original tutorial pages, including DOS text-table filename resolution."""
import ctypes as ct
import struct

from verify_originals import STACK
from verify_new_scenario import ScenarioOracle, far
from verify_player import entry

TUTORIAL_PAGE=ct.CFUNCTYPE(None,ct.c_void_p,ct.c_int)


class TutorialTrace:
    def __init__(self,oracle):
        self.oracle=oracle
        d=oracle.d
        self.original,self.expected=[],[]
        self.callback=TUTORIAL_PAGE(lambda _,page:self.expected.append(page))
        path=oracle.install/'TEXT/FILE.TEX'
        if not path.exists(): path=oracle.install/'text/file.tex'
        text=path.read_bytes()
        word=lambda at:struct.unpack_from('<H',text,at)[0]
        group=word(2+25*2)
        self.names=[text[word(group+4+2*i)+2:].split(b'\0',1)[0] for i in range(word(group+2))]
        assert len(self.names)==11
        d.entries['lookupPage']=far(d,'setupDialog',0xb95-0xaea)
        d.entries['showPage']=far(d,'setupDialog',0xba1-0xaea)
        messages=path.with_name('STRING.TEX')
        if not messages.is_file(): messages=path.with_name('string.tex')
        resources=(text,messages.read_bytes())
        handles=oracle.ds+d.word(d.location('lookupPage',0x282+2-0x141))
        d.cpu.mem_write(handles,struct.pack('<H',0))
        d.cpu.mem_write(handles+6,struct.pack('<H',1))
        # The setup calls FILE.TEX; the adjacent global handle names STRING.TEX.
        file_handle=oracle.ds+d.word(d.location('setupDialog',0xb91+2-0xaea))
        d.cpu.mem_write(file_handle-2,struct.pack('<HH',1,0))
        # Original RAM mode strips the leading size word. Supply its resident EMS view.
        pointer=oracle.ds+d.word(d.location('lookupPage',0x28c+2-0x141))
        lookup_start=d.location('lookupPage')
        def map_table(*_):
            handle,=struct.unpack('<H',d.args(2))
            d.cpu.mem_write(STACK+0x400,resources[handle][2:])
            d.cpu.mem_write(pointer,struct.pack('<HH',0x400,STACK>>4))
        d.patch_call('lookupPage',0x286-0x141,map_table)
        def show(*_):
            group,offset,segment=struct.unpack('<3H',d.args(6))
            assert group==6
            path=bytes(d.cpu.mem_read(16*segment+offset,32)).split(b'\0')[0]
            self.original.append(self.names.index(path))
        d.patch_call('setupDialog',0xba1-0xaea,show)
        # The simpler chooser check suppresses string lookup while drawing its controls.
        assert d.cpu.mem_read(lookup_start,1) in (b'\xcb',b'\x55')
        d.cpu.mem_write(lookup_start,b'\x55')
        d.cpu.ctl_remove_cache(lookup_start,lookup_start+1)

    def compare(self):
        assert self.original==self.expected,(self.original,self.expected)

    def selected(self):
        o=self.oracle
        d=o.d
        entry(d,o.rows,'selectionEvent',0x19f,451)
        # The direct army selector has already run. Resume its UI event after painting.
        d.cpu.mem_write(d.location('selectionEvent',8),b'\xe9'+struct.pack('<h',0x1ee-0x1aa))
        d.run('selectionEvent')


def verify_welcome(research,version,install,lib,index,record):
    oracle=ScenarioOracle(research,version,install)
    trace=TutorialTrace(oracle)
    # The ordinary chooser opens the welcome page before accepting the tutorial settings.
    oracle.compare(lib,index,record)
    assert trace.original==[8]
