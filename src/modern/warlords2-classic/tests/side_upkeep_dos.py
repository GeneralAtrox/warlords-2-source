"""Compare city and site upkeep using the seven original Classic scenario maps."""

import argparse
import ctypes as ct
import hashlib
import struct
from pathlib import Path

from compare_dos import Point, WORD, VERSIONS
from gameplay_dos import CELLS, U8, U16, System, configure_game
from army_orders_dos import Selection
from army_movement_dos import Site, World
from search_dos import City, Rules
from turn_dos import Turn, TurnDOS, PT, Service


def compare_scenario(dos, lib, path):
    scenario = path.read_bytes()
    tiles = (U16 * CELLS).from_buffer_copy(path.with_suffix(".MAP").read_bytes())
    word = lambda offset: struct.unpack_from("<h", scenario, offset)[0]
    point = lambda offset: Point(*struct.unpack_from("<hh", scenario, offset))
    cities = (City * word(0x157B))()
    sites = (Site * word(0x80F))()
    classes = (U8 * 256).from_buffer_copy(scenario[0x710:0x810])
    for i in range(len(cities)):
        row = 0x157D + i * 65
        cities[i] = City(point(row), scenario[row + 21])
    for i in range(len(sites)):
        row = 0x811 + i * 31
        sites[i] = Site(point(row), scenario[row + 24], word(row + 27), word(row + 29))
    rules, system, selection, world, turn = Rules(), System(), Selection(), World(), Turn()
    rules.cities, rules.city_count = cities, len(cities)
    system.map.tiles, system.map.classes, system.search = tiles, classes, ct.addressof(rules)
    selection.system, world.selection, turn.world = (
        ct.pointer(system),
        ct.pointer(selection),
        ct.pointer(world),
    )
    world.tiles, world.sites, world.site_count = tiles, sites, len(sites)
    turn.hide_sites = word(0x11E)
    for i in range(8):
        turn.home[i], turn.capitol[i] = point(0x189 + 20 * i), point(0x193 + 20 * i)
        turn.active[i] = word(0x137 + 2 * i)
    # All globals consumed by this comparison are initialized from the supplied scenario.
    for offset, length in (
        (0x11E, 2),
        (0x137, 16),
        (0x189, 7 * 20 + 14),
        (0x710, 256),
        (0x80F, 2 + len(sites) * 31),
        (0x157B, 2 + len(cities) * 65),
    ):
        dos.cpu.mem_write(dos.map_data + offset, scenario[offset : offset + length])
    dos.cpu.mem_write(dos.tile_base, bytes(tiles))
    dos.cpu.mem_write(dos.owned, bytes(turn.cities_owned))
    dos.site_positions = [(site.position.x, site.position.y) for site in sites]
    seen = []
    turn.service = Service(lambda _, event, arg: seen.append((event, arg)) or 0)
    for side in range(8):
        dos.turn_events = []
        seen.clear()
        dos.run("updateSiteTiles", side)
        lib.w2c_updateSiteTiles(ct.byref(turn), side)
        dos.run("repositionCapitol", side)
        lib.w2c_repositionCapitol(ct.byref(turn), side)
        identity = dos.version, path.parent.name, side
        assert bytes(tiles) == dos.cpu.mem_read(dos.tile_base, 2 * CELLS), (identity, "tile IDs and flags")
        assert seen == dos.turn_events, (identity, "redraws")
        assert bytes(turn.cities_owned) == dos.cpu.mem_read(dos.owned, 16), (identity, "city counts")
        for i in range(8):
            assert bytes(turn.home[i]) == dos.cpu.mem_read(dos.map_data + 0x189 + 20 * i, 4), (
                identity,
                "home",
                i,
            )
            assert bytes(turn.capitol[i]) == dos.cpu.mem_read(dos.map_data + 0x193 + 20 * i, 4), (
                identity,
                "capitol",
                i,
            )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("library", type=Path)
    parser.add_argument("research", type=Path)
    parser.add_argument(
        "install", type=Path, help="Classic scenario parent directory containing TUTORIA and DRAGON"
    )
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    lib = ct.CDLL(str(args.library.resolve()))
    configure_game(lib)
    for function in (lib.w2c_updateSiteTiles, lib.w2c_repositionCapitol):
        function.argtypes, function.restype = [PT, WORD], None
    names = ("TUTORIA", "DRAGON", "ERYTHEA", "HADESHA", "ISLADIA", "RANDOM", "SORCERY")
    for version, (directory, digest) in VERSIONS.items():
        binary = (args.research / "references/local-builds" / directory / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(binary).hexdigest() == digest
        dos = TurnDOS(binary, version, args.research / "decompilation" / ("classic-" + version))
        for name in names:
            compare_scenario(dos, lib, args.install / name / (name + ".SCN"))
        print(f"Classic {version}: city and site upkeep matched for eight sides on seven original maps.")
