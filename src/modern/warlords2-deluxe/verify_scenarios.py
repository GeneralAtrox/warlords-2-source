"""Run the original Deluxe pathfinder and the native C library on local installed scenario maps."""
import argparse
import ctypes as ct
import hashlib
from pathlib import Path
import struct

from unicorn.x86_const import UC_X86_REG_DS
from verify_gameplay import (CELLS, City, EDITIONS, Finder, Gameplay, I16, M, Move, Point, Table, U8,
                             configure, native_library)
from verify_legality import WorldOracle


def load_scenario(o, path):
    scn = path.read_bytes()
    count = struct.unpack_from("<H", scn, 0x157b)[0]
    assert 0 < count <= 100, path
    cities = (City*count)()
    for i, city in enumerate(cities):
        pos = 0x157d + i*65
        city.position = Point(*struct.unpack_from("<2h", scn, pos))
        city.owner = scn[pos+21]
        assert 0 <= city.position.x < 111 and 0 <= city.position.y < 155, path
    raw_tiles = path.with_suffix(".MAP").read_bytes()[:2*CELLS]
    flags = path.with_suffix(".RD").read_bytes()
    assert len(raw_tiles) == 2*CELLS and len(flags) == CELLS, path
    classes = (ct.c_int8*256).from_buffer_copy(scn[0x710:0x810])
    assert all(0 <= classes[t] < 12 for t in raw_tiles[::2]), path
    o.dos.cpu.mem_write(o.dos.map_base, raw_tiles)
    o.dos.cpu.mem_write(o.flags_at, flags)
    o.dos.cpu.mem_write(o.dos.classes, bytes(classes))
    o.dos.cpu.mem_write(o.count_at, scn[0x157b:0x157d+count*65])
    tiles = (U8*65536).from_buffer_copy(o.dos.cpu.mem_read(o.dos.map_base,65536))
    o.table = Table(tiles, classes, o.costs)
    o.flags, o.cities = (U8*CELLS).from_buffer_copy(flags), cities


def route(o, lib, player, status):
    f, finder = o.frame(), Finder()
    dest = o.cities[0].position
    start = Point(dest.x + (5 if dest.x<100 else -5), dest.y + (3 if dest.y<140 else -3))
    move = Move(start, dest, 0, status)
    finder.search.port_penalty = 12
    finder.world.terrain_player, finder.world.side = -1, 0
    o.prepare_world(finder,f,move)
    o.dos.run("setTerrain",player,1,instruction_limit=10000000)
    lib.w2d_setTerrain(ct.byref(finder),player,1)
    o.compare_world(finder,f,move)
    result,_ = o.dos.run("testMovement",*M,instruction_limit=20000000)
    assert result == lib.w2d_testMovement(ct.byref(finder),ct.byref(move))
    o.compare_world(finder,f,move)
    return int(bool(result))


if __name__ == "__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("library",type=Path)
    parser.add_argument("--research",type=Path,required=True)
    parser.add_argument("--install",type=Path,required=True,help="Deluxe installation containing SCENARIO")
    args=parser.parse_args()
    if not __debug__: raise SystemExit("Run Python without -O to enable the comparisons.")
    paths=sorted((args.install/"SCENARIO").glob("*/*.SCN"))
    if not paths: raise SystemExit("No scenario maps found.")
    digest=hashlib.sha256()
    for p in paths:
        for ext in (".MAP",".RD",".SCN"): digest.update(p.with_suffix(ext).read_bytes())
    print(f"{len(paths)} scenarios; input SHA-256 {digest.hexdigest()}",flush=True)
    lib=native_library(args.library)
    configure(lib)
    for version in EDITIONS:
        dos=Gameplay(args.research,version)
        dos.setup()
        costs=bytes(dos.cpu.mem_read(dos.cost_table,24))
        # WorldOracle also supplies synthetic tests. Retain this release's shipped costs here.
        original_random=dos.cpu.reg_read(UC_X86_REG_DS)*16+dos.word(dos.location("setTerrain",0xa8))
        random_costs=bytes(dos.cpu.mem_read(original_random,24))
        o=WorldOracle(dos)
        o.costs=(I16*12).from_buffer_copy(costs)
        o.random_costs=(I16*12).from_buffer_copy(random_costs)
        dos.cpu.mem_write(dos.cost_table,costs)
        dos.cpu.mem_write(o.random_cost_at,random_costs)
        successes=0
        for p in paths:
            load_scenario(o,p)
            for player,status in ((0,1),(0,2),(14,1)):
                try: successes+=route(o,lib,player,status)
                except AssertionError as e: raise AssertionError((version,p.stem,player,status,e.args)) from e
        print(f"{version}: {3*len(paths)} terrain builds and routes matched, {successes} routes available.",flush=True)
