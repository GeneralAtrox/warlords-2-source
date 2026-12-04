"""Capture exact 640x480 frames from the ORIGINAL Warlords II Classic in DOSBox on MAGNUS.

    py -3.12 tools/capture_original.py "wait 3000; shot first; click 156 188; wait 1500; shot chooser; key esc; shot back"
    options: --exe WARLORD2.EXE|START.EXE  --out DIR  --timeout SECONDS

Steps (separated by ';'):  wait MS | waitdraw [MAXMS] | shot NAME | click X Y | rclick X Y | move X Y
                           key NAME[+NAME] (esc enter space tab f1..f12 a..z 0..9 up down left right, ctrl+/alt+/shift+ prefixes)
                           type TEXT
X,Y are in the game's 640x480 space. Frames are DOSBox's own Ctrl+F5 PNGs (pixel exact).
How it works: this script uploads runner (below) to MAGNUS, starts it as a /it scheduled task in the logged-on
user's desktop session (ssh has none), waits (bounded), copies the PNGs back, and deletes the run on MAGNUS.
Everything on MAGNUS is under C:\\dpx\\warlords-2-source\\ (dosbox, capture). Needs DOSBox copied to ...\\dosbox.
"""
import argparse, json, subprocess, sys, tempfile, time
from pathlib import Path

HOST = "magnus"
ROOT = r"C:\dpx\warlords-2-source"
PY = r"C:\Python312\python.exe"
CAP = ROOT + r"\capture"
OUT = Path(__file__).resolve().parent.parent / ".work" / "frontend" / "original"

RUNNER = r'''
import ctypes, json, os, shutil, subprocess, sys, time
from ctypes import wintypes as W
root = r"C:\dpx\warlords-2-source"
if sys.argv[1] == "--wait":                      # bounded wait for a run to finish
    d, n = sys.argv[2], int(sys.argv[3]); t = time.time()
    while time.time() - t < n and not os.path.exists(d + r"\done.txt"): time.sleep(0.5)
    print(open(d + r"\log.txt").read()[-1500:] if os.path.exists(d + r"\log.txt") else "no log"); sys.exit(0)
run = sys.argv[1]; job = json.load(open(run + r"\job.json"))
log = open(run + r"\log.txt", "w")
def say(*a): print(*a, file=log, flush=True)
u = ctypes.windll.user32; g = ctypes.windll.gdi32
try: ctypes.windll.shcore.SetProcessDpiAwareness(2)
except Exception: u.SetProcessDPIAware()
game = run + r"\game"; shots = run + r"\shots"; os.makedirs(shots, exist_ok=True)
shutil.copytree(root + r"\install", game)
open(run + r"\dosbox.conf", "w").write(f"""[sdl]
fullscreen=false
output=surface
windowresolution=original
autolock=false
[dosbox]
memsize=16
captures={shots}
[cpu]
core=normal
cycles=fixed 20000
[mixer]
nosound=true
[speaker]
pcspeaker=false
[autoexec]
mount c "{game}"
c:
{job['exe']}
exit
""")
t0 = time.time()
p = subprocess.Popen([root + r"\dosbox\DOSBox.exe", "-conf", run + r"\dosbox.conf", "-noconsole"], cwd=run, env=dict(os.environ, SDL_VIDEODRIVER="windib"))
say("pid", p.pid)
hwnd = 0
def find():
    r = []
    @ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
    def cb(h, l):
        pid = W.DWORD(); u.GetWindowThreadProcessId(h, ctypes.byref(pid))
        if pid.value == p.pid and u.IsWindowVisible(h): r.append(h)
        return True
    u.EnumWindows(cb, 0); return r[0] if r else 0
try:
    while not hwnd and time.time() - t0 < 20: hwnd = find(); time.sleep(0.1)
    if not hwnd: raise SystemExit("no DOSBox window")
    say("window after %.2fs" % (time.time() - t0))
    def focus():
        if u.GetForegroundWindow() != hwnd: u.SetForegroundWindow(hwnd)
    def client():
        pt = W.POINT(0, 0); u.ClientToScreen(hwnd, ctypes.byref(pt))
        rc = W.RECT(); u.GetClientRect(hwnd, ctypes.byref(rc)); return pt.x, pt.y, rc.right, rc.bottom
    def sample():
        x, y, w, h = client(); dc = u.GetDC(0)
        v = [g.GetPixel(dc, x + w * i // 32 + 3, y + h * j // 24 + 3) for i in range(32) for j in range(24)]
        u.ReleaseDC(0, dc); return v
    def lp(X, Y):
        x, y, w, h = client(); return (int((Y + .5) * h / 480) << 16) | int((X + .5) * w / 640)
    def move(X, Y):                              # posted straight to the window: no dependence on the real pointer
        for dx in (-2, 0): u.PostMessageW(hwnd, 0x200, 0, lp(X + dx, Y)); time.sleep(.15)
    def click(X, Y, b="l"):
        move(X, Y); d, up, m = (0x201, 0x202, 1) if b == "l" else (0x204, 0x205, 2)
        u.PostMessageW(hwnd, d, m, lp(X, Y)); time.sleep(.12); u.PostMessageW(hwnd, up, 0, lp(X, Y)); time.sleep(.1)
    VK = {"esc": 27, "enter": 13, "space": 32, "tab": 9, "up": 38, "down": 40, "left": 37, "right": 39,
          "ctrl": 17, "alt": 18, "shift": 16, "bs": 8, "home": 36, "end": 35, "pgup": 33, "pgdn": 34, "del": 46}
    for i in range(1, 13): VK["f%d" % i] = 111 + i
    def vk(n):
        if n in VK: return VK[n]
        return ord(n.upper())
    def key(spec):
        ks = [vk(k) for k in spec.lower().split("+")]
        for k in ks: u.keybd_event(k, u.MapVirtualKeyW(k, 0), 1 if k in (37, 38, 39, 40, 46, 36, 35, 33, 34) else 0, 0); time.sleep(.06)
        time.sleep(.1)
        for k in reversed(ks): u.keybd_event(k, u.MapVirtualKeyW(k, 0), 2 | (1 if k in (37, 38, 39, 40, 46, 36, 35, 33, 34) else 0), 0); time.sleep(.06)
    for step in job["steps"]:
        a = step.split(); c = a[0]; focus(); say("step", step, "t=%.2f" % (time.time() - t0))
        if c == "wait": time.sleep(int(a[1]) / 1000)
        elif c == "waitdraw":                    # first non-blank picture, then unchanged for 600 ms
            lim = int(a[1]) / 1000 if len(a) > 1 else 30; ts = time.time(); last = None; since = ts; seen = False
            while time.time() - ts < lim:
                s = sample(); blank = len(set(s)) < 4
                if s != last: since = time.time(); last = s
                if not blank: seen = True
                if seen and time.time() - since > .6: break
                time.sleep(.1)
            say("DRAWN at %.2fs after launch (%.2fs after window)" % (since - t0, since - ts))
        elif c == "shot":
            before = set(os.listdir(shots)); key("ctrl+f5"); tt = time.time()
            while time.time() - tt < 5:
                new = [f for f in os.listdir(shots) if f not in before and f.lower().endswith(".png")]
                if new: time.sleep(.2); os.replace(shots + "\\" + new[0], shots + "\\" + a[1] + ".png"); break
                time.sleep(.1)
            else: say("SHOT FAILED", a[1])
        elif c == "click": click(int(a[1]), int(a[2]))
        elif c == "rclick": click(int(a[1]), int(a[2]), "r")
        elif c == "move": move(int(a[1]), int(a[2]))
        elif c == "key": key(a[1])
        elif c == "type":
            for ch in " ".join(a[1:]): key("space" if ch == " " else ch)
        else: say("unknown step", step)
    say("steps done at %.2fs" % (time.time() - t0))
except BaseException as e:
    say("ERROR", repr(e))
finally:
    subprocess.run(["taskkill", "/PID", str(p.pid), "/T", "/F"], capture_output=True)
    shutil.rmtree(game, ignore_errors=True)
    open(run + r"\done.txt", "w").write("1")
'''


