"""Apply army orders to the installed Deluxe scenario terrain with identical controlled armies."""
import argparse
import ctypes as ct
import hashlib
from pathlib import Path

from unicorn.x86_const import UC_X86_REG_DS
from verify_armies import configure_army
from verify_gameplay import DATA, EDITIONS, Gameplay, I16, Move, Point, configure, native_library
from verify_orders import Controller, configure_orders
from verify_scenarios import load_scenario


def run_scenario(c,lib,path,group):
    o,m,_,armies=c.order_fixture(group,0,0,12)
    load_scenario(c,path)
    selected=c.cities[0].position
    origin=Point(selected.x+(5 if selected.x<100 else -5),selected.y+(3 if selected.y<140 else -3))
    destination=Point(selected.x,selected.y)
    # Standalone scenario MAP files reserve space for armies, populated by game startup.
    # Supply one army or a five-member stack rather than treating empty slots as live armies.
    for i,a in enumerate(armies):
        a.position=origin if i==1 or (group and i in (0,2,3,6)) else Point(-1,-1)
    o.points=12; o.status=1; o.bonus=0
    m.tiles=c.table.tiles
    f=m.finder.contents
    f.world.side=3
    f.world.hidden=0
    f.world.terrain_player=-1
    f.world.legality_set=0
    f.search.port_penalty=12
    c.prepare_world(f,c.frame, Move())
    # prepare_world operates on the pathfinder structure without changing selected-army pointers.
    tile=2*(origin.y*112+origin.x)+1
    m.tiles[tile]=(m.tiles[tile]&0xf0)|0x13
    c.sync(m,armies)
    c.write(c.points,o.points);c.write(c.status,o.status);c.write(c.bonus,o.bonus)
    c.dos.run("setTerrain",3,1,instruction_limit=12000000)
    lib.w2d_setTerrain(ct.byref(f),3,1)
    assert bytes(c.frame)==c.dos.cpu.mem_read(DATA,ct.sizeof(c.frame))
    result,_=c.dos.run("orderSelectedArmy",destination.x,destination.y,0,instruction_limit=18000000)
    native=lib.w2d_orderSelectedArmy(ct.byref(o),destination.x,destination.y,0)
    assert result==native
    c.compare_order(o,m,armies)
    return result,int((armies[1].position.x,armies[1].position.y)!=(origin.x,origin.y))


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("library",type=Path);p.add_argument("--research",required=True,type=Path)
    p.add_argument("--install",required=True,type=Path)
    args=p.parse_args()
    if not __debug__:raise SystemExit("Run Python without -O to enable the comparisons.")
    paths=sorted((args.install/"SCENARIO").glob("*/*.SCN"))
    if not paths:raise SystemExit("No scenario maps found.")
    digest=hashlib.sha256()
    for path in paths:
        for ext in (".MAP",".RD",".SCN"):digest.update(path.with_suffix(ext).read_bytes())
    print(f"{len(paths)} scenario maps: {digest.hexdigest()}",flush=True)
    lib=native_library(args.library);configure(lib);configure_army(lib);configure_orders(lib)
    for version in EDITIONS:
        dos=Gameplay(args.research,version);dos.setup()
        original=bytes(dos.cpu.mem_read(dos.cost_table,24))
        ds=dos.cpu.reg_read(UC_X86_REG_DS)*16
        rnd=ds+dos.word(dos.location("setTerrain",0xa8))
        random_costs=bytes(dos.cpu.mem_read(rnd,24))
        c=Controller(dos,lib)
        c.costs=(I16*12).from_buffer_copy(original);c.random_costs=(I16*12).from_buffer_copy(random_costs)
        dos.cpu.mem_write(dos.cost_table,original);dos.cpu.mem_write(rnd,random_costs)
        results,moved={},0
        for path in paths:
            for group in (0,1):
                try:result,changed=run_scenario(c,lib,path,group)
                except AssertionError as e:raise AssertionError((version,path.stem,group,e.args)) from e
                results[result]=results.get(result,0)+1
                moved+=changed
        print(f"{version}: {2*len(paths)} complete army orders matched; {moved} moved; return codes {results}.",flush=True)
