"""Run the Classic setup menu, personality load and computer city orders in the original executables."""

import argparse
import csv
import ctypes as ct
import hashlib
import struct
from pathlib import Path
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_CS, UC_X86_REG_DX, UC_X86_REG_IP, UC_X86_REG_SP

from compare_dos import VERSIONS, STACK, WORD, Point
from gameplay_dos import U8
from new_world_dos import NewWorldDOS, check
from overlay_dos import load_overlay
from play_dos import configure_end
from production_dos import army_bytes
from random_dos import Random
from turn_dos import Service


class Plan(ct.Structure):
    _fields_ = [("active", WORD), ("opponent", WORD), ("target", WORD), ("donor", WORD * 4),
                ("objectives", WORD * 6), ("fields_1a", WORD * 6), ("objective_cost", WORD * 6),
                ("objective_priority", WORD * 6), ("party_leader", WORD * 4), ("staging_city", WORD * 6),
                ("fields_52", WORD * 3), ("minimum", WORD), ("flags", WORD)]


class Player(ct.Structure):
    _fields_ = [("settings", WORD * 43), ("role", U8 * 100), ("distance", U8 * 100),
                ("flags", U8 * 100), ("garrison", U8 * 100), ("reserve", U8 * 100),
                ("plan_count", WORD), ("plans", Plan * 4), ("opponents", WORD * 56)]


class Computer(ct.Structure):
    _fields_ = [("player", Player * 8), ("personality", WORD * 8), ("policy", WORD * 8), ("spread", WORD),
                ("cards", (U8 * 103) * 8), ("rng", ct.POINTER(Random)), ("grades", ct.POINTER(ct.c_int8)),
                ("records", ct.POINTER(U8)), ("defence", ct.POINTER(U8)), ("quest_active", WORD*8),
                ("quest_type",WORD*8), ("quest_target",WORD*8), ("last_army",Point), ("target",Point),
                ("encounter",WORD), ("attacker",WORD), ("combat",ct.c_void_p),
                ("quest_hero", WORD * 8), ("quest_goal", WORD * 8), ("quest_progress", WORD * 8),
                ("quest_game_ended", WORD), ("quest_notice", WORD * 8), ("quest_reward_type", WORD * 8),
                ("quest_reward_value", WORD * 8), ("quest_battle_hero", WORD),
                ("last_neutral_origin", WORD), ("last_neutral_target", WORD)]


