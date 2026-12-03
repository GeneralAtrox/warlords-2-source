"""Compare native and 16-bit first-turn output on seven local Classic scenarios."""

import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile


def run(native, dos, dosbox, install, save=None):
    names = ("DRAGON", "ERYTHEA", "HADESHA", "ISLADIA", "RANDOM", "SORCERY", "TUTORIA")
    with tempfile.TemporaryDirectory() as directory:
        work = Path(directory)
        shutil.copyfile(dos, work / "W2START.EXE")
        army_file = install / "TERRAIN0/ARMYTYPE.DAT"
        shutil.copyfile(army_file, work / "UNITS.DAT")
        (work / "CARDS").mkdir()
        shutil.copyfile(install / "CARDS/K000.CRD", work / "CARDS/K000.CRD")
        expected = {}
        batch = ["@echo off"]
        for name in names:
            base = install / name / name
            for ext in (".SCN", ".MAP", ".RD", ".ITM"):
                shutil.copyfile(base.with_suffix(ext), work / (name + ext))
            for version in ("1.02", "1.02a", "1.11"):
                output = subprocess.run(
                    [native, base, army_file, version, "1"], check=True, capture_output=True
                )
                lines = output.stdout.decode("cp437").splitlines()
                if len(lines) < 4 or "Round 1, side 0" not in lines[1] or "Queued unit " not in lines[-1]:
                    raise ValueError((name, version, lines))
                out = f"O{len(expected):02}.TXT"
                expected[out] = lines
                batch += [f"W2START {name} UNITS.DAT {version} 1 > {out}", "if errorlevel 1 goto failed"]
        sessions = [
            ("TUTORIA", install / "TUTORIA/TUTORIA", ["1", "--play", "--seed", str(seed)],
             ["move 3 58 64", "end", "armies", "end"],
             ["58,64", "Army 5 " + result + " Dragonwood at 40,55. " + losses])
            for seed, result, losses in ((22, "was defeated at", "Attacker losses 1, defender losses 0."),
                                         (23, "captured", "Attacker losses 0, defender losses 1."))
        ]
        for choice, gold in (("occupy",434), ("pillage",684), ("sack",709), ("raze",434)):
            sessions.append(("TUTORIA", install/"TUTORIA/TUTORIA", ["1","--play","--seed","22"],
                             ["move 3 50 69",choice,"cities","end"],
                             ["Army 3 captured Zekond at 50,69", "pillage (250 gold), sack (275 gold)",
                              f"City 3: {choice}. Treasury {gold}.", "Round 2, side 0, gold"]))
        sessions.append(("TUTORIA", install/"TUTORIA/TUTORIA", ["1","--play","--seed","1"],
                         ["move 3 50 69","end"], ["Army 3 was defeated at Zekond", "Round 2, side 0, gold"]))
        for seed, outcome, losses in ((1,"won","0, defender losses 1"),(22,"lost","1, defender losses 0")):
            checks = [f"Army 5 {outcome} the field battle at 41,54. Attacker losses {losses}."]
            if seed == 1:
                checks.append("Army 5 captured Dragonwood at 40,55.")
            sessions.append(("TUTORIA",install/"TUTORIA/TUTORIA",["1","--play","--seed",str(seed)],
                             ["move 3 41 54","end"]*3,checks))
        if save:
            shutil.copyfile(save, work / "ROUND.SAV")
            sessions.append(
                (
                    "ROUND.SAV",
                    save,
                    ["--resume"],
                    ["move 16 82 24", "end"],
                    ["Round 20, side 4, gold 2694", "Round 20, side 6"],
                )
            )
            for seed, result, lost, killed in ((1,"lost",1,2),(42,"won",0,5)):
                sessions.append(("ROUND.SAV", save, ["--resume","--seed",str(seed)],
                                 ["end","end","end","move 8 101 78","end"],
                                 [f"Army 8 {result} the field battle at 101,78. Attacker losses {lost}, defender losses {killed}.",
                                  "Round 21, side 4, gold"]))
            for seed, result, lost, killed in ((1,"won",2,5),(2,"lost",3,2),(42,"won",1,5)):
                orders = ["end","end","end","step 8 e"]
                required = ["Group of 3 stepped E (result 3).",
                            f"Army 8 {result} the field battle at 101,78. Attacker losses {lost}, defender losses {killed}."]
                if seed == 42:
                    orders += ["step 8 w","step 8 e"]*7
                    required += ["Group of 2 stepped W (result 0).","Group of 2 stepped W (result 2)."]
                sessions.append(("ROUND.SAV",save,["--resume","--seed",str(seed)],
                                 orders+["end"],required+["Round 21, side 4, gold"]))
            hero_turn = ["end", "end", "end"]
            regroup = hero_turn + ["select 5", "portraits", "split", "toggle 11", "toggle 5", "toggle 5",
                                   "portrait 26", "join", "split", "toggle 11", "portraits"]
            for direction, outcome in (("W", "Army 11: Spiders at 90,86"),
                                       ("S", "won the field battle at 91,87. Attacker losses 1, defender losses 7.")):
                sessions.append(("ROUND.SAV", save, ["--resume", "--seed", "42"],
                                 regroup + ["step 5 " + direction, "armies", "end"],
                                 ["Selected group of 1 led by army 11.", "Selected group of 2 led by army 5.",
                                  "Group of 2 stepped " + direction, outcome, "Round 21, side 4, gold"]))
            sessions.append(("ROUND.SAV", save, ["--resume", "--seed", "42"],
                             ["select 47", "split", "toggle 47", "portrait 77", "join", "moveall", "armies", "end"],
                             ["Selected group of 3 led by army 122.", "Army 47: Dwarves at 47,49",
                              "Round 20, side 6, gold"]))
            sea = hero_turn + ["select 5","route 92 93","moveall","armies"]
            for selection_check in (True,False):
                orders = ["drop 5 9"] + (["select 5"] if selection_check else [])
                orders += ["end"]*4 + ["select 5","armies","end"]
                sessions.append(("ROUND.SAV",save,["--resume","--seed","42"],sea+orders,
                                 ["Army 5: Hero at 92,93 with 17 movement points.",
                                  "Hero 5 dropped item 9.","7 armies sank.","Round 22, side 4, gold"]))
            sessions.append(("ROUND.SAV",save,["--resume","--seed","42"],
                             sea+["step 5 N","end","end","end","end","select 5","armies","end"],
                             ["Group of 8 stepped N (result 0).","Selected army 5 at 92,92.",
                              "Army 11: Spiders at 92,92", "Round 22, side 4, gold"]))
            sessions.append(("ROUND.SAV",save,["--resume"],["moveall","moveall","armies","end"],
                             ["Finished assigned moves.","Army 115: Dwarves at 36,39 with 2 movement points.",
                              "Army 47: Dwarves at 47,49", "Round 20, side 6, gold"]))
            sessions.append(("ROUND.SAV",save,["--resume"],
                             ["select 47","skip","moveall","armies"] + ["end"]*4 + ["moveall","armies","end"],
                             ["Selected army 122 at 46,49.", "Selected army 166 at 12,30.",
                              "Army 47: Dwarves at 46,49 with 20 movement points.",
                              "Army 47: Dwarves at 47,49 with 18 movement points.", "Round 21, side 6, gold"]))
            for dest, first, second in ((49,(49,14),(49,20)),(60,(59,2),(60,18)),(68,(46,20),(46,20))):
                orders = ["select 47","route 46 49",f"route {dest} 49","moveall","armies"]
                orders += ["end"]*4 + ["moveall","armies","end"]
                sessions.append(("ROUND.SAV",save,["--resume"],orders,
                                 ["Cleared the group's route.", "No route." if dest==68 else f"Assigned the group a route to {dest},49.",
                                  f"Army 47: Dwarves at {first[0]},49 with {first[1]} movement points.",
                                  f"Army 47: Dwarves at {second[0]},49 with {second[1]} movement points.",
                                  "Round 21, side 6, gold"]))
            equipment = ["inventory 5", "plant 5", "step 5 W", "plant 5", "inventory 5",
                         "drop 5 9", "drop 5 18", "drop 5 8", "inventory 5", "take 5 2",
                         "take 5 18", "take 5 8", "take 5 9", "inventory 5", "step 5 W", "end"]
            sessions.append(("ROUND.SAV", save, ["--resume", "--seed", "42"], hero_turn + equipment,
                             ["Group of 8 stepped W (result 0).", "The hero cannot plant their standard here.",
                              "Hero 5 planted standard 2 at 90,86.", "Item 2: Orange Standard (on ground).",
                              "Hero 5: item bonuses battle 2, command 3, flight items 0.",
                              "Hero 5: item bonuses battle 4, command 6, flight items 1.",
                              "Round 21, side 4, gold"]))
            for drop, points in ((False, 19), (True, 7)):
                orders = (["drop 5 9"] if drop else []) + ["move 5 88 81", "end"]
                sessions.append(("ROUND.SAV", save, ["--resume", "--seed", "42"], hero_turn + orders,
                                 [f"Army 5 now at 88,81 with {points} movement points (result 0).",
                                  "Round 21, side 4, gold"]))
            for grouped, seed, drop, lost, killed in ((True,42,False,1,7),(True,4,False,4,7),
                                                      (False,1,False,0,7),(False,2,False,1,4),
                                                      (False,1,True,1,2)):
                orders = [f"drop 5 {i}" for i in (2,4,6,8,18,19)] if drop else []
                orders += ["step 5 S" if grouped else "move 5 91 87", "end"]
                result = "won" if killed == 7 else "lost"
                expected_battle = (f"Army 5 {result} the field battle at 91,87. "
                                   f"Attacker losses {lost}, defender losses {killed}.")
                sessions.append(("ROUND.SAV", save, ["--resume", "--seed", str(seed)],
                                 hero_turn + orders, [expected_battle, "Round 21, side 4, gold"]))
            for party, seed, lost, killed in ((True,1,7,3),(False,1,7,0),(False,2,3,1)):
                orders = ["step 5 W" if party else "move 5 90 86", "end", "step 25 NW", "end"]
                result = "lost" if lost == 7 else "won"
                sessions.append(("ROUND.SAV", save, ["--resume", "--seed", str(seed)], hero_turn + orders,
                                 ["Group of 7 stepped NW (result 3).",
                                  f"Army 125 {result} the field battle at 90,86. Attacker losses {lost}, defender losses {killed}.",
                                  "Round 21, side 6, gold"]))
            for action, gold in (("occupy",3101),("pillage",3601),("sack",3751),("raze",3101)):
                orders = hero_turn + ["end", "step 56 W", action, "end"]
                sessions.append(("ROUND.SAV", save, ["--resume", "--seed", "17"], orders,
                                 ["Army 180 captured Sydney at 100,78. Attacker losses 1, defender losses 3.",
                                  f"City 12: {action}. Treasury {gold}.", "Round 21, side 6, gold"]))
            sessions.append(("ROUND.SAV", save, ["--resume", "--seed", "1"], hero_turn + ["end", "step 56 W", "end"],
                             ["Army 180 was defeated at Sydney at 100,78.", "Round 21, side 6, gold"]))
            sessions.append(("ROUND.SAV", save, ["--resume", "--seed", "1"],
                             hero_turn + ["step 5 W", "end", "step 25 N", "pillage", "end"],
                             ["Army 125 captured Garmisch-P at 91,86. Attacker losses 1, defender losses 2.",
                              "City 30: pillage. Treasury 3601.", "Round 21, side 6, gold"]))
            sessions.append(("ROUND.SAV", save, ["--resume","--seed","1"],
                             hero_turn + ["move 5 105 94", "occupy", "end"],
                             ["Army 5 captured C. d'Ampezzo at 105,94. Attacker losses 0, defender losses 5.",
                              "City 41: occupy. Treasury 34.", "Round 21, side 4, gold"]))
            reduce_garrison = [f"move {i} 90 86" for i in (5,11,26,27,32,84)]
            sessions.append(("ROUND.SAV", save, ["--resume","--seed","1"],
                             hero_turn + reduce_garrison + ["end", "step 25 N", "occupy", "end"],
                             ["Army 125 captured Garmisch-P at 91,86. Attacker losses 3, defender losses 4.",
                              "Round 21, side 6, gold"]))
            sessions.append(("ROUND.SAV", save, ["--resume","--seed","1"],
                             hero_turn + ["end", "step 25 N", "end"],
                             ["Army 125 was defeated at Garmisch-P at 91,86. Attacker losses 7, defender losses 4.",
                              "Round 21, side 6, gold"]))
            reinforce = hero_turn + ["end", "move 147 84 69", "move 43 84 69", "end", "end", "end", "move 5 84 69"]
            for seed, tail, battle in ((1,["occupy"],"captured Seoul at 84,70. Attacker losses 0, defender losses 8."),
                                       (2,[],"was defeated at Seoul at 84,70. Attacker losses 1, defender losses 4.")):
                sessions.append(("ROUND.SAV", save, ["--resume","--seed",str(seed)], reinforce + tail + ["end"],
                                 ["Army 5 " + battle, "Round 22, side 4, gold"]))
            for seed, outcome, counts in ((1,"lost",(1,0)),(24,"won",(0,1))):
                orders = hero_turn + ["move 5 88 81", "end", "move 125 88 81", "end"]
                sessions.append(("ROUND.SAV", save, ["--resume","--seed",str(seed)], orders,
                                 [f"Army 125 {outcome} the field battle at 88,81. Attacker losses {counts[0]}, defender losses {counts[1]}.",
                                  "Round 21, side 6, gold"]))
            for seed, outcome, counts in ((1,"won",(0,7)),(2,"lost",(1,4))):
                orders = hero_turn + ["next", "end", "defend 25"] + ["end"]*7 + ["move 5 91 87", "end"]
                sessions.append(("ROUND.SAV", save, ["--resume","--seed",str(seed)], orders,
                                 ["No available army.", "Ordered 7 to defend at 91,87.",
                                  f"Army 5 {outcome} the field battle at 91,87. Attacker losses {counts[0]}, defender losses {counts[1]}.",
                                  "Round 23, side 4, gold"]))
        for n, (short, base, args, commands, checks) in enumerate(sessions):
            for v, version in enumerate(("1.02", "1.02a", "1.11")):
                inp = f"I{n}{v}.TXT"
                computer_attack = commands[0] == "move 3 58 64"
                remaining = ["end"] if computer_attack and version == "1.11" else []
                field_attack = commands[0] == "move 3 41 54"
                if field_attack and version == "1.11":
                    remaining = ["move 3 41 54", "end"]
                data = ("\r\n".join(commands + remaining + ["quit"]) + "\r\n").encode("ascii")
                (work / inp).write_bytes(data)
                output = subprocess.run(
                    [native, base, army_file, version, *args], input=data, check=True, capture_output=True
                )
                words = output.stdout.decode("cp437")
                required = checks + ([f"Round {4 if version == '1.11' else 3}, side 0, gold"] if computer_attack else [])
                if field_attack:
                    required.append(f"Round {5 if version == '1.11' else 4}, side 0, gold")
                if any(line not in words for line in required):
                    raise ValueError((short, version, words))
                out = f"O{len(expected):02}.TXT"
                expected[out] = words.splitlines()
                batch += [
                    f"W2START {short} UNITS.DAT {version} {' '.join(args)} < {inp} > {out}",
                    "if errorlevel 1 goto failed",
                ]
        batch += ["echo PASS>STATUS.TXT", "goto done", ":failed", "echo FAIL>STATUS.TXT", ":done"]
        (work / "RUN.BAT").write_bytes(("\r\n".join(batch) + "\r\n").encode("ascii"))
        config = work / "dosbox.conf"
        config.write_text(
            "[sdl]\nfullscreen=false\n[dosbox]\nmemsize=8\n[cpu]\ncycles=max\n[mixer]\nnosound=true\n[autoexec]\nmount c .\nc:\ncall RUN.BAT\nexit\n",
            encoding="ascii",
        )
        subprocess.run(
            [dosbox, "-conf", config],
            cwd=work,
            env=dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy"),
            # Each new game now calculates the original route graph for up to 80 cities.
            timeout=max(180, 20 * len(expected)),
            check=True,
            capture_output=True,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
        )
        for filename, lines in expected.items():
            result = (work / filename).read_text(encoding="cp437").splitlines()
            if lines != result:
                raise ValueError((filename, lines, result))
        if (work / "STATUS.TXT").read_text().strip() != "PASS":
            raise SystemExit("DOS program failed")
        print(f"{len(expected)} scenario and multi-turn sessions matched on Windows and DOS.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for n in ("native", "dos", "dosbox", "install"):
        parser.add_argument(n, type=Path)
    parser.add_argument("--save", type=Path)
    args = parser.parse_args()
    run(
        *(getattr(args, n).resolve() for n in ("native", "dos", "dosbox", "install")),
        save=args.save.resolve() if args.save else None,
    )
