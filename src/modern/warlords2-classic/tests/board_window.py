"""Drive Windows Classic board input and inspect its client drawing while the window is hidden."""

import argparse
import ctypes
from contextlib import contextmanager
from pathlib import Path
import sys
import tempfile
import uuid
from ctypes import wintypes as wt
import re
import struct
import subprocess
import time

import win32con
import win32gui
import win32process
import win32ui
import win32service


@contextmanager
def board_process(args):
    startup = subprocess.STARTUPINFO()
    startup.dwFlags |= subprocess.STARTF_USESHOWWINDOW
    startup.wShowWindow = win32con.SW_SHOWNOACTIVATE
    with subprocess.Popen(args, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, startupinfo=startup,
                          creationflags=subprocess.CREATE_NO_WINDOW) as proc:
        window = None
        try:
            deadline = time.monotonic() + 20
            while time.monotonic() < deadline:
                if proc.poll() is not None:
                    raise RuntimeError(proc.stdout.read().decode(errors="replace"))
                matches = []
                def visit(hwnd, _):
                    if (win32process.GetWindowThreadProcessId(hwnd)[1] == proc.pid and
                        win32gui.GetClassName(hwnd) == "W2ClassicBoard" and
                        "Map " in win32gui.GetWindowText(hwnd)):
                        matches.append(hwnd)
                    return True
                win32gui.EnumWindows(visit, None)
                if matches:
                    window = matches[0]
                    break
                time.sleep(0.05)
            assert window and win32gui.IsWindowVisible(window), "Expected a ready board on the private desktop"
            yield window
        finally:
            if window:
                win32gui.PostMessage(window, win32con.WM_CLOSE, 0, 0)
            else:
                proc.kill()
            try:
                proc.wait(10)
            except subprocess.TimeoutExpired:
                proc.kill()
                raise
            if window and proc.returncode:
                raise RuntimeError((proc.returncode, proc.stdout.read()))


def frame(window):
    src_handle = win32gui.GetDC(window)
    src = win32ui.CreateDCFromHandle(src_handle)
    dc = src.CreateCompatibleDC()
    bitmap = win32ui.CreateBitmap()
    bitmap.CreateCompatibleBitmap(src, 360, 360)
    previous = dc.SelectObject(bitmap)
    try:
        assert ctypes.windll.user32.PrintWindow(window, dc.GetSafeHdc(), 1)
        return bitmap.GetBitmapBits(True)
    finally:
        dc.SelectObject(previous)
        win32gui.DeleteObject(bitmap.GetHandle())
        dc.DeleteDC()
        win32gui.ReleaseDC(window, src_handle)


def menu_entries(menu):
    entries = []
    for i in range(win32gui.GetMenuItemCount(menu)):
        label = ctypes.create_unicode_buffer(200)
        ctypes.windll.user32.GetMenuStringW(wt.HANDLE(menu), i, label, len(label), win32con.MF_BYPOSITION)
        entries.append((win32gui.GetMenuItemID(menu, i), label.value))
    return entries


def select_map_tile(window, x, y):
    title = win32gui.GetWindowText(window)
    vx, vy = map(int, re.search(r"Map (\d+),(\d+)", title).groups())
    for _ in range(abs(x - vx)):
        win32gui.SendMessage(window, win32con.WM_KEYDOWN, win32con.VK_RIGHT if x > vx else win32con.VK_LEFT, 0)
    for _ in range(abs(y - vy)):
        win32gui.SendMessage(window, win32con.WM_KEYDOWN, win32con.VK_DOWN if y > vy else win32con.VK_UP, 0)
    win32gui.SendMessage(window, win32con.WM_LBUTTONDOWN, 0, (180 << 16) | 180)
    return win32gui.GetWindowText(window)


