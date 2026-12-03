"""Exercise the actual W2DPLAY entry on the unmodified Round A save on Windows or in DOSBox."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

COMMANDS = ("city 4", "build 1", "phase", "stop", "cities", "armies", "quit")

def transcript(executable, save, dosbox, army_set=None):
    commands = list(COMMANDS)
    if army_set:
        commands[-1:] = ["army 12", "move 48 110", "end", "begin", "army 25", "move 40 69", "army 14", "move 55 79", "attack 55 79", "armies", "quit"]
    script = ("\r\n".join(commands) + "\r\n").encode("ascii")
    if not dosbox:
        command = [str(executable), str(save)]
        if army_set: command.append(str(army_set))
        result = subprocess.run(command, input=script, capture_output=True, check=True)
        return result.stdout.decode("ascii")
    with tempfile.TemporaryDirectory() as directory:
        work=Path(directory)
        shutil.copyfile(executable,work/"GAME.EXE")
        shutil.copyfile(save,work/"ROUND.SAV")
        if army_set: shutil.copyfile(army_set,work/"TOURNAM.DAT")
        (work/"INPUT.TXT").write_bytes(script)
        (work/"RUN.BAT").write_bytes(
            b"@echo off\r\nGAME.EXE ROUND.SAV" + (b" TOURNAM.DAT" if army_set else b"") +
            b" < INPUT.TXT > OUTPUT.TXT\r\nif errorlevel 1 goto failed\r\necho PASS>PASS.TXT\r\n:failed\r\n"
        )
        config=work/"dosbox.conf"
        config.write_text("[sdl]\nfullscreen=false\n[cpu]\ncycles=max\n[mixer]\nnosound=true\n"
                          "[autoexec]\nmount c .\nc:\ncall RUN.BAT\nexit\n",encoding="ascii")
        subprocess.run([str(dosbox),"-conf",str(config)],cwd=work,check=True,capture_output=True,
                       env=dict(os.environ,SDL_VIDEODRIVER="dummy",SDL_AUDIODRIVER="dummy"),
                       creationflags=getattr(subprocess,"CREATE_NO_WINDOW",0),timeout=45)
        assert (work/"PASS.TXT").exists(), (work/"OUTPUT.TXT").read_text(encoding="cp437",errors="replace")[-900:]
        assert (work/"PASS.TXT").read_text().strip()=="PASS"
        return (work/"OUTPUT.TXT").read_text(encoding="cp437")

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("executable",type=Path)
    p.add_argument("--research",type=Path,required=True)
    p.add_argument("--dosbox",type=Path)
    p.add_argument("--army-set",type=Path)
    args=p.parse_args()
    if not __debug__:raise SystemExit("Enable Python assertions.")
    save=args.research/"references/tournament/A19T21S1.SAV"
    def digest():
        return hashlib.sha256(save.read_bytes()).hexdigest()
    known="434e82c2cf2e7ddc6015f611883fa34c92636b5570705e1dbbda53045e463677"
    assert digest()==known
    if args.army_set:
        assert hashlib.sha256(args.army_set.read_bytes()).hexdigest()=="724160028ba855bfcb35fa74617ba55249ea6c9dcc9df7bbd1c38b6bfcb3973c"
    result=transcript(args.executable.resolve(),save.resolve(),args.dosbox,args.army_set)
    expected=("RoundA  |  saved turn 20  |  side 4  |  0 gold",
              "4  Beijing", "slot 2  unit 21  2 phases (producing)",
              "slot 1  unit 13  1 phase", "(producing)",
              "Recruited armies: 0.", "4  Beijing           idle",
              "unit 28  (55,90)  movement 26  strength 6")
    if args.army_set:
        expected += ("Army 279 selected at (47,110).", "Army 279 at (48,110), movement 17.",
                     "Turn 21, side 0, 0 gold.", "Side 0 is ready for orders.",
                     "Army 25 selected at (72,54).", "Army 25 at (63,63), movement 9. Movement exhausted.",
                     "Army 45 selected at (55,77).", "Use attack 55 79 to engage.", "The defending army won the battle.")
    pos=0
    for text in expected:
        found=result.find(text,pos)
        assert found>=0,(text,result[pos:pos+250])
        pos=found+len(text)
    assert digest()==known
    print("Round A loaded at turn 20; Beijing build, phase, stop, city and army inspection passed.")
    if args.army_set: print("Two players issued army orders across the turn 20 to 21 handoff and resolved the field battle.")

if __name__=="__main__":main()
