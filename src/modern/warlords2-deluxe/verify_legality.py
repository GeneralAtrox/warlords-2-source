"""Compare raw map conversion and city legality to the original 16-bit games."""
import argparse
import ctypes as ct
import itertools
from pathlib import Path
import struct

from unicorn.x86_const import UC_X86_REG_DS
from verify_gameplay import (CELLS, City, EDITIONS, Finder, Gameplay, I16, M, Move, Point, REFRESH,
                             Table, U8, configure, native_library)
from verify_search import SearchOracle


class WorldOracle(SearchOracle):
    def __init__(self, dos):
        super().__init__(dos)
        ds = dos.cpu.reg_read(UC_X86_REG_DS) * 16
        gs = dos.word(dos.location("setLegal", 14)) * 16
        self.flags_at = dos.word(dos.location("setLegal", 0x9f)) * 16
        self.hidden_at = gs + dos.word(dos.location("setLegal", 0x15))
        self.side_at = gs + dos.word(dos.location("resetLegal", 0x94))
        self.count_at = gs + dos.word(dos.location("resetLegal", 0x77))
        self.city_at = gs + dos.word(dos.location("resetCity", 0x24))
        self.owner_at = gs + dos.word(dos.location("resetLegal", 0x89))
        self.latch = ds + dos.word(dos.location("resetLegal", 0x19))
        self.old_player = ds + dos.word(dos.location("setTerrain", 0x1f))
        self.random_cost_at = ds + dos.word(dos.location("setTerrain", 0xa8))
        check = dos.location("setLegal", 0x1a)
        off, seg = struct.unpack("<2H", dos.cpu.mem_read(check+1,4))
        predicate = seg*16 + off
        self.level_at = gs + dos.word(predicate + 0x17)
        self.override_at = ds + dos.word(predicate + 0x1e)
        dos.patch_call("setTerrain", 8, lambda *unused: self.events.append("refresh"))
        self.cities = (City*4)(City(Point(8,8),1), City(Point(12,14),2),
                               City(Point(15,9),15), City(Point(19,10),15))
        self.flags = (U8*CELLS)(*((32 if i%4 else 0) | (i%3) for i in range(CELLS)))
        tiles = (U8*(CELLS*2))()
        for y in range(156):
            for x in range(112):
                i = y*112+x
                tiles[2*i] = (x*y)%10
                tiles[2*i+1] = (i%3) | (128 if i%17==0 else 0)
        for city in self.cities[:3]:
            for x in range(city.position.x,city.position.x+2):
                for y in range(city.position.y,city.position.y+2):
                    i = y*112+x
                    tiles[2*i], tiles[2*i+1] = 10, city.owner
        tiles[2*(112*10+18)]=2
        classes = (ct.c_int8*256)(*(i%12 for i in range(256)))
        self.costs = (I16*12)(2,2,3,4,5,6,7,0,1,4,3,1)
        self.random_costs = (I16*12)(1,4,5,6,2,3,0,7,2,3,1,7)
        self.table = Table(tiles, classes, self.costs)
        dos.cpu.mem_write(dos.classes, bytes(classes))
        dos.cpu.mem_write(dos.map_base, bytes(tiles))
        dos.cpu.mem_write(dos.cost_table, bytes(self.costs))
        dos.cpu.mem_write(self.random_cost_at, bytes(self.random_costs))
        dos.cpu.mem_write(self.flags_at, bytes(self.flags))
        self.write(self.count_at, len(self.cities))
        for i, city in enumerate(self.cities):
            dos.cpu.mem_write(self.city_at+65*i, bytes(city.position))
            dos.cpu.mem_write(self.owner_at+65*i, bytes([city.owner]))

    def prepare_world(self, finder, frame, move):
        finder.ready = 1
        w = finder.world
        w.cities, w.city_count, w.flags = self.cities, len(self.cities), self.flags
        w.random_costs = self.random_costs
        w.refresh_costs = REFRESH(lambda ctx: self.native.append("refresh"))
        self.events, self.native = [], []
        self.prepare(finder, frame, move)
        self.write(self.dos.ready, 1)
        self.write(self.level_at+2*w.side, w.computer)
        self.write(self.override_at, 0)
        self.write(self.side_at, w.side)
        self.write(self.hidden_at, w.hidden)
        self.write(self.latch, w.legality_set)
        self.write(self.old_player, w.terrain_player)

    def compare_world(self, finder, frame, move):
        self.compare(finder, frame, move)
        assert self.events == self.native
        assert self.dos.word(self.latch) == finder.world.legality_set
        assert I16(self.dos.word(self.old_player)).value == finder.world.terrain_player


def run_cases(o, lib):
    counts = {}
    for name in ("resetCity", "resetLegal", "setLegal", "setTerrain", "testMovement"):
        count = 0
        for i in range({"resetCity":8,"resetLegal":64,"setLegal":32,"setTerrain":12,"testMovement":12}[name]):
            f, finder = o.frame(), Finder()
            move = Move(Point(7,7), Point(13,15) if i&1 else Point(18,11), 0, 2 if i&2 else 1)
            w = finder.world
            w.side, w.computer, w.hidden = 1, int(bool(i&4)), int(bool(i&8))
            w.legality_set, w.terrain_player = int(bool(i&16)), -1
            finder.search.random_map, finder.search.port_penalty = int(bool(i&32)), 14
            for x in range(112):
                for y in range(156):
                    f.terrain[156*x+y] = (x + 67*y + i) % 256
            o.prepare_world(finder, f, move)
            if name == "resetCity":
                o.dos.run(name, i//2, i%2)
                lib.w2d_resetCity(ct.byref(finder), i//2, i%2)
            elif name in ("resetLegal","setLegal"):
                arg = int(bool(i&8)) if name=="resetLegal" else 12
                o.dos.run(name, *M, arg, instruction_limit=3000000)
                getattr(lib,"w2d_"+name)(ct.byref(finder), ct.byref(move), arg)
            else:
                player, forced = (1,2,14)[i%3], i%2
                if name=="setTerrain" and i>=6:
                    w.terrain_player = player
                    o.write(o.old_player, player)
                o.dos.run("setTerrain", player, forced, instruction_limit=6000000)
                lib.w2d_setTerrain(ct.byref(finder), player, forced)
                o.compare_world(finder, f, move)
                if name=="testMovement":
                    result, _ = o.dos.run(name, *M, instruction_limit=10000000)
                    assert result == lib.w2d_testMovement(ct.byref(finder), ct.byref(move))
            o.compare_world(finder, f, move)
            count += 1
        counts[name]=count
    return counts


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("library", type=Path)
    parser.add_argument("--research", type=Path, required=True)
    args=parser.parse_args()
    if not __debug__: raise SystemExit("Run Python without -O to enable the comparisons.")
    lib=native_library(args.library)
    configure(lib)
    for version in EDITIONS:
        dos=Gameplay(args.research,version)
        dos.setup()
        counts=run_cases(WorldOracle(dos),lib)
        print(f"{version}: {sum(counts.values())} city, terrain, legality and integrated path comparisons passed.")