def check(args, saved):
    with board_process(args) as window:
        def key(k):
            win32gui.SendMessage(window, win32con.WM_KEYDOWN, k, 0)
            return win32gui.GetWindowText(window)

        def click(msg, col, row):
            pos = ((row * 40 + 20) << 16) | (col * 40 + 20)
            win32gui.SendMessage(window, msg, 0, pos)
            return win32gui.GetWindowText(window)

        def coords(text, prefix):
            match = re.search(prefix + r"(-?\d+),(-?\d+)", text)
            assert match, (prefix, text)
            return tuple(map(int, match.groups()))

        def city_commands():
            bar = win32gui.GetMenu(window)
            return menu_entries(win32gui.GetSubMenu(bar, 1))

        def city_command(label):
            command = next(cmd for cmd, text in city_commands() if text == label)
            win32gui.SendMessage(window, win32con.WM_COMMAND, command, 0)
            return win32gui.GetWindowText(window)

        def pan(cx, cy):
            vx, vy = coords(win32gui.GetWindowText(window), "Map ")
            for _ in range(abs(cx - vx)):
                key(win32con.VK_RIGHT if cx > vx else win32con.VK_LEFT)
            for _ in range(abs(cy - vy)):
                key(win32con.VK_DOWN if cy > vy else win32con.VK_UP)

        def delivery():
            return next(text for _, text in city_commands() if text.startswith("Delivery: "))

        initial = frame(window)
        assert len(set(initial)) > 3
        title = win32gui.GetWindowText(window)
        if saved:
            assert "Round 20 | Side 4" in title, title
        else:
            assert "Round 1 | Side 0" in title, title
        shifted = key(win32con.VK_RIGHT)
        assert coords(shifted, "Map ")[0] == coords(title, "Map ")[0] + 1
        assert frame(window) != initial
        # Check the southeast footprint tile, including a live resumed city.
        city, cx, cy = ("Sapporo", 91, 101) if saved else ("Mirea", 86, 8)
        pan(cx, cy)
        inspected = click(win32con.WM_LBUTTONDBLCLK, 5, 5)
        assert "City: " + city in inspected, inspected
        choices = city_commands()
        assert choices[0][1].startswith(city + ":")
        builds = [(cmd, label) for cmd, label in choices if "strength " in label]
        assert len(builds) == 3, choices
        for cmd, label in builds:
            win32gui.SendMessage(window, win32con.WM_COMMAND, cmd, 0)
            unit, turns = re.match(r"(.+) \((\d+) turns,", label).groups()
            assert city_commands()[0][1] == f"{city}: {unit}, {turns} turns remaining"
        choose = "Choose delivery destination on map"
        assert "Click near an owned city or standard" in city_command(choose)
        assert "Click near an owned city or standard" not in key(win32con.VK_ESCAPE)
        assert delivery() == "Delivery: Local recruitment"
        assert "Click near an owned city or standard" in city_command(choose)
        if saved:
            pan(99, 108)
        title = click(win32con.WM_LBUTTONDOWN, 4, 4)
        assert "City: " + city in title and "Click near an owned city or standard" not in title, title
        assert delivery() == ("Delivery: The Couch" if saved else "Delivery: Local recruitment")
        if saved:
            city_command("Recruit locally")
            assert delivery() == "Delivery: Local recruitment"
            city_command(choose)
            click(win32con.WM_LBUTTONDOWN, 4, 4)
            assert delivery() == "Delivery: The Couch"
        city_command("Stop production")
        assert city_commands()[0][1] == city + ": no production"
        assert delivery() == "Delivery: Local recruitment"
        assert "Click near an owned city or standard" not in city_command(choose)
        print(city, len(builds), "slots, delivery and stop verified")

        title = key(ord("N"))
        position = coords(title, " at ")
        center = coords(title, "Map ")
        col, row = (p - c + 4 for p, c in zip(position, center))
        position = coords(click(win32con.WM_LBUTTONDOWN, col, row), " at ")
        for dx, dy in ((-1, 0), (1, 0), (0, 1), (0, -1)):
            if not (0 <= col + dx < 9 and 0 <= row + dy < 9):
                continue
            dest = position[0] + dx, position[1] + dy
            routed = click(win32con.WM_RBUTTONDOWN, col + dx, row + dy)
            if coords(routed, "Route ") == dest:
                moved = key(ord("M"))
                if "finished at " in moved and coords(moved, "finished at ") == dest:
                    break
        else:
            raise AssertionError(("No completed adjacent order", title))
        end = key(ord("E"))
        assert city_commands()[0][1] == "Double-click an owned city"
        assert ("Round 20 | Side 6" if saved else "Round 1 | Side 1") in end, end
        print(title, "=>", moved, "=>", end, flush=True)


