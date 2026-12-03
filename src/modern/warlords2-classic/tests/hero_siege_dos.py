"""Replay hero and large-garrison city battles from the original WC97 save."""
import argparse
import ctypes as ct
import hashlib
import struct
import tempfile
from pathlib import Path

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_SP
from compare_dos import Point, STACK, VERSIONS
from field_combat_dos import check
from hero_combat_dos import prepare_battle
from human_combat_dos import HumanDOS
from play_dos import load_parts
from player_city_dos import compare_city_state


def battle(d, lib, r, world, combat, snapshot, end_turn):
    prepare_battle(d)
    # Keep actual city/gold changes and both history calls, skipping the loot dialog.
    for i in (21, 22, 23):
        d.omit("aftermath", i)
    events = []
    prior_history = []
    def observe_history(cpu, pc, size, data):
        side, priority, detail, city, offset, segment = struct.unpack(
            "<6H", cpu.mem_read(STACK*16+cpu.reg_read(UC_X86_REG_SP)+4,12))
        name = bytes(cpu.mem_read(segment*16+offset,20)).split(b"\0",1)[0]
        events.append((side,priority,detail,city,name))
        prior_history.append(bytes(cpu.mem_read(d.map_data + 0x13e3 + 43*side,43)))
    pc = d.location("history")
    d.cpu.hook_add(UC_HOOK_CODE, observe_history, begin=pc, end=pc)

    def state(label):
        compare_city_state(d, r, world, combat, snapshot, label)

    def move(index, x, y, expected):
        army = r.armies[index]
        r.s.leader = ct.pointer(army)
        for i in range(8):
            r.s.armies[i] = ct.pointer(army) if i == 0 else None
        pair = struct.pack("<HH", d.pool_off+22*index, d.pool_seg)
        d.cpu.mem_write(d.leader, pair)
        d.cpu.mem_write(d.slots, pair+bytes(28))
        d.run("stackMovementMode")
        lib.w2c_stackMovementMode(ct.byref(r.turn))
        assert d.run("moveStack", x, y, 1, instruction_limit=30000000) == expected
        assert lib.w2c_moveStack(ct.byref(r.world), Point(x,y), 1) == expected
        state(f"army {index} moved towards {x},{y}")

    records = combat.heroes.contents
    round_no = 21
    seoul = d.situation not in ("large","hold","attack")
    if seoul:
        end_turn(21,4)
        move(147, 84, 69, 0)
        move(43, 84, 69, 0)
        for round_no, side in ((21,6),(22,0),(22,2)):
            end_turn(round_no,side)
    if d.situation == "attack" or seoul:
        city = 3 if seoul else 41
        donor = 4
        next_side = 4
        side = 2
        x,y = (84,69) if seoul else (105,94)
        move(5, x, y, 5)
        if d.situation in ("replace-history","keep-history"):
            # Vary only the two existing priorities for a separate capacity check.
            priorities = (2,7) if d.situation == "replace-history" else (1,4)
            records.history[2][0:3] = (2,*priorities)
            d.cpu.mem_write(d.map_data + 0x13e3 + 43*2,bytes(records.history[2]))
        before = tuple(r.turn.gold)
        experience = records.advancement[1]
        contact = r.world.encounter
        d.run("humanAttack",contact.x,contact.y,instruction_limit=35000000)
        assert lib.w2c_attackCity(ct.byref(r.turn))
        if combat.won:
            assert records.advancement[1] == experience + 8
    else:
        city = 30
        donor = 2
        next_side = 6
        side = 4
        if d.situation == "large":
            for index in (5,11,26,27,32,84):
                move(index, 90, 86, 0)
        end_turn(21,4)
        before = tuple(r.turn.gold)
        d.run("selectHuman",d.pool_off+22*25,d.pool_seg,instruction_limit=14000000)
        lib.w2c_selectArmyGroup(ct.byref(r.turn),ct.byref(r.armies[25]))
        assert d.word(d.groups) == r.world.group_count == 7
        d.run("keyboardStep",0,instruction_limit=35000000)
        assert lib.w2c_stepSelectedGroup(ct.byref(r.turn),0) == 5
    state("siege result")
    won, lost, killed = {"large": (1,3,4), "hold": (0,7,4), "attack": (1,0,5),
                         "hero-win": (1,0,8), "hero-death": (0,1,4),
                         "replace-history": (1,0,8), "keep-history": (1,0,8)}[d.situation]
    assert (combat.won,combat.attacker_losses,combat.defender_losses) == (won,lost,killed)
    assert r.cities[city].owner == (side if won else donor)
    if d.situation == "large":
        assert events == [(4,5,4,30,b"")], events
    elif d.situation == "attack":
        assert (r.turn.gold[side],r.turn.gold[donor]) == (before[side]+34,before[donor]-68)
        assert not events, events
    elif d.situation == "hold":
        assert not events and records.active[1]
    elif seoul:
        name = bytes(records.name[1]).split(b"\0",1)[0]
        event = (2,5,0xffff,3,name) if won else (2,1,3,0,name)
        assert name == b"Roger" and events == [event], events
        history = bytes(records.history[2])
        if d.situation == "replace-history":
            assert history[:3] == bytes((2,2,5))
            assert struct.unpack_from("<h",history,5)[0] == -1
            assert struct.unpack_from("<h",history,9)[0] == 3
            assert history[27:33] == b"Roger\0"
            assert history[11:27] == prior_history[0][11:27]
        elif d.situation == "keep-history":
            assert history == prior_history[0]
        if won:
            assert r.turn.gold[side] == before[side] + 39
        else:
            assert not records.active[1]
            assert all((r.items[i].location,r.items[i].x,r.items[i].y) == (1,84,70)
                       for i in (2,4,6,8,9,17,18,19,21))
    if won:
        assert combat.capture_pending == d.menu_entries == 1
        d.run("occupy",instruction_limit=20000000)
        assert lib.w2c_finishConquest(ct.byref(r.turn),city,0)
        state("city occupied")
    end_turn(round_no,next_side)
    state("next player")
    print(f"{d.version} {d.situation}: losses {lost}/{killed}, history {events}, next side {next_side} matched.", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for argument in ("library","research","install","save"):
        parser.add_argument(argument,type=Path)
    parser.add_argument("--edition",choices=VERSIONS,action="append")
    situations = ("attack","large","hold","hero-win","hero-death","replace-history","keep-history")
    parser.add_argument("--case",choices=situations,action="append")
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    saved = args.save.read_bytes()
    assert hashlib.sha256(saved).hexdigest() == "8bbbff56f905335108156dc85fa56318be0c9640462778d7315a59745fc72979"
    lib = ct.CDLL(str(args.library.resolve()))
    types = (args.install/"TERRAIN0/ARMYTYPE.DAT").read_bytes()
    with tempfile.TemporaryDirectory() as temp:
        path = Path(temp)/"ROUND.SCN"
        pool = load_parts(saved,path)
        for version in args.edition or VERSIONS:
            directory, digest = VERSIONS[version]
            binary = (args.research/"references/local-builds"/directory/"WARLORD2.EXE").read_bytes()
            assert hashlib.sha256(binary).hexdigest() == digest
            for situation in args.case or situations:
                d = HumanDOS(binary,version,args.research/"decompilation"/("classic-"+version),args.install)
                d.situation = situation
                check(d,lib,path,pool,saved,types,2 if situation == "hero-death" else 1,encounter=battle)
