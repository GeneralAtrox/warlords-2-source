"""Compare the original Deluxe Sorcery opening with the rebuilt arrival and item resolver."""
import argparse
import ctypes as ct
from contextlib import ExitStack
import os
from pathlib import Path
import struct
import subprocess

from unicorn import UC_HOOK_INTR
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_CX, UC_X86_REG_DX

from verify_assaults import far
from verify_computer_handoff import keyboard_input
from verify_computer_hero import name_calls
from verify_computer_turn import prepare_computer_replay
from verify_first_turn import Opening, opening_library
from verify_later_turn import compare_recruitment_scratch, gather_recruitment_scratch
from verify_originals import EDITIONS
from verify_production import SavedSession


RETAIL = tuple(edition for edition in EDITIONS if edition != '2.2.5-demo')


class SorceryOpening(Opening):
    def initial_army_bytes(self):
        return bytes(22000)

    def configure_scenario(self, scenario, options, seed):
        super().configure_scenario(scenario, options, seed)
        for offset, value in ((0xc8, 2), (0xd8, 1)):
            data = struct.pack('<H', value)
            self.d.cpu.mem_write(self.gs + offset, data)
            ct.memmove(ct.addressof(scenario.state.contents) + offset, data, len(data))


def compare_opening(o):
    d, session, player = o.d, o.session, o.player
    prepare_computer_replay(o)
    for name, args in (
        ('prepareComputerHeroOrder', ()),
        ('orderComputerHeroToSite', ()),
        ('searchItemSite', (ct.c_int16, ct.c_int16)),
        ('consultComputerSage', (ct.c_int16, ct.c_int16)),
    ):
        getattr(o.lib, 'w2d_' + name).argtypes = [ct.POINTER(SavedSession), *args]

    d.entries['heroAI'] = far(d, 'armyAI', 0x115)
    name_calls(d)
    d.entries['visitSite'] = far(d, 'searchAlliedSite', 0x151)
    d.entries['siteAction'] = far(d, 'visitSite', 0xf0)
    keyboard_input(o, d.location('armyAI', 0x141), d.location('armyAI', 0x145))
    keyboard_input(o, d.location('armyAI', 0x46e), d.location('armyAI', 0x471))
    rng = o.ds + d.word(d.location('rand', 6))
    roster = o.tile_ptr + 34944
    phases = []
    scratch = []

    def seed():
        return struct.unpack('<I', d.cpu.mem_read(rng, 4))[0]

    def hero():
        return bytes(d.cpu.mem_read(roster + 21 * 22, 22))

    def position():
        x, y = struct.unpack_from('<hh', hero())
        return x, y, hero()[7]

    def tile(x, y):
        return bytes(d.cpu.mem_read(o.tile_ptr + 2 * (112 * y + x), 2))

    def gold(side):
        return d.word(o.gs + 0x185 + 20 * side)

    def original_computer_start(*_):
        assert o.lib.w2d_endScenarioTurn(ct.byref(session)) and session.world.side == 4
        o.same()
        phases.append('computer')

    def original_planning_start(*_):
        if scratch:
            compare_recruitment_scratch(o, scratch)
        else:
            assert o.lib.w2d_beginComputerOpening(ct.byref(session), os.fsencode(o.install))
        o.same()
        phases.append('planning')

    def original_hero_start(*_):
        assert o.lib.w2d_prepareComputerHeroOrder(ct.byref(session))
        o.same()
        phases.append('hero')

    def original_arrival(*_):
        if phases[-1] == 'hero':
            assert position() == (88, 59, 12)
            assert tile(88, 59) == b'\x0a\x14' and seed() == 3568402656
            assert o.lib.w2d_orderComputerHeroToSite(ct.byref(session)) == 1
            assert bytes(session.map.armies[21]) == hero()
            assert player.seed == seed() and player.computer_heroes[26] == 4
            phases.append('Unicorn Ring arrival')
        else:
            assert phases[-1] == 'Unicorn Ring result'
            assert position() == (79, 56, 1)
            assert tile(79, 56) == b'\x0c\x14' and seed() == 3693723791
            # Import the original arrival to isolate the sage from the incomplete console route.
            ct.memmove(player.state, bytes(d.cpu.mem_read(o.gs, 12003)), 12003)
            ct.memmove(session.map.tiles, bytes(d.cpu.mem_read(o.tile_ptr, 34944)), 34944)
            ct.memmove(session.map.armies, bytes(d.cpu.mem_read(roster, 22000)), 22000)
            player.seed = seed()
            phases.append("Unicorn's Eye arrival")

    def original_visit_result(*_):
        if phases[-1] == 'Unicorn Ring arrival':
            assert position() == (88, 59, 12) and gold(4) == 75
            assert tile(88, 59) == b'\x0a\x54' and seed() == 1287908961
            horn = o.gs + 0xce9 + 29 * 9
            assert bytes(d.cpu.mem_read(horn, 12)) == b'Horn of Ages'
            assert bytes(d.cpu.mem_read(horn + 22, 3)) == b'\x03\x15\x00'
            assert o.lib.w2d_searchItemSite(ct.byref(session), 21, 4) == 1
            assert bytes(session.map.armies[21]) == hero() and player.seed == seed()
            assert ct.string_at(session.map.tiles, 34944) == d.cpu.mem_read(o.tile_ptr, 34944)
            assert ct.string_at(player.state + 0xce9, 29 * 22) == d.cpu.mem_read(o.gs + 0xce9, 29 * 22)
            phases.append('Unicorn Ring result')
        else:
            assert phases[-1] == "Unicorn's Eye arrival"
            assert position() == (79, 56, 1) and gold(4) == 897
            assert tile(79, 56) == b'\x0c\x54' and seed() == 260785394
            assert o.lib.w2d_consultComputerSage(ct.byref(session), 21, 2) == 1
            assert session.game.gold[4] == gold(4) and player.seed == seed()
            assert bytes(session.map.armies[21]) == hero()
            assert ct.string_at(session.map.tiles, 34944) == d.cpu.mem_read(o.tile_ptr, 34944)
            phases.append("Unicorn's Eye result")

    def original_hero_end(*_):
        assert position() == (79, 56, 1) and (hero()[14] & 15) == 0
        phases.append('hero end')

    def original_banner(*_):
        assert d.word(o.gs + 0x110) == 5 and d.word(o.gs + 0x135) == 1
        assert gold(5) == 136 and gold(4) == 897 and seed() == 3486216972
        phases.append('Summoners banner')

    for name, offset, callback in (
        ('computerMain', 0, original_computer_start),
        ('prepareNewArmy', 0, lambda *_: gather_recruitment_scratch(o, scratch)),
        ('armyAI', 0, original_planning_start),
        ('heroAI', 0x11c, original_hero_start),
        ('siteAction', 0, original_arrival),
        ('visitSite', 0xf5, original_visit_result),
        ('armyAI', 0x121, original_hero_end),
        ('humanStart', 0x2d7, original_banner),
    ):
        o.watch_computer(d.location(name, offset), callback)

    ticks = 0

    def bios_clock(cpu, number, *_):
        nonlocal ticks
        assert number == 0x1a, (hex(number), hex(cpu.reg_read(UC_X86_REG_AX)))
        ticks += 1
        cpu.reg_write(UC_X86_REG_AX, 0)
        cpu.reg_write(UC_X86_REG_CX, 0)
        cpu.reg_write(UC_X86_REG_DX, ticks)

    d.cpu.hook_add(UC_HOOK_INTR, bios_clock)
    d.cpu.ctl_flush_tb()
    d.run('endTurn', instruction_limit=40000000)
    assert phases == [
        'computer', 'planning', 'hero', 'Unicorn Ring arrival', 'Unicorn Ring result',
        "Unicorn's Eye arrival", "Unicorn's Eye result", 'hero end', 'Summoners banner',
    ], phases