def check_inventory(args):
    with board_process(args) as window:
        def send(message, key, param=0):
            win32gui.SendMessage(window, message, key, param)
            return win32gui.GetWindowText(window)

        def key(code):
            return send(win32con.WM_KEYDOWN, code)

        def click(message, col, row):
            return send(message, 0, ((row * 40 + 20) << 16) | (col * 40 + 20))

        def inventory(hero):
            root = win32gui.GetSubMenu(win32gui.GetMenu(window), 2)
            submenu = next(index for index, (_, label) in enumerate(menu_entries(root)) if label == f"Hero {hero}")
            return {label: command for command, label in menu_entries(win32gui.GetSubMenu(root, submenu)) if label}

        def order(hero, label):
            return send(win32con.WM_COMMAND, inventory(hero)[label])

        select_map_tile(window, 99, 60)
        assert "Dropped item" in order(4, "Drop Starter's Gun")
        assert "Drop Starter's Gun" not in inventory(4)
        assert "Picked up item" in order(4, "Take Starter's Gun")
        assert "Drop Starter's Gun" in inventory(4)
        for expected in ("Round 20 | Side 6", "Round 21 | Side 0", "Round 21 | Side 2"):
            title = key(ord("E"))
            assert expected in title, title
        select_map_tile(window, 91, 86)
        assert "Cannot plant the standard here" in order(5, "Plant standard")
        assert "Drop Orange Standard" in inventory(5)
        assert "Route 90,86" in click(win32con.WM_RBUTTONDOWN, 3, 4)
        title = key(ord("M"))
        assert "finished at 90,86" in title, title
        assert "Planted standard" in order(5, "Plant standard")
        assert "Plant standard" not in inventory(5)
        assert "City: Garmisch-P" in click(win32con.WM_LBUTTONDBLCLK, 5, 4)
        city = win32gui.GetSubMenu(win32gui.GetMenu(window), 1)
        choice = next(command for command, label in menu_entries(city) if "strength " in label)
        send(win32con.WM_COMMAND, choice)
        delivery = {label: command for command, label in menu_entries(city)}
        send(win32con.WM_COMMAND, delivery["Choose delivery destination on map"])
        click(win32con.WM_LBUTTONDOWN, 4, 4)
        assert any(label == "Delivery: Planted standard" for _, label in menu_entries(city))
        send(win32con.WM_COMMAND, delivery["Recruit locally"])
        assert "Dropped item" in order(5, "Drop Cool Runnings sled")
        assert "Picked up item" in order(5, "Take Cool Runnings sled")
        assert "Picked up item" in order(5, "Take Orange Standard")
        assert "Plant standard" in inventory(5)
        assert "Round 21 | Side 4" in key(ord("E"))
        print("Hero items, standard planting and delivery to the planted standard verified", flush=True)


def check_groups(args):
    with board_process(args) as window:
        menu = win32gui.GetSubMenu(win32gui.GetMenu(window), 3)

        def order(label, army=None):
            win32gui.SendMessage(window, win32con.WM_INITMENUPOPUP, menu, 3)
            actions = menu
            if army is not None:
                submenu = next(i for i, (_, text) in enumerate(menu_entries(menu)) if text.startswith(f"Army {army}:"))
                actions = win32gui.GetSubMenu(menu, submenu)
            command = next(cmd for cmd, text in menu_entries(actions) if text == label)
            win32gui.SendMessage(window, win32con.WM_COMMAND, command, 0)
            return win32gui.GetWindowText(window)

        split = "Separate all armies on this tile"
        single = "Select this group"
        assert "Group size 3" in select_map_tile(window, 46, 49)
        assert "Group size 1" in order(split)
        assert "Army 47 at 46,49" in order(single, 47)
        assert "Group size 2" in order("Add this army to the selected group", 77)
        assert "Group size 1" in order("Separate this army from the selected group", 77)
        assert "Group size 3" in order("Join all armies on this tile")
        order(split)
        order(single, 47)
        win32gui.SendMessage(window, win32con.WM_RBUTTONDOWN, 0, (180 << 16) | 220)
        win32gui.SendMessage(window, win32con.WM_KEYDOWN, ord("M"), 0)
        assert "Army 47 finished at 47,49" in win32gui.GetWindowText(window)
        assert "Group size 1" in select_map_tile(window, 46, 49)
        win32gui.SendMessage(window, win32con.WM_INITMENUPOPUP, menu, 3)
        remaining = {int(label.split()[1].rstrip(":")) for _, label in menu_entries(menu) if label.startswith("Army ")}
        assert remaining == {77, 122}, remaining
        print("Army group selection, joining, splitting, and a single-army move verified", flush=True)


