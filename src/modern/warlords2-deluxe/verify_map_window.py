"""Replay a human order through the hidden native Deluxe window using the installed art."""
import argparse
from contextlib import contextmanager
import ctypes as ct
from ctypes import wintypes
import os
from pathlib import Path
import struct
import subprocess
import time

from PIL import Image
import win32con
import win32gui
import win32process
import win32ui


def capture(window):
    _, _, width, height = win32gui.GetClientRect(window)
    handle = win32gui.GetDC(window)
    source = win32ui.CreateDCFromHandle(handle)
    target = source.CreateCompatibleDC()
    bitmap = win32ui.CreateBitmap()
    bitmap.CreateCompatibleBitmap(source, width, height)
    previous = target.SelectObject(bitmap)
    try:
        print_window = ct.windll.user32.PrintWindow
        print_window.argtypes = [wintypes.HWND, wintypes.HDC, wintypes.UINT]
        assert print_window(window, target.GetSafeHdc(), 1)
        return Image.frombytes("RGB", (width, height), bitmap.GetBitmapBits(True), "raw", "BGRX", 0, 1)
    finally:
        target.SelectObject(previous)
        target.DeleteDC()
        win32gui.DeleteObject(bitmap.GetHandle())
        win32gui.ReleaseDC(window, handle)


def check_terrain(image, install):
    # Independent PCX reader and known palette record from the installed FGI.
    fgi = (install/"DATA/W2.FGI").read_bytes()
    start = fgi.index(b"PALT.RES\0") + 128
    _, _, directory, _ = struct.unpack_from("<HHII", fgi, start)
    base = start + directory
    _, number, offset, size = struct.unpack_from("<HHII", fgi, base + 96)
    assert number == 1 and size == 1026
    rgb = bytes(v << 2 | v >> 4 for v in fgi[base+offset+2:base+offset+770])
    folder = install/"SCENARIO/ERYTHEA"
    tiles = (folder/"ERYTHEA.MAP").read_bytes()
    roads = (folder/"ERYTHEA.RD").read_bytes()
    checked = 0
    for row in range(9):
        for col in range(9):
            at = (row + 4)*112 + 82 + col
            tile, flags = tiles[2*at:2*at+2]
            if tile >= 96 or flags & 0xa0 or roads[at] & 31 or (col,row) == (4,4):
                continue
            with Image.open(install/f"TERRAIN/GRASS/SCEN{tile//16:02}.PCX") as sheet:
                sx = tile % 16 * 40
                sprite = sheet.crop((sx, 0, sx + 40, 40))
                sprite.putpalette(rgb)
            # Army badges may extend past the left/right tile edges.
            actual = image.crop((col*40+8, row*40, col*40+32, row*40+40))
            expected = sprite.convert("RGB").crop((8, 0, 32, 40))
            assert actual.tobytes() == expected.tobytes(), (col, row, tile)
            checked += 1
    assert checked > 12, checked
    return checked


@contextmanager
def open_board(args, scenario, orders):
    startup = subprocess.STARTUPINFO()
    startup.dwFlags = subprocess.STARTF_USESHOWWINDOW
    startup.wShowWindow = win32con.SW_HIDE
    proc = subprocess.Popen([str(args.game.resolve()), "--new", str(args.install.resolve()), scenario],
                            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                            env=dict(os.environ, W2D_RUNTIME_SEED="1"), startupinfo=startup,
                            creationflags=subprocess.CREATE_NO_WINDOW)
    try:
        proc.stdin.write("start\nbegin\naccept\ndone\n" + orders + "map\n")
        proc.stdin.flush()
        found = []
        def inspect(window, _):
            if win32process.GetWindowThreadProcessId(window)[1] == proc.pid:
                if win32gui.GetClassName(window) == "Warlords2DeluxeMap":
                    found.append(window)
        deadline = time.monotonic() + 10
        while not found and time.monotonic() < deadline and proc.poll() is None:
            win32gui.EnumWindows(inspect, None)
            if not found: time.sleep(0.04)
        if not found:
            console = proc.communicate("quit\n", timeout=5)[0]
            raise AssertionError("Map did not open:\n" + console)
        window = found[0]
        assert not win32gui.IsWindowVisible(window)
        # GDI's PrintWindow clips a completely hidden top-level window. Show it
        # outside the virtual desktop without activating it, as in the W1 replay.
        flags = win32con.SWP_NOSIZE | win32con.SWP_NOACTIVATE | win32con.SWP_NOZORDER | win32con.SWP_SHOWWINDOW
        win32gui.SetWindowPos(window, 0, -16000, -16000, 0, 0, flags)
        win32gui.UpdateWindow(window)
        yield window, proc
    finally:
        if proc.poll() is None:
            proc.kill()
            proc.wait()


