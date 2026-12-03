"""Execute the original Classic map click that changes a city's production delivery."""

import argparse
import ctypes as ct
import hashlib
from pathlib import Path
import struct

from compare_dos import Point, VERSIONS, WORD
from gameplay_dos import CELLS, U8
from overlay_dos import load_overlay
from production_dos import Round
from turn_dos import Item, PT, TurnDOS


ENTRIES = {
    "1.02": (0x7087, 0x828E),
    "1.02a": (0x7054, 0x8287),
    "1.11": (0x7312, 0x8637),
}


def compare(lib, binary, edition, analysis, scenario):
    dos = TurnDOS(binary, edition, analysis)
    city_menu, lookup = ENTRIES[edition]
    for name, segment, ip in (("deliveryClick", city_menu, 0x28B),
                              ("vectorDonors", city_menu, 0x410),
                              ("deliveryDestination", lookup, 0x651)):
        dos.entries[name] = segment - 0x1000, ip
        load_overlay(dos, binary, analysis, name)

    entry = dos.location("deliveryClick")
    for offset in (0x4F, 0x167, 0x171, 0x177, 0x17C):
        # Leave destination lookup, actual distance, standard test, and donor counting intact.
        dos.cpu.mem_write(dos.far_target(entry + offset), b"\xcb")
    assert dos.cpu.mem_read(entry + 0x5A, 2) == b"\x8b\x1e"
    dos.cpu.mem_write(dos.ds * 16 + dos.word(entry + 0x5C), struct.pack("<h", 0))
    assert dos.cpu.mem_read(entry + 0x22, 2) == b"\x83\x3e"
    tool = dos.ds * 16 + dos.word(entry + 0x24)

    cases = (
        (1, (40, 20), False, 0, 2, -1, 0),  # Fresh production with the delivery tool active.
        (1, (41, 20), False, 0, 1, -1, 2),  # Closer hostile city is ignored.
        (1, (40, 20), False, 3, 1, -1, 2),  # Fourth producer is accepted.
        (1, (40, 20), False, 4, 1, -2, 2),  # Full destination retains prior vector.
        (1, (40, 20), False, 0, 0, -1, 2),  # Stopped production stays stopped.
        (0, (20, 20), False, 4, 1, 1, 2),   # Source cancels even with four incoming orders.
        (102, (50, 20), True, 0, 1, 1, 2),  # Planted standard uses its sentinel.
        (1, (45, 20), True, 0, 1, -1, 2),    # Equal distances favor the city.
        (1, (50, 20), False, 0, 1, -1, 2),   # A ground item without its flag is ignored.
        (102, (50, 20), True, 4, 1, 1, 2),  # Standard also has a four-producer limit.
        (1, (40, 20), False, 0, 1, -1, 1),   # Shift-click is the same command.
    )
    for expected, tile, flag, count, time, prior, mode in cases:
        r = Round(dos, scenario, "shipped")
        coords = [(20, 20), (40, 20), (41, 20), (5, 4), (6, 4), (7, 4), (8, 4)]
        for i, (city, queue) in enumerate(zip(r.cities, r.queues)):
            row = 0x157D + 65 * i
            city.owner = 2 if i < len(coords) and i != 2 else 3
            if i < len(coords):
                city.position = Point(*coords[i])
            struct.pack_into("<2h", r.source, row, city.position.x, city.position.y)
            r.source[row + 21] = city.owner
            queue.vectoring = 0
            queue.target = Point(-1, -1)
        source = r.queues[0]
        source.current, source.remaining = source.units[0], time
        source.time[0] = 2
        r.source[0x157D + 26] = source.time[0]
        source.vectoring = int(prior != -1)
        source.target = r.cities[prior].position if prior >= 0 else Point(prior, prior)
        for donor in r.queues[3:3 + count]:
            donor.vectoring = 1
            donor.target = Point(-2, -2) if expected >= 100 else r.cities[expected].position
        r.update_city_image()
        dos.cpu.mem_write(dos.map_data + 0x157D, bytes(r.source[0x157D:0x157D + 65 * r.n]))

        items = (Item * 8)()
        items[2].location, items[2].x, items[2].y = 1, 50, 20
        r.turn.economy.items = items
        overlay = (U8 * CELLS)()
        overlay[20 * 112 + 50] = 0x40 if flag else 0
        r.rules.visibility = overlay
        dos.cpu.mem_write(dos.visible, bytes(overlay))
        dos.cpu.mem_write(dos.map_data + 0xCE9 + 29 * 2 + 22, struct.pack("<Bhhh", 1, 0, 50, 20))

        click = Point(*tile)
        assert dos.run("deliveryDestination", *tile) == expected, (edition, tile, flag)
        assert lib.w2c_deliveryDestinationAt(ct.byref(r.turn), click) == expected
        dos.cpu.mem_write(0x417, bytes((mode == 1,)))
        dos.cpu.mem_write(tool, struct.pack("<h", mode == 0))
        dos.run("deliveryClick", *tile, mode or 1)
        lib.w2c_handleCityDeliveryClick(ct.byref(r.turn), 0, click)
        result = -1 if expected == 0 else expected
        if time < 1 or (count == 4 and expected != 0):
            result = prior
        if 0 <= result < 100:
            target = r.cities[result].position
        else:
            marker = -1 if result == -1 else -2
            target = Point(marker, marker)
        assert source.vectoring == (result != -1) and bytes(source.target) == bytes(target)
        r.check((edition, expected, flag, count, time, mode))
    print(edition, len(cases), "original delivery clicks and destination lookups matched")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for argument in ("library", "research", "scenario"):
        parser.add_argument(argument, type=Path)
    args = parser.parse_args()
    lib = ct.CDLL(str(args.library.resolve()))
    lib.w2c_deliveryDestinationAt.argtypes = [PT, Point]
    lib.w2c_deliveryDestinationAt.restype = WORD
    lib.w2c_handleCityDeliveryClick.argtypes = [PT, WORD, Point]
    lib.w2c_handleCityDeliveryClick.restype = None
    for edition, (directory, digest) in VERSIONS.items():
        binary = (args.research / "references/local-builds" / directory / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(binary).hexdigest() == digest
        compare(lib, binary, edition, args.research / "decompilation" / f"classic-{edition}", args.scenario)
