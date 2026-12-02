"""Compare terrain construction and routes on the user's original Classic maps."""
import argparse
import ctypes as ct
import hashlib
from pathlib import Path
import struct

from compare_dos import Cache, Move, Point, PATH, MOVE, CACHE, START, STACK, guarded, ptr, VERSIONS
from gameplay_dos import (CELLS, U8, U16, WORD, Distance, System, TileMap, PS, TERRAIN,
                          WEIGHTS, configure_game)
from search_dos import SearchDOS, City, Rules


def test_scenario(lib, dos, version, scenario_path, side, status):
    # SCN fields are at the offsets actually addressed by the DOS functions.
    scn = scenario_path.read_bytes()
    city_count = struct.unpack_from("<H", scn, 0x157b)[0]
    assert 0 < city_count <= 100, scenario_path
    cities = (City * city_count)()
    for i in range(city_count):
        p = 0x157d + i * 65
        cities[i] = City(Point(*struct.unpack_from("<hh", scn, p)), scn[p + 21])
    tiles = (U16 * CELLS).from_buffer_copy(scenario_path.with_suffix(".MAP").read_bytes())
    overlay = (U8 * CELLS).from_buffer_copy(scenario_path.with_suffix(".RD").read_bytes())
    classes = (U8 * 256).from_buffer_copy(scn[0x710:0x810])
    assert max(classes[t & 255] for t in tiles) < 12
    random_table = 0x1e2 if version == "1.11" else 0x1e0
    random_cost = (WORD * 12).from_buffer_copy(dos.cpu.mem_read(16 * dos.ds + random_table, 24))
    costs = (WORD * 12).from_buffer_copy(dos.cpu.mem_read(dos.cost_base, 24))
    cache, move = Cache(), Move()
    terrain, weights = (U8 * CELLS)(), (WORD * CELLS)()
    target = cities[0].position
    move.to = Point(target.x, target.y)
    move.origin = Point(target.x + (5 if target.x < 100 else -5),
                        target.y + (3 if target.y < 140 else -3))
    move.status = status
    def distance(x, y, xx, yy):
        return max(abs(x - xx), abs(y - yy))
    metric = Distance(distance)
    dos.memory(cache, move, 1, distance, terrain, weights)
    dos.cpu.mem_write(dos.tile_base, bytes(tiles))
    dos.cpu.mem_write(dos.class_base, bytes(classes))
    dos.cpu.mem_write(dos.visible, bytes(overlay))
    dos.cpu.mem_write(dos.city_count, scn[0x157b:0x157d + city_count * 65])
    dos.cpu.mem_write(dos.side, struct.pack("<h", side))
    dos.cpu.mem_write(dos.hidden, bytes(2))
    dos.cpu.mem_write(dos.city_flag, bytes(2))
    dos.cpu.mem_write(16 * STACK + 0xfdfc, bytes(2))
    dos.headings, dos.scans, dos.prepares, dos.port_calls, dos.computer_turn = [], 0, 0, 0, 0
    rules = Rules()
    rules.edition = int(version == "1.11")
    rules.current_side, rules.cities, rules.city_count = side, cities, city_count
    rules.visibility, rules.random_move_cost = overlay, random_cost
    system = System()
    system.ready, system.distance = 1, metric
    system.cache, system.weights, system.terrain = ct.pointer(cache), weights, terrain
    system.map = TileMap(tiles, classes, costs)
    system.search = ct.addressof(rules)
    name = (version, scenario_path.stem, side, status)

    for phase, (player, forced) in enumerate(((side, 1), (side, 0), ((side + 1) % 15, 0), (side, 0))):
        # On the second call the unforced same-side shortcut must preserve this sentinel.
        if phase == 1:
            terrain[0] = 241
            dos.cpu.mem_write(ptr(TERRAIN), bytes((241,)))
        dos.run("setTerrain", player, forced, instruction_limit=8000000)
        lib.w2c_setTerrain(ct.byref(system), player, forced)
        original = dos.cpu.mem_read(ptr(TERRAIN), CELLS)
        if bytes(terrain) != original:
            diffs = [(divmod(i,156), x, y) for i,(x,y) in enumerate(zip(terrain,original)) if x != y]
            raise AssertionError((name, "terrain", forced, diffs[:8]))
        if phase == 1:
            assert terrain[0] == 241, name
    assert rules.random_map == dos.word(dos.random) == (side == 14), name
    # Keep the generated map in memory and enter the pathfinder.
    dos.cpu.mem_write(16 * STACK + 0xfdfc, bytes(2))
    observed = dos.run("testMovement", START, MOVE, instruction_limit=15000000)
    result = lib.w2c_testMovement(ct.byref(system), ct.byref(move))
    assert observed == result, name
    assert bytes(terrain) == dos.cpu.mem_read(ptr(TERRAIN), CELLS), name
    assert bytes(weights) == dos.cpu.mem_read(ptr(WEIGHTS), 2 * CELLS), name
    assert bytes(move)[:12] == dos.cpu.mem_read(ptr(MOVE), 12), name
    assert bytes(move.path) == dos.cpu.mem_read(ptr(PATH), 200), name
    assert guarded(bytes(cache)) == dos.cpu.mem_read(16 * CACHE, ct.sizeof(cache) + 2 * START), name
    return int(result != 0)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("library", type=Path)
    parser.add_argument("research", type=Path)
    parser.add_argument("install", type=Path, help="classic game directory containing TUTORIA and DRAGON")
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    names = ("TUTORIA", "DRAGON", "ERYTHEA", "HADESHA", "ISLADIA", "RANDOM", "SORCERY")
    maps = [args.install / n / (n + ".SCN") for n in names]
    digest = hashlib.sha256()
    for path in maps:
        for ext in (".MAP", ".RD", ".SCN"):
            digest.update(path.with_suffix(ext).read_bytes())
    print("Scenario input collection SHA-256:", digest.hexdigest())
    lib = ct.CDLL(str(args.library.resolve()))
    configure_game(lib)
    lib.w2c_setTerrain.argtypes, lib.w2c_setTerrain.restype = [PS, WORD, WORD], None
    for version, (directory, digest) in VERSIONS.items():
        binary = (args.research / "references/local-builds" / directory / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(binary).hexdigest() == digest
        dos = SearchDOS(binary, version, args.research / "decompilation" / ("classic-" + version))
        results = [test_scenario(lib, dos, version, path, side, status)
                   for path in maps for side in (0, 3, 14) for status in (0, 1, 2)]
        print(f"Classic {version}: {len(maps)} maps, {len(results)*4} terrain comparisons, "
              f"{len(results)} route comparisons ({sum(results)} reachable).")