def ssh(cmd, timeout):
    r = subprocess.run(["ssh", HOST, cmd], capture_output=True, text=True, timeout=timeout)
    return "\n".join(l for l in (r.stdout + r.stderr).splitlines() if not l.startswith(("**", "Warning")))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("steps"); ap.add_argument("--exe", default="WARLORD2.EXE")
    ap.add_argument("--out", default=str(OUT)); ap.add_argument("--timeout", type=int, default=120)
    ap.add_argument("--keep", action="store_true")
    a = ap.parse_args()
    steps = [s.strip() for s in a.steps.split(";") if s.strip()]
    run = f"{CAP}\\run{int(time.time())}"
    out = Path(a.out); out.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=OUT.parent) as td:
        (Path(td) / "runner.py").write_text(RUNNER)
        (Path(td) / "job.json").write_text(json.dumps({"exe": a.exe, "steps": steps}))
        ssh(f'mkdir {run}', 30)
        subprocess.run(["scp", "-q", str(Path(td) / "runner.py"), str(Path(td) / "job.json"), f"{HOST}:{run.replace(chr(92), '/')}/"],
                       capture_output=True, timeout=60)
    tn = "w2capture"
    ssh(f'schtasks /create /tn {tn} /tr "{PY} {run}\\runner.py {run}" /sc once /st 00:00 /it /f /rl limited', 30)
    print(ssh(f"schtasks /run /tn {tn}", 30))
    print(ssh(f"{PY} {run}\\runner.py --wait {run} {a.timeout}", a.timeout + 40))
    ssh(f"schtasks /delete /tn {tn} /f", 30)
    subprocess.run(["scp", "-q", f"{HOST}:{run.replace(chr(92), '/')}/shots/*.png", str(out) + "/"], timeout=120)
    if not a.keep: ssh(f"rmdir /s /q {run}", 60)
    for f in sorted(out.glob("*.png")): print(f.name, f.stat().st_size)


if __name__ == "__main__":
    main()