def check_animated_terrain(args):
    # Goblin Camp starts at (86,72). Tile (82,74) contains nineteen palette
    # entries in the dungeon cycle, outside any army or road overlay.
    location = (74 * 112 + 82) * 2
    tiles = (args.install / "SCENARIO/TOMB/TOMB.MAP").read_bytes()
    tile = tiles[location]
    with Image.open(args.install / f"TERRAIN/DUNGEON/SCEN{tile//16:02}.PCX") as sheet:
        sprite = sheet.crop((tile % 16 * 40, 0, (tile % 16 + 1) * 40, 40))
        samples = [(i % 40, 240 + i // 40, pen) for i, pen in enumerate(sprite.tobytes())
                   if 8 <= i % 40 < 32 and 146 <= pen < 160]
    assert len(samples) == 19
    fgi = (args.install / "DATA/W2.FGI").read_bytes()
    group = fgi.index(b"PALT.RES\0") + 128
    directory = group + struct.unpack_from("<I", fgi, group + 4)[0]
    rgb = directory + struct.unpack_from("<I", fgi, directory + 100)[0] + 2
    colors = [tuple(v << 2 | v >> 4 for v in fgi[rgb+3*i:rgb+3*i+3]) for i in range(146,160)]
    phases = [tuple(colors[(pen - 146 + phase) % 14] for _, _, pen in samples)
              for phase in range(14)]
    with open_board(args, "TOMB", "army 26\n") as (window, proc):
        previous = None
        transitions = 0
        deadline = time.monotonic() + 4
        while transitions < 4 and time.monotonic() < deadline:
            frame = capture(window)
            pixels = tuple(frame.getpixel((x, y)) for x, y, _ in samples)
            if previous is None:
                previous = phases.index(pixels)
            elif pixels != phases[previous]:
                previous = (previous + 1) % 14
                assert pixels == phases[previous]
                transitions += 1
            time.sleep(0.025)
        assert transitions == 4
        win32gui.SendMessage(window, win32con.WM_KEYDOWN, win32con.VK_ESCAPE, 0)
        proc.communicate("quit\n", timeout=8)
        assert proc.returncode == 0
        print(f"{len(samples)} dungeon pixels followed four successive original palette steps on the Windows board.")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("game", type=Path)
    p.add_argument("install", type=Path)
    args = p.parse_args()
    with open_board(args, "ERYTHEA", "army 80\n") as (window, proc):
        first = capture(window)
        assert first.size == (360, 360), first.size
        checked = check_terrain(first, args.install)
        win32gui.SendMessage(window, win32con.WM_KEYDOWN, win32con.VK_RIGHT, 0)
        assert capture(window).tobytes() != first.tobytes()
        win32gui.SendMessage(window, win32con.WM_KEYDOWN, win32con.VK_LEFT, 0)
        assert capture(window).tobytes() == first.tobytes()
        for message, x in ((win32con.WM_LBUTTONDOWN, 180), (win32con.WM_RBUTTONDOWN, 140)):
            win32gui.SendMessage(window, message, 0, x | 180 << 16)
        assert "Army 80 at (85,8), movement 0" in win32gui.GetWindowText(window)
        assert capture(window).tobytes() != first.tobytes()
        win32gui.SendMessage(window, win32con.WM_KEYDOWN, win32con.VK_ESCAPE, 0)
        result = proc.communicate("armies\nquit\n", timeout=8)[0]
        assert proc.returncode == 0 and "80  unit 28  (85,8)  movement 0" in result, result
        print(f"{checked} installed map tiles matched their PCX pixels. Pan, selection and hero move survived the window handoff.")
    check_animated_terrain(args)


if __name__ == "__main__":
    main()
