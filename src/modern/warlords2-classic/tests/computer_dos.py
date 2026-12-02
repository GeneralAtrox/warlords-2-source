"""Run the Classic setup menu, personality load and computer city orders in the original executables."""

import argparse
import ctypes as ct
import hashlib
import struct
from pathlib import Path
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_CS, UC_X86_REG_DX, UC_X86_REG_IP, UC_X86_REG_SP

from compare_dos import VERSIONS, STACK, WORD
from gameplay_dos import U8
from new_world_dos import NewWorldDOS, check
from overlay_dos import load_overlay
from play_dos import configure_end
from random_dos import Random
from turn_dos import Service


class Plan(ct.Structure):
    _fields_ = [("active", WORD), ("unused", WORD), ("target", WORD), ("donor", WORD * 4),
                ("fields", WORD * 37), ("minimum", WORD), ("flags", WORD)]


class Player(ct.Structure):
    _fields_ = [("settings", WORD * 43), ("role", U8 * 100), ("distance", U8 * 100),
                ("flags", U8 * 100), ("garrison", U8 * 100), ("reserve", U8 * 100),
                ("plan_count", WORD), ("plans", Plan * 4), ("opponents", WORD * 56)]


class Computer(ct.Structure):
    _fields_ = [("player", Player * 8), ("personality", WORD * 8), ("policy", WORD * 8), ("spread", WORD),
                ("cards", (U8 * 103) * 8), ("rng", ct.POINTER(Random)), ("grades", ct.POINTER(ct.c_int8)),
                ("records", ct.POINTER(U8)), ("defence", ct.POINTER(U8)), ("quest_active", WORD*8),
                ("quest_type",WORD*8), ("quest_target",WORD*8)]


def equal(v, name, a, b):
    a, b = bytes(a), bytes(b)
    assert a == b, (v, name, [(i, x, y) for i, (x, y) in enumerate(zip(a, b)) if x != y][:12])


