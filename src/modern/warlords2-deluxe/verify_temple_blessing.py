"""Compare the rebuilt Deluxe temple blessing helper with six original DOS releases."""
import argparse
import ctypes as ct
from pathlib import Path
import struct

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_DS
from verify_armies import Army, Ruin
from verify_assaults import far
from verify_first_turn import Opening
from verify_local_battle import install_local_packets
from verify_originals import EDITIONS
from verify_player import SavedPlayer
from verify_production import SEND, SavedSession


class TempleOracle:
    def __init__(self, edition, research, install, snapshots, library):
        self.opening = Opening(research, edition, install, None)
        dos = self.dos = self.opening.d
        dos.entries['occupiedSite'] = dos.entries['searchAlliedSite']
        dos.entries['visitSite'] = far(dos, 'occupiedSite', 0x151)
        dos.entries['siteAction'] = far(dos, 'visitSite', 0xf0)
        seg, ip = dos.entries['siteAction']
        opcode, displacement = struct.unpack('<Bh', dos.cpu.mem_read(dos.location('siteAction', 0x192), 3))
        assert opcode == 0xe8
        dos.entries['templeBless'] = seg, ip + 0x195 + displacement
        install_local_packets(self.opening)
        self.game = self.opening.gs
        self.tiles = self.opening.tile_ptr
        self.armies = self.tiles + 34944
        self.rng = self.opening.ds + dos.word(dos.location('rand', 6))
        group_ref = lambda offset: self.opening.ds + dos.word(dos.location('relocateSelectedArmies', offset))
        self.selected = group_ref(0x1b)
        self.group_mode = group_ref(0x3f)
        self.group = group_ref(0x53)
        sender_segment, sender_offset = far(dos, 'templeBless', 0x1c6)
        sender = 16 * sender_segment + sender_offset
        self.original_messages = []

        def record_army_update(*_):
            offset, segment = struct.unpack('<HH', dos.args(4))
            index, remainder = divmod(16 * segment + offset - self.armies, 22)
            assert remainder == 0 and 0 <= index < 1000
            self.original_messages.append(index)

        dos.cpu.hook_add(UC_HOOK_CODE, record_army_update, begin=sender, end=sender)
        self.sample = ((snapshots / edition / 'temple-enter.mem').read_bytes()
                       if snapshots is not None else self.prepare_position())
        self.temple = next(site for site, xy, _ in self.ruin_records(self.sample) if xy == (99, 63))
        self.bless = library.w2d_blessArmiesAtTemple
        self.bless.argtypes = [ct.POINTER(SavedSession), ct.c_int16]
        self.bless.restype = None

    def prepare_position(self):
        """Initialize the original caller's state with an independent party and map."""
        image = bytearray(self.dos.cpu.mem_read(0, 1 << 20))
        struct.pack_into('<H', image, self.game + 0x110, 1)
        layouts = ((10, 11, 2), (12, 13, 1), (14, 15, 1), (99, 63, 1), (20, 21, 1))
        struct.pack_into('<H', image, self.game + 0x80f, len(layouts))
        for site, (x, y, kind) in enumerate(layouts):
            record = self.game + 0x811 + 31 * site
            struct.pack_into('<hh', image, record, x, y)
            image[record + 24] = kind
            tile = self.tiles + 2 * (112 * y + x)
            image[tile:tile + 2] = b'\x0b\x11'

        party = (164, 163, 66, 62, 37, 2)
        strengths = (7, 7, 8, 8, 9, 5)
        movement = (11, 11, 1, 1, 19, 7)
        struct.pack_into('<H', image, self.game + 0x181, max(party) + 1)
        for index, strength, points in zip(party, strengths, movement):
            record = self.armies + 22 * index
            image[record:record + 22] = bytes(22)
            struct.pack_into('<hh', image, record, 99, 63)
            image[record + 4] = 28 if index == 2 else 9
            image[record + 5] = 1
            image[record + 7] = points
            image[record + 8] = strength
            image[record + 10] = 3
            image[record + 12] = 1
        image[self.game + 0x5e3 + 3] = (9 << 2) | 1
        struct.pack_into('<I', image, self.rng, 1058632175)

        segment, remainder = divmod(self.armies - 0x8880, 16)
        assert remainder == 0
        image[self.group_mode] = 1
        struct.pack_into('<HH', image, self.selected, 0x8880 + 22 * 2, segment)
        image[self.group:self.group + 32] = bytes(32)
        for slot, index in enumerate(party):
            struct.pack_into('<HH', image, self.group + 4 * slot, 0x8880 + 22 * index, segment)

        # The independent fixture has no SAGE string handle. Skip the original
        # formatter and dialog after all army updates have finished.
        presentation = self.dos.location('templeBless', 0x1e2)
        assert image[presentation:presentation + 2] == b'\x0b\xff'
        image[presentation:presentation + 3] = struct.pack('<Bh', 0xe9, 0x271 - 0x1e5)
        return bytes(image)

    def ruin_records(self, image):
        count = struct.unpack_from('<H', image, self.game + 0x80f)[0]
        for index in range(count):
            offset = self.game + 0x811 + 31 * index
            yield index, struct.unpack_from('<hh', image, offset), image[offset + 24]

    def army_index(self, image, address):
        offset, segment = struct.unpack_from('<HH', image, address)
        if not (offset or segment):
            return None
        index, remainder = divmod(16 * segment + offset - self.armies, 22)
        assert remainder == 0 and 0 <= index < 1000
        return index

    def compare(self, label, image, site):
        dos = self.dos
        dos.cpu.mem_write(0, bytes(image))
        dos.cpu.reg_write(UC_X86_REG_DS, self.opening.ds >> 4)
        dos.cpu.ctl_flush_tb()
        self.original_messages.clear()
        dos.run('templeBless', site, instruction_limit=1500000)
        original_messages = self.original_messages
        original = bytes(dos.cpu.mem_read(0, 1 << 20))

        state = (ct.c_uint8 * 12003).from_buffer_copy(image, self.game)
        tiles = (ct.c_uint8 * 34944).from_buffer_copy(image, self.tiles)
        units = (Army * 1000).from_buffer_copy(image, self.armies)
        records = list(self.ruin_records(image))
        ruins = (Ruin * len(records))()
        for index, (x, y), kind in records:
            ruins[index].position.x = x
            ruins[index].position.y = y
            ruins[index].kind = kind
        player, session = SavedPlayer(), SavedSession()
        player.state = ct.addressof(state)
        player.seed = struct.unpack_from('<I', image, self.rng)[0]
        session.player = ct.addressof(player)
        session.world.side = struct.unpack_from('<H', image, self.game + 0x110)[0]
        session.map.armies = units
        session.map.army_count = struct.unpack_from('<H', image, self.game + 0x181)[0]
        session.map.tiles = tiles
        session.map.ruins = ruins
        session.map.ruin_count = len(ruins)
        session.map.group_mode = image[self.group_mode]
        selected = self.army_index(image, self.selected)
        if selected is not None:
            session.map.selected = ct.pointer(units[selected])
        for slot in range(8):
            member = self.army_index(image, self.group + 4 * slot)
            if member is not None:
                session.map.group[slot] = ct.pointer(units[member])
        compiled_messages = []
        transmit = SEND(lambda _, command, index: compiled_messages.append((command, index)))
        session.p.send = transmit
        self.bless(ct.byref(session), site)
        assert original[self.game:self.game + len(state)] == bytes(state), (label, 'game state')
        assert original[self.tiles:self.tiles + len(tiles)] == bytes(tiles), (label, 'tiles')
        assert original[self.armies:self.armies + ct.sizeof(units)] == bytes(units), (label, 'armies')
        assert struct.unpack_from('<I', original, self.rng)[0] == player.seed, (label, 'random seed')
        assert compiled_messages == [(0x13, index) for index in original_messages], (label, original_messages, compiled_messages)
        return original

    def verify(self):
        blessed = self.compare('third temple arrival', self.sample, self.temple)
        self.compare('repeat Dark Temple visit', blessed, self.temple)
        member = bytearray(blessed)
        member[self.armies + 163 * 22 + 12] &= ~8
        self.compare('one new member at Dark Temple', member, self.temple)
        first = next(index for index, _, kind in self.ruin_records(blessed) if kind == 1)
        self.compare('the same party blessed at a different temple', blessed, first)
        solo = bytearray(self.sample)
        solo[self.group_mode] = 0
        self.compare('single-unit selection at Dark Temple', solo, self.temple)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('library', type=Path, help='Compiled Deluxe probe library')
    parser.add_argument('--research', type=Path, required=True, help='Private Warlords 2 research folder')
    parser.add_argument('--install', type=Path, required=True, help='Installed Deluxe game folder')
    parser.add_argument('--snapshots', type=Path, help='Optional per-release temple-enter captures')
    parser.add_argument('--edition', choices=EDITIONS)
    args = parser.parse_args()
    lib = ct.CDLL(str(args.library.resolve()))
    for version in (args.edition,) if args.edition else EDITIONS:
        TempleOracle(version, args.research, args.install, args.snapshots, lib).verify()
        print(f'{version}: five temple blessing comparisons passed')