def check_temple(args):
    save = bytearray(Path(args[1]).read_bytes())
    army = 84 + 12001 + 112 * 156 * 2 + 69 * 22
    assert struct.unpack_from("<hhBB", save, army) == (55, 70, 12, 4)
    flags, = struct.unpack_from("<H", save, army + 12)
    assert flags & 2
    # Use the saved Temple garrison, with its existing blessing removed so both paths are testable.
    struct.pack_into("<H", save, army + 12, flags & ~2)
    with tempfile.TemporaryDirectory() as temp:
        source = Path(temp) / "TEMPLE.SAV"
        source.write_bytes(save)
        with board_process([args[0], source, *args[2:]]) as window:
            orders = win32gui.GetSubMenu(win32gui.GetMenu(window), 0)
            bless = next(command for command, label in menu_entries(orders) if label == "Bless at temple")
            assert win32gui.GetMenuState(orders, bless, win32con.MF_BYCOMMAND) & win32con.MF_GRAYED
            assert "Army 69 at 55,70" in select_map_tile(window, 55, 70)
            assert win32gui.GetMenuState(orders, bless, win32con.MF_BYCOMMAND) == 0
            win32gui.SendMessage(window, win32con.WM_COMMAND, bless, 0)
            assert "Temple blessed 1 army" in win32gui.GetWindowText(window)
            win32gui.SendMessage(window, win32con.WM_COMMAND, bless, 0)
            assert "No new blessings at this temple" in win32gui.GetWindowText(window)
            print("Temple entry, blessing and repeat blessing verified", flush=True)


def check_temple_quest(args):
    save = bytearray(Path(args[1]).read_bytes())
    army_pool = 84 + 12001 + 112 * 156 * 2
    hero, garrison = army_pool + 4 * 22, army_pool + 69 * 22
    assert struct.unpack_from("<hhBB", save, hero) == (99, 60, 28, 4)
    assert struct.unpack_from("<hhBB", save, garrison) == (55, 70, 12, 4)
    struct.pack_into("<hh", save, hero, 55, 70)
    struct.pack_into("<hh", save, garrison, 55, 69)
    with tempfile.TemporaryDirectory() as temp:
        source = Path(temp) / "QUEST.SAV"
        source.write_bytes(save)
        with board_process([args[0], source, *args[2:], "--quests"]) as window:
            orders = win32gui.GetSubMenu(win32gui.GetMenu(window), 0)
            commands = {label: command for command, label in menu_entries(orders)}
            request, report = commands["Request a temple quest"], commands["Current quest"]
            assert win32gui.GetMenuState(orders, request, win32con.MF_BYCOMMAND) & win32con.MF_GRAYED
            assert "Army 4 at 55,70" in select_map_tile(window, 55, 70)
            assert win32gui.GetMenuState(orders, request, win32con.MF_BYCOMMAND) == 0
            win32gui.SendMessage(window, win32con.WM_COMMAND, request, 0)
            title = win32gui.GetWindowText(window)
            assert "Quest for hero 4:" in title, title
            assert win32gui.GetMenuState(orders, request, win32con.MF_BYCOMMAND) & win32con.MF_GRAYED
            assert win32gui.GetMenuState(orders, report, win32con.MF_BYCOMMAND) == 0
            win32gui.SendMessage(window, win32con.WM_COMMAND, report, 0)
            assert win32gui.GetWindowText(window) == title
            print("Temple quest eligibility, assignment, and report verified", flush=True)
        item = 84 + 0xCE9 + 29 * 11
        assert save[item:item + 13] == b"Starter's Gun"
        struct.pack_into("<Bhhh", save, item + 22, 2, 0, 0, 0)
        site_count, = struct.unpack_from("<h", save, 84 + 0x80F)
        site = next(84 + 0x811 + 31 * i for i in range(site_count)
                    if struct.unpack_from("<hh", save, 84 + 0x811 + 31 * i) == (55, 70))
        struct.pack_into("<BBB", save, site + 24, 2, 11, 0)
        tile = 84 + 12001 + 2 * (70 * 112 + 55)
        tile_data, = struct.unpack_from("<H", save, tile)
        struct.pack_into("<H", save, tile, tile_data & ~0x4000)
        struct.pack_into("<6h", save, 84 + 0x1103 + 12 * 4, 1, 1, 4, 11, 0, 0)
        source.write_bytes(save)
        with board_process([args[0], source, *args[2:], "--quests"]) as window:
            orders = win32gui.GetSubMenu(win32gui.GetMenu(window), 0)
            commands = {label: command for command, label in menu_entries(orders)}
            search = commands["Search ruin"]
            assert win32gui.GetMenuState(orders, search, win32con.MF_BYCOMMAND) & win32con.MF_GRAYED
            assert "Army 4 at 55,70" in select_map_tile(window, 55, 70)
            assert win32gui.GetMenuState(orders, search, win32con.MF_BYCOMMAND) == 0
            win32gui.SendMessage(window, win32con.WM_KEYDOWN, ord("Z"), 0)
            assert "Found Starter's Gun on this tile" in win32gui.GetWindowText(window)
            assert win32gui.GetMenuState(orders, search, win32con.MF_BYCOMMAND) & win32con.MF_GRAYED
            heroes = win32gui.GetSubMenu(win32gui.GetMenu(window), 2)
            hero_menu = win32gui.GetSubMenu(heroes, 0)
            take = next(cmd for cmd, label in menu_entries(hero_menu) if label == "Take Starter's Gun")
            win32gui.SendMessage(window, win32con.WM_COMMAND, commands["Current quest"], 0)
            assert "Recover Starter's Gun" in win32gui.GetWindowText(window)
            win32gui.SendMessage(window, win32con.WM_COMMAND, take, 0)
            win32gui.SendMessage(window, win32con.WM_COMMAND, commands["Current quest"], 0)
            assert "Quest completed." in win32gui.GetWindowText(window)
            assert win32gui.GetMenuState(orders, commands["Current quest"], win32con.MF_BYCOMMAND) == 0
            print("Ruin search, item pickup, and saved quest reward verified", flush=True)