def compare_console(executable, install):
    # Use the ordinary new-scenario path and end the Magicians' first turn.
    result = subprocess.run(
        [str(executable), '--new', str(install)],
        input='30\ncomputer 4\nstart\nbegin\naccept\ndone\nend\nquit\n',
        text=True, capture_output=True, check=True, timeout=20,
        env={**os.environ, 'W2D_RUNTIME_SEED': '1'},
    )
    assert 'Isles of Sorcery' in result.stdout, result.stdout
    assert 'side 5, 136 gold' in result.stdout, result.stdout


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('library', type=Path)
    parser.add_argument('--research', type=Path, required=True)
    parser.add_argument('--install', type=Path, required=True)
    parser.add_argument('--edition', choices=RETAIL)
    parser.add_argument('--console', type=Path, help='Require the regular console to reach the Summoners banner.')
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit('Enable Python assertions.')

    catalog = (args.install / 'DATA' / 'SCENARIO.ALL').read_bytes()
    rows = [catalog[i:i + 84] for i in range(0, len(catalog), 84)]
    index, row = next((i, row) for i, row in enumerate(rows) if row[60:68].split(bytes(1))[0].upper() == b'SORCERY')
    lib = opening_library(args.library)
    for edition in (args.edition,) if args.edition else RETAIL:
        original = SorceryOpening(args.research, edition, args.install, lib, 1)
        original.return_to_human = True
        assert original.compare_world(lib, index, row, 0)
        try:
            original.resume_to_banner()
            original.offer()
            original.answer(True)
            with ExitStack() as original.computer_checks:
                compare_opening(original)
        finally:
            lib.w2d_freeSavedCitySession(ct.byref(original.session))
        print(f'{edition}: original routes and Summoners banner verified. Rebuilt first arrival and both site resolvers matched.')
    if args.console:
        compare_console(args.console, args.install)


if __name__ == '__main__':
    main()