class CityBattle(Exception):
    pass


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
        ai_handles = self.ds * 16 + self.word(n + 0x1f)
        self.handles[1200] = self.GRAPH
        self.locked_ai = self.ds * 16 + self.word(n + 0x2e)
        self.cpu.mem_write(self.ready_ai, b"\x01\x00")
        self.cpu.mem_write(ai_handles, b"".join(struct.pack("<HH", ct.sizeof(Player) * i, self.AI_SEG)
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
            if seg in (self.AI_SEG,self.GRAPH):
                cpu.reg_write(UC_X86_REG_AX, off)
                cpu.reg_write(UC_X86_REG_DX, seg)
                return
        super().service(cpu, addr, size, data)

    def before_order(self, d, lib, r, s, w, rng, expected_cards=("CARDS/K000.CRD",)):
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
        if expected_cards is not None:
            assert tuple(self.card_reads) == expected_cards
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
        self.restore_strategy()
        self.cpu.mem_write(self.locked_ai, struct.pack("<HH", 7 * ct.sizeof(Player), self.AI_SEG))
        self.cpu.mem_write(self.locked_ai-4, struct.pack("<HH", 0, self.GRAPH))
        self.reply = lambda job: 1 if job in (2,5) else 0xffffffff if job == 8 else 0
        def service(_, event, arg):
            if event in (15, 25, 36):
                return lib.w2c_dice(ct.byref(rng), 1, arg, {15:-1,25:-2,36:0}[event])
            return 0
        r.turn.service = Service(service)
        self.run("endTurn", instruction_limit=90000000)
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
        attack_round = 3 if self.version == "1.11" else 2
        for round_no in range(2,attack_round+1):
            try:
                self.run("endTurn", instruction_limit=90000000)
            except CityBattle as exc:
                assert round_no == attack_round
                target = exc.args
            else:
                assert round_no < attack_round, "Original did not reach city combat"
            lib.w2c_endTurn(ct.byref(r.turn))
            for i in range(r.n):
                r.source[0x157d + 65*i + 47] = w.region[i]
            r.check((self.version,"recruitment and march",round_no))
            equal(self.version,("computer evaluation",round_no),self.ai.player,self.cpu.mem_read(self.AI_SEG * 16,ct.sizeof(self.ai.player)))
            equal(self.version,("computer RNG",round_no),rng,self.cpu.mem_read(self.rng_state,4))
            after = sum(a.owner == 7 and a.type == unit for a in r.armies)
            assert after == before + round_no - 1
        assert r.turn.round == attack_round and r.rules.current_side == 7
        assert (self.ai.target.x, self.ai.target.y, self.ai.encounter, self.ai.attacker) == (*target[:2], 5, 5)
        assert target == (40, 55, 1)
        a = r.armies[self.ai.attacker]
        assert (a.position.x, a.position.y, a.points) == (41, 54, 3)
        print(f"{self.version}: Skullcrag recruited unit {unit}. In round {attack_round}, army 5 marched to 41,54 with three points and attacked the city at 40,55.", flush=True)
        self.controlled_orders(lib, r, s, w, city)
        self.compare_late_garrisons(lib, r, rng, city)
        self.compare_garrison_rosters(lib, r, city)

    def compare_late_garrisons(self, lib, r, rng, city):
        side = r.rules.current_side
        p = self.ai.player[side]
        player_address = self.AI_SEG * 16 + side * ct.sizeof(Player)
        city_position = r.cities[city].position
        army_address = self.pool_seg * 16 + self.pool_off
        lib.w2c_positionCityGarrison.argtypes = [ct.POINTER(type(r.turn)), ct.c_int, ct.c_int]
        lib.w2c_positionCityGarrison.restype = ct.c_int
        initial_armies = bytes(r.armies)
        initial_tiles = bytes(r.tiles)
        initial_player = bytes(p)
        initial_count = r.world.army_count
        r.rules.hidden_map = 0
        r.write_word(0x124, 0)
        self.cpu.hook_del(self.battle_hook)
        if self.version == "1.11":
            self.alias("reduceGarrison", "positionGarrison", 7)
            self.alias("garrisonMessage", "reduceGarrison", 4)
            self.load("garrisonMessage")
        for force, weak, deficit in ((0, 1, 1), (0, 0, 0), (1, 1, 1)):
            ct.memmove(ct.addressof(p), initial_player, len(initial_player))
            ct.memmove(ct.addressof(r.tiles), initial_tiles, len(initial_tiles))
            r.world.army_count = 9
            r.write_word(0x181, 9)
            r.turn.gold[side] = 40 if deficit else 300
            r.write_word(0x185 + 20 * side, r.turn.gold[side])
            r.turn.economy.income[side], r.turn.economy.upkeep[side] = (10 if deficit else 30), 12
            for value, address in ((r.turn.economy.income[side], self.income), (12, self.upkeep)):
                self.cpu.mem_write(address + 2 * side, struct.pack("<h", value))
            p.role[city], p.distance[city], p.garrison[city] = 5, 14, 7
            for index in range(9):
                army = r.armies[index]
                army.position = city_position
                army.owner, army.type, army.upkeep = side, 2 + index % 3, 2
                army.base_movement, army.strength = 14, (2 if weak else 4)
                army.flags = 0x0201
                army.orders = 0
                army.vector = 0
                army.arrival = 255
            lib.w2c_refreshMapOwners(ct.byref(r.world))
            self.cpu.mem_write(self.tile_base, bytes(r.tiles))
            self.cpu.mem_write(army_address, b"".join(map(army_bytes, r.armies[:9])))
            self.cpu.mem_write(player_address, bytes(p))
            self.cpu.mem_write(self.rng_state, bytes(rng))
            label = self.version, "late garrison", force, weak, deficit
            result = self.run("positionGarrison", city, force, instruction_limit=1200000)
            assert result == lib.w2c_positionCityGarrison(ct.byref(r.turn), city, force)
            equal(label, "army pool", b"".join(map(army_bytes, r.armies[:9])), self.cpu.mem_read(army_address, 9 * 22))
            equal(label, "map", r.tiles, self.cpu.mem_read(self.tile_base, len(initial_tiles)))
            equal(label, "strategy", p, self.cpu.mem_read(player_address, ct.sizeof(Player)))
            equal(label, "random state", rng, self.cpu.mem_read(self.rng_state, 4))
            count = sum(army.owner == side for army in r.armies[:9])
            if weak and not force:
                assert count < 9
            print(*label, count, "remaining", flush=True)
        ct.memmove(ct.addressof(r.armies), initial_armies, len(initial_armies))
        r.world.army_count = initial_count
        r.write_word(0x181, initial_count)
        self.cpu.mem_write(army_address, b"".join(map(army_bytes, r.armies)))

    def compare_garrison_rosters(self, lib, r, city):
        # Vary hero, flight, movement and specialty thresholds as well as the small-garrison table.
        p = self.ai.player[7]
        for hidden in (0,1):
            r.rules.hidden_map = hidden
            r.write_word(0x124,hidden)
            for x,y in ((-1,-1),(0,0),(51,50),(57,64),(111,155)):
                point = Point(x,y)
                assert self.run("visibleArmy",x,y) == lib.w2c_visibleNearArmy(ct.byref(r.turn),point)
                for owner in (-1,0,7):
                    assert self.run("nearestArmy",x,y,owner) == lib.w2c_nearestArmyDistance(ct.byref(r.turn),point,owner)
        for attitude in range(4):
            other = r.cities[1]
            other.owner = 0
            self.cpu.mem_write(self.map_data+0x157d+65+21,b"\0")
            r.relations[7*8] = attitude
            self.cpu.mem_write(self.map_data+0x153b+7*8,bytes([attitude]))
            assert self.run("wantedGarrison",city) == lib.w2c_wantedGarrison(ct.byref(r.turn),city)
        a = r.armies[5]
        army_off = self.pool_off+5*22
        for order,index in ((0,0),(1,0),(1,1),(2,1),(3,0),(4,0)):
            self.run("orderTarget",army_off,self.pool_seg,order,index)
            lib.w2c_setArmyOrderTarget(ct.byref(r.turn),ct.byref(a),order,index)
            equal(self.version,("order destination",order,index),army_bytes(a),self.cpu.mem_read(self.pool_seg*16+army_off,22))
        for i in range(24):
            a = r.armies[i]
            a.type = 28 if i in (1,7) else (i*7)%28
            a.base_movement, a.strength = 8 + i%13, 1 + i%7
            self.cpu.mem_write(self.pool_seg*16+self.pool_off+22*i,army_bytes(a))
        for i in range(29):
            r.traits[6*i:6*i+6] = (int(i%4 == 0),int(i%3 == 0),int(i%5 == 0),0,int(i%6 == 0),i%4)
        self.cpu.mem_write(self.traits,bytes(r.traits))
        for mode in range(3):
            p.role[city] = 7 if mode else 3
            p.distance[city] = mode*4
            for i in range(4):
                p.plans[i].active = int(i == 0 and mode != 0)
                p.plans[i].target, p.plans[i].flags, p.plans[i].minimum = city,(16,8,32)[mode],11
            self.cpu.mem_write(self.AI_SEG*16+7*ct.sizeof(Player),bytes(p))
            for count in range(25):
                data = (WORD*24)(*range(24))
                result = (WORD*24)(*([-1]*24))
                sp = STACK*16 + 0xe000
                self.cpu.mem_write(sp,bytes(data))
                self.cpu.mem_write(sp+64,bytes(result))
                actual = self.run("rankGarrison",city,count,0xe000,STACK,0xe040,STACK)
                expected = lib.w2c_rankGarrison(ct.byref(r.turn),city,count,data,result)
                assert actual == expected,(self.version,mode,count,actual,expected)
                equal(self.version,("ranked units",mode,count),result,self.cpu.mem_read(sp+64,48))
                equal(self.version,("consumed roster",mode,count),data,self.cpu.mem_read(sp,48))
        print(f"{self.version}: 75 garrison rankings matched, including specialty units, heroes and flight plans.",flush=True)

    def restore_strategy(self):
        # Decode direct near calls from the EXE. Several Ghidra cross-references in 1.11
        # print an overlapping segment's alias instead of the caller's original CS.
        rows = {r["address"]: r for r in csv.DictReader((self.folder / "functions.tsv").open(), delimiter="\t")}
        def target(name, parent, index):
            seg, ip = self.entries[parent]
            row = self.edges_from(parent)[index]
            caller = f"{seg+0x1000:04x}:{ip:04x}"
            offset = int(row["call_site"][5:],16)
            pos = int(rows[caller]["original_file_offset"],16) + offset-ip
            if self.binary[pos] == 0xe8:
                self.entries[name] = seg, (offset+3+struct.unpack_from("<h",self.binary,pos+1)[0]) & 65535
            else:
                self.alias(name,parent,index)
        target("computerTurn","originalComputer",27)
        assert len(self.edges_from("computerTurn")) == 69
        for index in (9,20,35,29,23,32,6,41,45,11):
            name = f"phase{index}"
            target(name,"computerTurn",index)
            load_overlay(self,self.binary,self.folder,name,full_segment=True)
        # Leave the movement and city resolution resident. Install just the missing
        # overlay entry points outside the strategy segments, preserving DOS service hooks.
        for name,parent,index in (
            ("positionGarrison","phase32",0), ("rankGarrison","positionGarrison",6),
            ("wantedGarrison","positionGarrison",5),
            ("selectGroup","phase23",0), ("nextArmy","phase23",3),
            ("chooseCity","phase35",0), ("muster","chooseCity",3), ("chooseTarget","muster",2),
            ("nearestArmy","muster",0), ("visibleArmy","nearestArmy",0),
            ("issueOrder","chooseTarget",4), ("orderTarget","issueOrder",2), ("targetCorner","orderTarget",0),
            ("marchStack","chooseTarget",6), ("markDone","marchStack",2), ("refresh","selectGroup",6),
            ("refreshHero","selectGroup",7), ("estimate","chooseTarget",2)):
            target(name,parent,index)
            if name in ("selectGroup","nextArmy","visibleArmy","issueOrder","orderTarget","targetCorner",
                        "markDone","refresh","refreshHero","estimate"):
                self.load(name)
        if self.version == "1.11":
            target("encounterCity","marchStack",3)
            self.load("encounterCity")
            for i in (4,5):  # print and store the debug message identifying the encountered city
                self.omit("marchStack",i)
        # Debug logging, graphics/sound and memory handles that the test keeps fixed.
        calls = self.edges_from("computerTurn")
        for i,edge in enumerate(calls):
            if i in (0,1,2,4,62,65,66,68) or edge["callee"] in (calls[5]["callee"],calls[7]["callee"]):
                self.omit("computerTurn",i)
        pc = self.far_target(self.site("estimate",0))
        def at_battle(cpu,address,size,_):
            sp = STACK*16 + cpu.reg_read(UC_X86_REG_SP) + 4
            raise CityBattle(*struct.unpack("<3h",cpu.mem_read(sp,6)))
        self.battle_hook = self.cpu.hook_add(UC_HOOK_CODE,at_battle,begin=pc,end=pc)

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