class ComputerDOS(NewWorldDOS):
    AI_SEG = 0xC000

    def __init__(self, binary, version, folder, install):
        super().__init__(binary, version, folder)
        self.binary, self.folder, self.install = binary, folder, install
        self.card_reads = []
        for n in ("configureSetupSides", "initComputerPlayers", "initComputerPlayer", "applyComputerCard",
                  "prepareComputerCities", "claimNearbyRegion", "computerProduction", "vectorPlanProduction",
                  "refreshPlanSuppliers", "selectPlanSuppliers", "canSupplyPlan", "armySlotForPlan",
                  "reviewHiddenProduction", "neutralNeighbours", "buyFlyingProduction",
                  "replacementProductionSlot", "buyProductionType", "prepareComputerHeroes",
                  "collectComputerHeroes", "evaluateComputerCities", "markFlyingCities", "clearSeenCityFlags",
                  "checkCitySeen"):
            end = None
            if n == "computerProduction":
                end = self.entries[n][1] + 395
            elif n == "prepareComputerCities" and version == "1.11":
                end = 0x45e
            elif n == "prepareComputerHeroes":
                # Only the no-hero exit after the original roster scan is reached in the Tutorial.
                end = 0x438 if version == "1.11" else 0x427
            self.load(n, end)
        self.alias("cardFile", "applyComputerCard", 9)
        self.alias("cardPath", "cardFile", 0)
        self.alias("armyPrice", "buyFlyingProduction", 2)
        for n in ("cardFile", "cardPath", "armyPrice"):
            self.load(n)
        # Keep the established, file-backed army table locked for the entire comparison.
        for n, indices in (("armyPrice", (0, 1)), ("buyProductionType", (0, 2)),
                           ("buyFlyingProduction", (1, len(self.edges_from("buyFlyingProduction")) - 1))):
            for index in indices:
                self.omit(n, index)
        self.omit("cardPath", 1, self.format_card)
        self.omit("cardFile", 1, self.open_card)
        self.omit("cardFile", 2, self.read_card)
        self.omit("cardFile", 3)
        # This menu normally reads the options UI, plays sounds and then calls game_screen_start.
        for i in (0, 1, 2, 4, 5, 7, 8, 9):
            self.omit("configureSetupSides", i)
        self.menu_options = 16 * self.ds + self.word(self.site("configureSetupSides", 5) + 11)
        n = self.location("initComputerPlayers")
        self.ready_ai = self.ds * 16 + self.word(n + 6)
        self.handles = self.ds * 16 + self.word(n + 0x1f)
        self.locked_ai = self.ds * 16 + self.word(n + 0x2e)
        self.cpu.mem_write(self.ready_ai, b"\x01\x00")
        self.cpu.mem_write(self.handles, b"".join(struct.pack("<HH", ct.sizeof(Player) * i, self.AI_SEG)
                                                 for i in range(8)))

    def edges_from(self, name):
        seg, ip = self.entries[name]
        return [r for r in self.edges if r["caller"] == f"{seg + 0x1000:04x}:{ip:04x}"]

    def load(self, name, end=None):
        load_overlay(self, self.binary, self.folder, name, end_ip=end)

    def site(self, name, index):
        return self.entries[name][0] * 16 + int(self.edges_from(name)[index]["call_site"][5:], 16)

    def alias(self, name, parent, index):
        seg, ip = (int(s, 16) for s in self.edges_from(parent)[index]["callee"].split(":"))
        self.entries[name] = seg - 0x1000, ip

    def omit(self, name, index, callback=None):
        pc = self.site(name, index)
        if self.cpu.mem_read(pc, 1) == b"\x9a":
            start, size = pc, 5
        else:
            assert self.cpu.mem_read(pc - 1, 2) == b"\x0e\xe8", (name,index,hex(pc))
            start, size = pc - 1, 4
        self.cpu.mem_write(start, b"\x90" * size)
        if callback:
            self.cpu.hook_add(UC_HOOK_CODE, callback, begin=start, end=start)
        self.cpu.ctl_remove_cache(start, start + size)

    def format_card(self, cpu, pc, size, _):
        sp = STACK * 16 + cpu.reg_read(UC_X86_REG_SP)
        off, seg, fmt, fmtseg, letter, number, ext, extseg = struct.unpack("<8H", cpu.mem_read(sp, 16))
        assert cpu.mem_read(fmtseg * 16 + fmt, 16) == b"CARDS\\%c%03d.%s\0"
        extension = bytes(cpu.mem_read(extseg * 16 + ext, 3)).decode("ascii")
        self.card_path = f"CARDS/{chr(letter)}{number:03}.{extension}"
        cpu.mem_write(seg * 16 + off, self.card_path.replace("/", "\\").encode("ascii") + b"\0")

    def open_card(self, cpu, pc, size, _):
        assert (self.install / self.card_path).is_file()
        cpu.reg_write(UC_X86_REG_AX, 6)

    def read_card(self, cpu, pc, size, _):
        sp = STACK * 16 + cpu.reg_read(UC_X86_REG_SP)
        fd, off, seg, n = struct.unpack("<4H", cpu.mem_read(sp, 8))
        assert fd == 6 and n == 103
        data = (self.install / self.card_path).read_bytes()
        assert len(data) == n
        self.card_reads.append(self.card_path)
        cpu.mem_write(16 * seg + off, data)
        cpu.reg_write(UC_X86_REG_AX, n)

    def service(self, cpu, addr, size, data):
        if addr == self.lock:
            sp = STACK * 16 + cpu.reg_read(UC_X86_REG_SP)
            off, seg = struct.unpack("<HH", cpu.mem_read(sp + 4, 4))
            if seg == self.AI_SEG:
                cpu.reg_write(UC_X86_REG_AX, off)
                cpu.reg_write(UC_X86_REG_DX, seg)
                return
        super().service(cpu, addr, size, data)

    def before_order(self, d, lib, r, s, w, rng):
        assert ct.sizeof(Player) == 1068 and ct.sizeof(Plan) == 92
        ai = Computer()
        self.ai = ai
        r.turn.computer = ct.addressof(ai)
        ai.rng, ai.records, ai.defence = ct.pointer(rng), s.types, s.defence
        ai.grades, ai.spread = r.strength, s.distribute
        ai.personality[:] = struct.unpack_from("<8h", r.source, 0xc0)
        for i in range(8):
            ai.quest_active[i], ai.quest_type[i], ai.quest_target[i] = (
                r.word(0x1103+12*i), r.word(0x1105+12*i), r.word(0x1109+12*i))
            if r.turn.active[i] and r.turn.levels[i] == 1 and ai.personality[i] != 3:
                card = f"CARDS/{'KLW'[ai.personality[i]]}{r.word(0xe0+2*i):03}.CRD"
                ai.cards[i][:] = (self.install / card).read_bytes()
        # Include untouched fields and the unused part of every 100-city array in the comparison.
        initial = bytes([0xa5]) * ct.sizeof(ai.player)
        ct.memmove(ct.addressof(ai.player), initial, len(initial))
        self.cpu.mem_write(self.AI_SEG * 16, initial)
        offsets = [0x11a, 0x11c, 0x11e, 0x124, 0x12a, 0x132]
        if self.version == "1.11":
            offsets.append(0x114)
        offsets += [0x126, 0x128, 0x12c, 0x122]
        self.cpu.mem_write(self.menu_options, struct.pack("<" + "h" * len(offsets), *(r.word(i) for i in offsets)))
        self.run("configureSetupSides", instruction_limit=4000000)
        assert lib.w2c_configureSetupSides(ct.byref(r.turn), r.cities)
        lib.w2c_initComputerPlayers(ct.byref(r.turn))
        equal(self.version, "all personality records", ai.player, self.cpu.mem_read(self.AI_SEG * 16, len(initial)))
        equal(self.version, "random state after cards", rng, self.cpu.mem_read(self.rng_state, 4))
        for off, value in ((0xc0, ai.personality), (0xd0, r.turn.levels), (0x137, r.turn.active), (0x60b,r.strength)):
            equal(self.version, f"menu field {off:x}", value, self.cpu.mem_read(self.map_data + off, ct.sizeof(value)))
            r.source[off:off + ct.sizeof(value)] = bytes(value)
        for i, city in enumerate(r.cities):
            r.source[0x157d + 65*i + 21] = city.owner
        assert self.card_reads == ["CARDS/K000.CRD"]
        self.compare_cards(lib, r, rng)

    def compare_cards(self, lib, r, rng):
        side = 7
        ai = self.ai
        disk_options = bytes(self.cpu.mem_read(self.map_data + 0xc0, 48))
        original_player, original_random = bytes(ai.player[side]), bytes(rng)
        original_grades, original_card = bytes(r.strength), bytes(ai.cards[side])
        kind = ai.personality[side]
        self.cpu.mem_write(self.locked_ai, struct.pack("<HH", side * ct.sizeof(Player), self.AI_SEG))
        for index, letter in enumerate("KLW"):
            for path in sorted((self.install / "CARDS").glob(letter + "???.CRD")):
                number = int(path.stem[1:])
                ai.personality[side] = index
                ai.cards[side][:] = path.read_bytes()
                r.write_word(0xc0 + 2*side, index)
                r.write_word(0xe0 + 2*side, number)
                self.run("initComputerPlayer",side)
                lib.w2c_initComputerPlayer(ct.byref(r.turn),side)
                label = self.version, path.stem
                equal(label, "AI settings",ai.player[side],self.cpu.mem_read(self.AI_SEG*16+side*ct.sizeof(Player),ct.sizeof(Player)))
                equal(label, "random",rng,self.cpu.mem_read(self.rng_state,4))
                equal(label, "unit grades",r.strength,self.cpu.mem_read(self.map_data+0x60b,len(r.strength)))
        print(f"{self.version}: {len(self.card_reads)-1} personality files matched.",flush=True)
        ai.personality[side] = kind
        ai.cards[side][:] = original_card
        ct.memmove(ct.addressof(ai.player[side]),original_player,len(original_player))
        ct.memmove(ct.addressof(rng),original_random,4)
        ct.memmove(ct.addressof(r.strength),original_grades,len(original_grades))
        self.cpu.mem_write(self.map_data+0xc0,disk_options)
        self.cpu.mem_write(self.AI_SEG*16+side*ct.sizeof(Player),original_player)
        self.cpu.mem_write(self.map_data+0x60b,original_grades)
        self.cpu.mem_write(self.rng_state,original_random)

    def after_opening(self, d, lib, r, s, w, rng):
        configure_end(self, self.binary, self.folder)
        # Restore the original AI root; keep the yet-unrecovered field strategy at explicit phase boundaries.
        self.alias("computerTurn", "originalComputer", 27)
        self.load("computerTurn")
        self.alias("computerDiplomacy", "computerTurn", 9)
        self.load("computerDiplomacy")
        strategy = self.edges_from("computerTurn")
        assert len(strategy) == 69
        for i in range(len(strategy)):
            if i not in (3, 6, 9, 11, 29, 57, 60, 67):
                self.omit("computerTurn", i)
        self.cpu.mem_write(self.locked_ai, struct.pack("<HH", 7 * ct.sizeof(Player), self.AI_SEG))
        self.reply = lambda job: 1 if job in (2,5) else 0xffffffff if job == 8 else 0
        def service(_, event, arg):
            if event in (15, 25, 36):
                return lib.w2c_dice(ct.byref(rng), 1, arg, {15:-1,25:-2,36:0}[event])
            return 0
        r.turn.service = Service(service)
        self.run("endTurn", instruction_limit=30000000)
        lib.w2c_endTurn(ct.byref(r.turn))
        for i in range(r.n):
            r.source[0x157d + 65*i + 47] = w.region[i]
        equal(self.version, "computer personality after turn", self.ai.player, self.cpu.mem_read(self.AI_SEG * 16, ct.sizeof(self.ai.player)))
        equal(self.version, "computer RNG", rng, self.cpu.mem_read(self.rng_state,4))
        equal(self.version, "computer diplomacy", r.relations, self.cpu.mem_read(self.map_data+0x153b,64))
        r.check((self.version, "computer turn"))
        city = next(i for i,c in enumerate(r.cities) if c.owner == 7)
        assert r.queues[city].remaining == 1
        unit = r.queues[city].current
        before = sum(a.owner == 7 and a.type == unit for a in r.armies)
        self.run("endTurn", instruction_limit=30000000)
        lib.w2c_endTurn(ct.byref(r.turn))
        after = sum(a.owner == 7 and a.type == unit for a in r.armies)
        for i in range(r.n):
            r.source[0x157d + 65*i + 47] = w.region[i]
        r.check((self.version,"recruitment from computer order"))
        equal(self.version,"second computer evaluation",self.ai.player,self.cpu.mem_read(self.AI_SEG * 16,ct.sizeof(self.ai.player)))
        equal(self.version,"second computer RNG",rng,self.cpu.mem_read(self.rng_state,4))
        assert after == before + 1 and r.turn.round == 3
        print(f"{self.version}: Skullcrag ordered unit {unit}, recruited it on the following turn and returned to side zero in round three.", flush=True)
        self.controlled_orders(lib, r, s, w, city)

    def controlled_orders(self, lib, r, s, w, city):
        side = r.rules.current_side = 7
        r.write_word(0x110, side)
        p = self.ai.player[side]
        def share_ai():
            self.cpu.mem_write(self.AI_SEG * 16 + side * ct.sizeof(Player), bytes(p))
        def city_image(i):
            off = 0x157d + 65*i
            r.source[off+20] = s.defence[i]
            r.source[off+21] = r.cities[i].owner
            for j, field in enumerate(("units","time","strength","movement","cost")):
                r.source[off+22+4*j:off+26+4*j] = bytes(getattr(r.queues[i],field))
            r.source[off+47] = w.region[i]
            r.update_city_image()
            return bytes(r.source[off:off+65])
        def compare_queues(label):
            for i in range(r.n):
                equal(self.version, (label,i), city_image(i), self.cpu.mem_read(self.map_data+0x157d+65*i,65))
            equal(self.version, label, p, self.cpu.mem_read(self.AI_SEG*16+side*ct.sizeof(Player),ct.sizeof(Player)))
            assert r.turn.gold[side] == self.word(self.map_data+0x185+20*side)
        for role in range(15):
            p.role[city] = role
            p.flags[city] = 0
            r.turn.gold[side] = 10000
            r.write_word(0x185+20*side,10000)
            r.rules.hidden_map = int(role == 3)
            r.write_word(0x124,r.rules.hidden_map)
            r.queues[city].remaining = 0
            self.cpu.mem_write(self.map_data+0x157d+65*city,city_image(city))
            share_ai()
            self.run("computerProduction", instruction_limit=1800000)
            lib.w2c_computerProduction(ct.byref(r.turn))
            compare_queues(f"production role {role}")
            if role in (2,13):
                assert p.flags[city] & 2 and r.turn.gold[side] < 10000
        # Four supplier slots, owned targets and excluded capabilities. Production already underway
        # is needed for vectorCityTo to retain a delivery destination.
        r.rules.hidden_map = 0
        r.write_word(0x124,0)
        for i in range(r.n):
            r.cities[i].owner = 7
            p.role[i], p.flags[i] = 8, 0
            q = r.queues[i]
            q.units[0], q.time[0], q.strength[0], q.movement[0] = 2, 3, 6, 16
            q.current, q.remaining = 2, 1
            self.cpu.mem_write(self.map_data+0x157d+65*i,city_image(i))
        plan = p.plans[0]
        p.plan_count = plan.active = 1
        plan.target, plan.flags, plan.minimum = 0, 0, 10
        share_ai()
        self.run("computerProduction", instruction_limit=1800000)
        lib.w2c_computerProduction(ct.byref(r.turn))
        compare_queues("supplier selection")
        self.run("vectorPlanProduction", instruction_limit=1800000)
        lib.w2c_vectorPlanProduction(ct.byref(r.turn))
        compare_queues("vector destinations")
        assert sum(i >= 0 for i in plan.donor) == 4 and p.role[0] == 7
        for i in plan.donor:
            assert r.queues[i].vectoring and bytes(r.queues[i].target) == bytes(r.cities[0].position)
        # A deficit and treasury below 40 stop the descending city loop at the first available queue.
        r.turn.economy.income[side], r.turn.economy.upkeep[side] = 9, 10
        self.cpu.mem_write(self.income+2*side,struct.pack("<h",9))
        self.cpu.mem_write(self.upkeep+2*side,struct.pack("<h",10))
        r.turn.gold[side] = 39
        r.write_word(0x185+20*side,39)
        for i in range(r.n):
            r.queues[i].remaining = 0
            r.queues[i].vectoring = 1
            self.cpu.mem_write(self.map_data+0x157d+65*i,city_image(i))
        self.run("computerProduction", instruction_limit=1800000)
        lib.w2c_computerProduction(ct.byref(r.turn))
        compare_queues("treasury early return")
        print(f"{self.version}: 15 city roles, flying purchases, four supply routes and a deficit matched.",flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for n in ("library", "research", "install"):
        parser.add_argument(n, type=Path)
    parser.add_argument("--edition", choices=VERSIONS, action="append")
    args = parser.parse_args()
    if not __debug__:
        raise SystemExit("Run without -O to enable comparisons")
    lib = ct.CDLL(str(args.library.resolve()))
    for edition in args.edition or VERSIONS:
        folder, digest = VERSIONS[edition]
        binary = (args.research / "references/local-builds" / folder / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(binary).hexdigest() == digest
        d = ComputerDOS(binary, edition, args.research / "decompilation" / ("classic-" + edition), args.install)
        try:
            check(d, lib, args.install / "TUTORIA/TUTORIA.SCN", (args.install / "TERRAIN0/ARMYTYPE.DAT").read_bytes(),
                  22, 0, d.before_order, d.after_opening)
        except Exception:
            print(f"DOS position {d.cpu.reg_read(UC_X86_REG_CS)+0x1000:04x}:{d.cpu.reg_read(UC_X86_REG_IP):04x}")
            raise
