"""Replay formation target reviews against each original Deluxe executable."""
import argparse
import ctypes as ct
from pathlib import Path
import struct

from unicorn.x86_const import UC_X86_REG_DS
from verify_assaults import CityRecord
from verify_originals import DATA, EDITIONS, Original
from verify_player import SavedPlayer
from verify_production import SavedSession


def verify(research, edition, library):
    dos = Original(research, edition, checksum_and_fade_services=False)
    segment, ip = dos.entries['refreshAssaultTargets']
    address = segment * 16 + ip
    code = bytes(dos.cpu.mem_read(address, 531))
    assert code[0x15:0x17] == b'\xc4\x1e' and code[0x66] == 0xb8
    ds = dos.cpu.reg_read(UC_X86_REG_DS) * 16
    plan_ptr = ds + struct.unpack_from('<H', code, 0x17)[0]
    game = 16 * struct.unpack_from('<H', code, 0x67)[0]
    opcode, ip, segment = struct.unpack_from('<BHH', code, 0xa8)
    assert opcode == 0x9a
    reader = bytes(dos.cpu.mem_read(segment * 16 + ip, 0x85))
    assert reader[0x1e:0x20] == b'\xc4\x1e'
    routes_ptr = ds + struct.unpack_from('<H', reader, 0x20)[0]
    # Execute the reader once to initialize its built-in route table pointer.
    dos.entries['readRallyNeighbors'] = segment, ip
    dos.run('readRallyNeighbors', 0, 0, 0, 0, 0, 0)
    offset, segment = struct.unpack('<HH', dos.cpu.mem_read(routes_ptr, 4))
    routes = segment * 16 + offset
    dos.cpu.mem_write(plan_ptr, struct.pack('<HH', 0, DATA // 16))

    refresh = library.w2d_refreshAssaultTargets
    refresh.argtypes = [ct.POINTER(SavedSession), ct.c_void_p]
    refresh.restype = ct.c_int
    cities = (CityRecord * 16)()
    session, player = SavedSession(), SavedPlayer()
    session.player = ct.addressof(player)
    session.world.side = 0
    session.game.n = len(cities)
    session.game.cities = cities
    checked = 0
    for initial in ((), (1,), (2, 4, 7), (1, 2, 3, 4, 5, 6)):
        for neighbors in ((), (1, 3), (1, 1, 3, 8), (9, 8, 7, 6, 5, 4)):
            for captured in ((), (1,), (2, 4, 7), tuple(range(1, 16))):
                for i, city in enumerate(cities):
                    city.data[21] = 0 if i == 0 or i in captured else 2
                    dos.cpu.mem_write(game + 0x157d + 65*i + 21, bytes([city.data[21]]))
                plan = bytearray(1068)
                struct.pack_into('<h', plan, 0x46, 4)
                plan[0x11e + 7] = 1
                formation = 0x24c + 0x5c
                struct.pack_into('<3h', plan, formation, 1, 2, 0)
                struct.pack_into('<6h', plan, formation+0xe, *(initial + (-1,)*(6-len(initial))))
                struct.pack_into('<6h', plan, formation+0x26, 8, 17, 23, 23, 2, 0)
                player.city_routes[:6] = neighbors + (255,)*(6-len(neighbors))
                player.city_routes[600:606] = (8, 5, 23, 24, 0, 17)
                dos.cpu.mem_write(routes, bytes(player.city_routes))
                dos.cpu.mem_write(DATA, bytes(plan))
                expected, _ = dos.run('refreshAssaultTargets', 1)
                native = (ct.c_uint8 * len(plan)).from_buffer(plan)
                player.plans = ct.addressof(native)
                actual = refresh(ct.byref(session), ct.byref(native, formation))
                assert expected == actual and dos.cpu.mem_read(DATA, len(plan)) == plan, (
                    edition, initial, neighbors, captured, expected, actual)
                checked += 1
    print(f'{edition}: {checked} target-list and distance-table comparisons passed')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('research', type=Path)
    parser.add_argument('library', type=Path)
    args = parser.parse_args()
    library = ct.CDLL(str(args.library.resolve()))
    for edition in EDITIONS:
        verify(args.research, edition, library)
