#!/usr/bin/env python3
"""Make a Dolphin test profile open its game window on the biggest display.

    python scripts/window.py PROFILE/Config/Qt.ini

Dolphin's Qt interface ignores the RenderWindowXPos/YPos settings: the game
window opens where the profile's Qt.ini says ("renderwidget/geometry", a
QWidget::saveGeometry blob), or wherever Windows puts it (usually the
primary display) when that is missing. Test runs are killed, so Dolphin
never saves it itself. This writes that entry for the display with the most
pixels (the 4K monitor rather than the 1080p one), near its top-left corner;
with a single display it removes the entry (Windows' default place).
Prints the position, or "default".

Windows only. On Linux it removes the entry and prints "default": the window
manager places the window (docs/linux.md).
"""
import ctypes
import struct
import sys
from ctypes import wintypes
from pathlib import Path

WIDTH, HEIGHT = 832, 456  # the window's inside (Qt units: scaled by the display's zoom)
MARGIN = 40
FRAME = (8, 31, 8, 8)     # a window's border: left, top, right, bottom


def displays():
    """(pixels, left, top, width, height, scale) per display, physical pixels."""
    if sys.platform != "win32":
        return []
    user32, shcore = ctypes.windll.user32, ctypes.windll.shcore
    shcore.SetProcessDpiAwareness(2)  # per-monitor: real pixels, not this process's view
    found = []

    class MONITORINFO(ctypes.Structure):
        _fields_ = [("cbSize", wintypes.DWORD), ("rcMonitor", wintypes.RECT), ("rcWork", wintypes.RECT),
                    ("dwFlags", wintypes.DWORD)]

    def each(monitor, _dc, _rect, _data):
        info = MONITORINFO(cbSize=ctypes.sizeof(MONITORINFO))
        user32.GetMonitorInfoW(monitor, ctypes.byref(info))
        dpi_x, dpi_y = wintypes.UINT(), wintypes.UINT()
        shcore.GetDpiForMonitor(monitor, 0, ctypes.byref(dpi_x), ctypes.byref(dpi_y))
        r = info.rcMonitor
        found.append(((r.right - r.left) * (r.bottom - r.top), r.left, r.top, r.right - r.left, r.bottom - r.top,
                      dpi_x.value / 96.0, bool(info.dwFlags & 1)))
        return True

    proc = ctypes.WINFUNCTYPE(ctypes.c_int, wintypes.HANDLE, wintypes.HDC, ctypes.POINTER(wintypes.RECT), wintypes.LPARAM)
    user32.EnumDisplayMonitors(None, None, proc(each), 0)
    return found


def geometry_blob(screens, target):
    """QWidget::saveGeometry (version 3.0). Qt places a display at its
    physical corner and measures inside it in units of its zoom."""
    _, left, top, width, _, scale, _ = target
    x, y = left + MARGIN, top + MARGIN + FRAME[1]
    inside = (x, y, x + WIDTH - 1, y + HEIGHT - 1)
    frame = (x - FRAME[0], y - FRAME[1], x + WIDTH - 1 + FRAME[2], y + HEIGHT - 1 + FRAME[3])
    # Qt lists the primary display first, then the others.
    ordered = sorted(screens, key=lambda s: (not s[6], screens.index(s)))
    return struct.pack(">IHH4i4iiBBi4i", 0x1D9D0CB, 3, 0, *frame, *inside, ordered.index(target), 0, 0,
                       round(width / scale), *inside), (x, y)


def main(ini_path):
    ini = Path(ini_path)
    lines = ini.read_text(encoding="utf-8").splitlines() if ini.exists() else []
    # Drop an old [renderwidget] section.
    kept, skipping = [], False
    for line in lines:
        if line.startswith("["):
            skipping = line.strip() == "[renderwidget]"
        if not skipping:
            kept.append(line)
    screens = displays()
    if len(screens) > 1:
        blob, pos = geometry_blob(screens, max(screens))
        kept += ["[renderwidget]", "geometry=@ByteArray(" + "".join(f"\\x{b:02x}" for b in blob) + ")"]
        print(f"{pos[0]},{pos[1]}")
    else:
        print("default")
    ini.parent.mkdir(parents=True, exist_ok=True)
    ini.write_text("\n".join(kept) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main(sys.argv[1])