def on_private_desktop():
    # Run the driver and its children on a separate desktop. Never switch the
    # user's input desktop. Ordinary window painting and input remain available.
    class Startup(ctypes.Structure):
        _fields_ = [("cb", wt.DWORD), ("reserved", wt.LPWSTR), ("desktop", wt.LPWSTR),
                    ("title", wt.LPWSTR), ("dimensions", wt.DWORD * 7),
                    ("show", wt.WORD), ("reserved_size", wt.WORD), ("reserved_ptr", wt.LPVOID),
                    ("stdin", wt.HANDLE), ("stdout", wt.HANDLE), ("stderr", wt.HANDLE)]
    class Process(ctypes.Structure):
        _fields_ = [("process", wt.HANDLE), ("thread", wt.HANDLE), ("pid", wt.DWORD), ("tid", wt.DWORD)]
    name = "W2ClassicTest" + uuid.uuid4().hex
    desk = win32service.CreateDesktop(name, 0, win32con.GENERIC_ALL, None)
    startup = Startup(cb=ctypes.sizeof(Startup), desktop=name)
    proc = Process()
    kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    with tempfile.TemporaryDirectory() as directory:
        log = Path(directory) / "result.txt"
        cmd = subprocess.list2cmdline([sys.executable, __file__, *sys.argv[1:], "--worker-log", str(log)])
        try:
            if not kernel.CreateProcessW(None, ctypes.create_unicode_buffer(cmd), None, None, False,
                                         subprocess.CREATE_NO_WINDOW, None, None,
                                         ctypes.byref(startup), ctypes.byref(proc)):
                raise ctypes.WinError(ctypes.get_last_error())
            if kernel.WaitForSingleObject(wt.HANDLE(proc.process), 180000) != 0:
                raise RuntimeError("Private desktop test timed out")
            code = wt.DWORD()
            kernel.GetExitCodeProcess(wt.HANDLE(proc.process), ctypes.byref(code))
            print(log.read_text() if log.exists() else "No private desktop output", end="")
            return code.value
        finally:
            if proc.thread: kernel.CloseHandle(wt.HANDLE(proc.thread))
            if proc.process: kernel.CloseHandle(wt.HANDLE(proc.process))
            desk.CloseDesktop()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("executable", "install", "save"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--worker-log", type=Path, help=argparse.SUPPRESS)
    args = parser.parse_args()
    if not args.worker_log:
        sys.exit(on_private_desktop())
    sys.stdout = sys.stderr = args.worker_log.open("w", buffering=1)
    for version in ("1.02", "1.02a", "1.11"):
        army_types = args.install / "TERRAIN0/ARMYTYPE.DAT"
        for saved in (False, True):
            source = args.save if saved else args.install / "ERYTHEA/ERYTHEA"
            flags = ["--resume"] if saved else ["1", "--play"]
            check([args.executable, source, army_types, version, *flags, "--board"], saved)
        tournament = [args.executable, args.save, army_types, version, "--resume", "--seed", "42", "--board"]
        check_inventory(tournament)
        check_groups(tournament)
        check_temple(tournament)
        check_temple_quest(tournament)
