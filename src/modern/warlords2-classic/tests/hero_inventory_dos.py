"""Run the original WC97 hero's eight-army march, inventory and standard commands."""
import argparse
import ctypes as ct
import hashlib
import struct
import tempfile
from pathlib import Path

from compare_dos import Point, VERSIONS
from field_combat_dos import check
from human_combat_dos import HumanDOS
from play_dos import load_parts


ITEM_SEG = {"1.02": (0x7563,0x08c7,0x0943,0x09f7), "1.02a": (0x7539,0x08c7,0x0943,0x09f7),
            "1.11": (0x7803,0x08dc,0x0958,0x0a0c)}
KEYBOARD = {"1.02":(0x1c8c,0x041f),"1.02a":(0x1c98,0x041b),"1.11":(0x1d78,0x0427)}


def verify(d, lib, r, world, combat, snapshot, end_turn):
    seg, take, drop, plant = ITEM_SEG[d.version]
    for name, ip in (("take",take),("drop",drop),("plant",plant)):
        d.entries[name] = seg-0x1000,ip
        d.load(name)
    d.alias("battleItems","setup",5)
    d.alias("commandItems","setup",6)
    for name in ("battleItems","commandItems"):
        d.load(name)
    for index in (1,2):
        d.omit("plant",index)
    seg,ip=KEYBOARD[d.version]
    d.entries["keyboardStep"]=seg-0x1000,ip
    d.alias("issueMove","keyboardStep",1)
    for i in (2,6,7,8,10,11,12,13):
        d.omit("issueMove",i)
    a = r.armies[5]
    assert (a.type,a.owner,a.position.x,a.position.y)==(28,2,91,86)
    ptr = d.pool_off+22*5,d.pool_seg
    def select():
        d.run("selectHuman",*ptr,instruction_limit=14000000)
        lib.w2c_selectArmyGroup(ct.byref(r.turn),ct.byref(a))
        assert d.word(d.groups) == r.world.group_count == 8

    def items(label):
        snapshot(label)
        for i,item in enumerate(r.items):
            raw = struct.pack("<bbbhhh",item.power,item.amount,item.location,item.carrier,item.x,item.y)
            assert raw == d.cpu.mem_read(d.map_data+0xce9+29*i+20,9),(d.version,label,i,raw)
    def powers(battle,command,flight):
        for name, native, expected in (("battleItems","w2c_heroBattleItems",battle),
                                       ("commandItems","w2c_heroCommandItems",command),
                                       ("heroFlightItems","w2c_heroFlightItems",flight)):
            assert d.run(name,*ptr) == getattr(lib,native)(ct.byref(r.turn),5) == expected
        d.run("originalInventory",6,0,0,*ptr)
        lib.w2c_listHeroInventory(ct.byref(r.turn),5,1)
        scratch=d.ds*16+d.word(d.location("originalInventory")+0xf)
        e=r.turn.economy
        assert d.word(scratch)==e.count, (d.version,hex(scratch),d.word(scratch),e.count,ptr)
        assert bytes(e.carried)[:2*e.count] == d.cpu.mem_read(scratch+0x3ce,2*e.count)
        for slot in range(e.count):
            name = bytes(d.cpu.mem_read(scratch + 14 + 32 * slot, 32)).split(b"\0", 1)[0]
            assert e.names[slot].value == name, (d.version, slot, name)
    def step(direction):
        select()
        d.run("keyboardStep",direction,instruction_limit=24000000)
        assert lib.w2c_stepSelectedGroup(ct.byref(r.turn),direction)==0
        items("hero party movement")
    def flag(ok):
        d.run("plant")
        assert bool(lib.w2c_plantStandard(ct.byref(r.turn),5))==ok
        items("plant standard")
    def transfer(index,taking):
        name = "take" if taking else "drop"
        d.run(name,*ptr,index)
        method=lib.w2c_pickUpHeroItem if taking else lib.w2c_dropHeroItem
        assert method(ct.byref(r.turn),5,index)
        items(name+" "+str(index))

    if d.journey:
        if d.journey == "walk":
            transfer(9, False)
        # The existing single-portrait order allows the hero to leave its group.
        r.s.leader = ct.pointer(a)
        for index in range(8):
            r.s.armies[index] = ct.pointer(a) if index==0 else None
        packed = struct.pack("<HH",*ptr)
        d.cpu.mem_write(d.leader,packed)
        d.cpu.mem_write(d.slots,packed+bytes(28))
        d.run("stackMovementMode",instruction_limit=12000000)
        lib.w2c_stackMovementMode(ct.byref(r.turn))
        assert r.s.status == d.word(d.status) == (2 if d.journey == "fly" else 1)
        assert d.run("moveStack",88,81,1,instruction_limit=24000000)==lib.w2c_moveStack(ct.byref(r.world),Point(88,81),1)==0
        assert (a.position.x,a.position.y,a.points)==(88,81,19 if d.journey=="fly" else 7)
        items("arrival at Langer's Lair")
        end_turn(21,4)
        items("handoff after solo journey")
        print(f"{d.version}: hero 5 reached Langer's Lair with {a.points} movement points following the {d.journey} order.",flush=True)
        return
    # Run a separate deep-water drop on the same hero, then restore the real
    # terrain and item before issuing the tournament orders. Only splash audio is skipped.
    terrain_id = r.tiles[a.position.y * 112 + a.position.x] & 255
    original_class = r.classes[terrain_id]
    item_address = d.map_data + 0xce9 + 29 * 18 + 20
    original_dos = bytes(d.cpu.mem_read(item_address, 9))
    original_c = bytes(r.items[18])
    r.classes[terrain_id] = 2
    d.cpu.mem_write(d.class_base + terrain_id, bytes([2]))
    d.omit("drop", 1)
    transfer(18, False)
    assert r.items[18].location == 0
    ct.memmove(ct.addressof(r.items[18]), original_c, len(original_c))
    d.cpu.mem_write(item_address, original_dos)
    r.classes[terrain_id] = original_class
    d.cpu.mem_write(d.class_base + terrain_id, bytes([original_class]))
    select()
    powers(4,6,1)
    flag(False)     # Garmisch-P is a city.
    step(6)
    assert (a.position.x,a.position.y)==(90,86)
    flag(True)
    flag(False)     # Cannot plant a second standard on this square.
    powers(4,5,1)
    for index in (9,18,8):
        transfer(index,False)
    powers(2,3,0)
    for index in (2,18,8,9):
        transfer(index,True)
    powers(4,6,1)
    step(6)
    assert (a.position.x,a.position.y)==(89,86)
    end_turn(21,4)
    items("following human turn")
    print(f"{d.version}: eight armies marched, Orange Standard planted and taken up, three equipment changes matched through round 21 side 4.",flush=True)


if __name__ == "__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ("library","research","install","save"):
        parser.add_argument(name,type=Path)
    parser.add_argument("--edition",choices=VERSIONS,action="append")
    args=parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    saved=args.save.read_bytes()
    assert hashlib.sha256(saved).hexdigest()=="8bbbff56f905335108156dc85fa56318be0c9640462778d7315a59745fc72979"
    lib=ct.CDLL(str(args.library.resolve()))
    types=(args.install/"TERRAIN0/ARMYTYPE.DAT").read_bytes()
    with tempfile.TemporaryDirectory() as tmp:
        path=Path(tmp)/"ROUND.SCN"
        pool=load_parts(saved,path)
        for edition in args.edition or VERSIONS:
            folder,digest=VERSIONS[edition]
            binary=(args.research/"references/local-builds"/folder/"WARLORD2.EXE").read_bytes()
            assert hashlib.sha256(binary).hexdigest()==digest
            for journey in ("","fly","walk"):
                d=HumanDOS(binary,edition,args.research/"decompilation"/("classic-"+edition),args.install)
                d.journey=journey
                check(d,lib,path,pool,saved,types,42,encounter=verify)
