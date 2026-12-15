#!/usr/bin/env python3
"""Draw the icons of the Nocturne apps and put them in the apps' .rdef files.

Each icon is a vector icon (HVIF) on a 64 by 64 grid: a navy rounded tile with
a gold glyph, after design/inserpation/alternative-app-icon-set.jpg. The script
writes the icon as a `resource vector_icon` block between two marker comments in
src/<app>/<name>.rdef, and a preview page to design/icons/nocturne-apps.html.

    python3 design/tools/make_app_icons.py

Needs Python 3.
"""

import math
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import make_icons  # noqa: E402  (the HVIF reader, used to check what is written)

NAVY_TOP = (0x2e, 0x36, 0x50)
NAVY_BOTTOM = (0x16, 0x1a, 0x28)
RIM_TOP = (0x5a, 0x63, 0x86)
RIM_BOTTOM = (0x2a, 0x30, 0x48)
GOLD_TOP = (0xf6, 0xc6, 0x52)
GOLD_BOTTOM = (0xb8, 0x78, 0x08)
GRID = (0x3a, 0x42, 0x5c)
BEGIN = "// begin icon (made by design/tools/make_app_icons.py)"
END = "// end icon"


def vertical(top, bottom, y0=0, y1=64, x=32):
    """A gradient from top at y0 to bottom at y1."""
    return ("v", y0, y1, x, top, bottom)


def rounded(x0, y0, x1, y1, radius, steps=6):
    points = []
    corners = [(x1 - radius, y0 + radius, -90), (x1 - radius, y1 - radius, 0),
               (x0 + radius, y1 - radius, 90), (x0 + radius, y0 + radius, 180)]
    for cx, cy, start in corners:
        for i in range(steps + 1):
            angle = math.radians(start + 90.0 * i / steps)
            points.append((cx + radius * math.cos(angle), cy + radius * math.sin(angle)))
    return points


def circle(cx, cy, radius, steps=24):
    return [(cx + radius * math.cos(2 * math.pi * i / steps),
             cy + radius * math.sin(2 * math.pi * i / steps)) for i in range(steps)]


def rect(x0, y0, x1, y1):
    return [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]


def line(x0, y0, x1, y1, width):
    dx, dy = x1 - x0, y1 - y0
    length = math.hypot(dx, dy)
    nx, ny = -dy / length * width / 2, dx / length * width / 2
    return [(x0 + nx, y0 + ny), (x1 + nx, y1 + ny), (x1 - nx, y1 - ny), (x0 - nx, y0 - ny)]


def arc(cx, cy, inner, outer, start, end, steps=12):
    """A band of a ring between two angles (degrees, 0 is right, 90 is down)."""
    points = [(cx + outer * math.cos(math.radians(start + (end - start) * i / steps)),
               cy + outer * math.sin(math.radians(start + (end - start) * i / steps)))
              for i in range(steps + 1)]
    points += [(cx + inner * math.cos(math.radians(end - (end - start) * i / steps)),
                cy + inner * math.sin(math.radians(end - (end - start) * i / steps)))
               for i in range(steps + 1)]
    return points


def float24(value):
    """The 3 byte float of HVIF matrices."""
    if value == 0:
        return b"\0\0\0"
    bits = struct.unpack("<I", struct.pack("<f", value))[0]
    sign = bits >> 31
    exponent = ((bits >> 23) & 0xff) - 127 + 32
    mantissa = (bits & 0x7fffff) >> 6
    packed = (sign << 23) | (exponent << 17) | mantissa
    return bytes([packed >> 16, (packed >> 8) & 0xff, packed & 0xff])


def coord(value):
    if abs(value - round(value)) < 0.005 and -32 <= round(value) <= 95:
        return bytes([int(round(value)) + 32])
    scaled = int(round((value + 128.0) * 102.0))
    return bytes([0x80 | (scaled >> 8), scaled & 0xff])


def style_bytes(fill):
    if fill[0] == "v":
        _, y0, y1, x, top, bottom = fill
        out = bytes([2, 0, 2 | 4, 2])
        # a quarter turn, so the matrix can be inverted and the gradient runs down
        k = (y1 - y0) / 128.0
        for value in (0, k, -k, 0, x, (y0 + y1) / 2.0):
            out += float24(value)
        return out + bytes([0]) + bytes(top) + bytes([255]) + bytes(bottom)
    return bytes([3 if len(fill) == 3 else 1]) + bytes(fill)


def hvif(layers):
    """layers: a list of (fill, points), a fill being a color or a vertical gradient."""
    fills = []
    for fill, _ in layers:
        if fill not in fills:
            fills.append(fill)
    out = bytearray(b"ncif")
    out.append(len(fills))
    for fill in fills:
        out += style_bytes(fill)
    out.append(len(layers))
    for _, points in layers:
        out += bytes([2 | 8, len(points)])
        for x, y in points:
            out += coord(x) + coord(y)
    out.append(len(layers))
    for index, (fill, _) in enumerate(layers):
        out += bytes([10, fills.index(fill), 1, index, 0])
    return bytes(out)


def base():
    return [
        (vertical(RIM_TOP, RIM_BOTTOM, 2, 62), rounded(2, 2, 62, 62, 14)),
        (vertical(NAVY_TOP, NAVY_BOTTOM, 3, 61), rounded(3.5, 3.5, 60.5, 60.5, 12.5)),
        ((255, 255, 255, 14), rounded(6, 5, 58, 30, 10)),
    ]


def gold(points, y0, y1, lift=1.2):
    """A gold shape with a soft shadow under it."""
    shadow = [(x, y + lift) for x, y in points]
    return [((0, 0, 0, 90), shadow), (vertical(GOLD_TOP, GOLD_BOTTOM, y0, y1), points)]


def launcher_icon():
    layers = base()
    layers += gold(arc(27, 27, 10.5, 16, 0, 360, 28), 11, 43)
    layers.append((vertical((0x3a, 0x44, 0x66), (0x1c, 0x21, 0x34), 17, 37), circle(27, 27, 10.5)))
    layers.append(((255, 255, 255, 40), arc(27, 27, 6, 8.2, 200, 280, 6)))
    layers += gold(line(38.5, 38.5, 50, 50, 7.5), 38, 54)
    layers += gold(circle(50, 50, 3.75), 46, 54)
    return layers


def bezier(p0, p1, p2, p3, steps=14):
    points = []
    for i in range(steps + 1):
        t = i / steps
        u = 1 - t
        points.append((u**3 * p0[0] + 3 * u * u * t * p1[0] + 3 * u * t * t * p2[0] + t**3 * p3[0],
                       u**3 * p0[1] + 3 * u * u * t * p1[1] + 3 * u * t * t * p2[1] + t**3 * p3[1]))
    return points


def dock_icon():
    """The Nocturne leaf, the same shape the dock and the top bar draw in code."""
    def at(x, y):
        return (4 + x * 2.4, 2 + y * 2.4)

    first = bezier(at(5, 20), at(5, 11), at(11, 5), at(20, 4))
    second = bezier(at(20, 4), at(19, 13), at(13, 19), at(5, 20))
    leaf = first + second[1:-1]
    layers = base()
    layers += gold(leaf, 12, 50, 1.6)
    vein = (0x7a, 0x4c, 0x04)
    layers.append((vein, line(*at(6, 19), *at(16, 8), 2.2)))
    layers.append((vein, line(*at(6, 19), *at(3, 22), 2.2)))
    return layers


def vitals_icon():
    layers = base()
    layers += gold(rounded(9, 10, 55, 54, 8), 10, 54)
    layers.append((vertical((0x20, 0x26, 0x3a), (0x12, 0x15, 0x22), 12, 52), rounded(11.5, 12.5, 52.5, 51.5, 6)))
    for x in (22, 32, 42):
        layers.append((GRID, rect(x - 0.4, 14, x + 0.4, 50)))
    for y in (22, 32, 42):
        layers.append((GRID, rect(13, y - 0.4, 51, y + 0.4)))
    trace = [(13, 34), (22, 34), (27, 20), (34, 46), (39, 28), (43, 34), (51, 34)]
    for (x0, y0), (x1, y1) in zip(trace, trace[1:]):
        layers += gold(line(x0, y0, x1, y1, 3.6), 18, 48, 0.8)
        layers += gold(circle(x1, y1, 1.8), 18, 48, 0.8)
    return layers


def network_icon():
    layers = base()
    for inner, outer in ((8, 12.5), (17, 21.5), (26, 30.5)):
        layers += gold(arc(32, 47, inner, outer, 225, 315, 14), 14, 50)
    layers += gold(circle(32, 47, 4.5), 42, 52)
    return layers


def arrowhead(cx, cy, radius, angle, size):
    """A triangle on a ring at the given angle, pointing the way the angle grows."""
    a = math.radians(angle)
    radial = (math.cos(a), math.sin(a))
    tangent = (-math.sin(a), math.cos(a))
    x, y = cx + radius * radial[0], cy + radius * radial[1]
    return [(x + tangent[0] * size, y + tangent[1] * size),
            (x + radial[0] * size * 0.9, y + radial[1] * size * 0.9),
            (x - radial[0] * size * 0.9, y - radial[1] * size * 0.9)]


def updates_icon():
    layers = base()
    for start, end in ((205, 325), (25, 145)):
        layers += gold(arc(32, 32, 16.5, 21, start, end, 14), 11, 53)
        layers += gold(arrowhead(32, 32, 18.75, end - 3, 8), 11, 53)
    layers += gold(rect(29.8, 21, 34.2, 32), 21, 32)
    layers += gold([(24, 30.5), (40, 30.5), (32, 39.5)], 30, 40)
    layers += gold(rect(24.5, 42, 39.5, 44.8), 42, 45)
    return layers


def gear(cx, cy, outer, inner, teeth=8):
    points = []
    for i in range(teeth):
        center = 360.0 * i / teeth
        for angle, radius in ((-11, inner), (-7, outer), (7, outer), (11, inner)):
            a = math.radians(center + angle)
            points.append((cx + radius * math.cos(a), cy + radius * math.sin(a)))
    return points


def settings_icon():
    layers = base()
    layers += gold(gear(32, 32, 26, 20), 6, 58)
    layers.append((vertical(NAVY_TOP, NAVY_BOTTOM, 14, 50), circle(32, 32, 12.5, 28)))
    for x, knob in ((24.5, 38), (32, 26), (39.5, 33)):
        layers.append((GRID, rect(x - 0.9, 22, x + 0.9, 42)))
        layers += gold(circle(x, knob, 3.4), knob - 3.4, knob + 3.4, 0.8)
    return layers


def calculator_icon():
    layers = base()
    layers += gold(rounded(9, 8, 55, 56, 8), 8, 56)
    layers.append((vertical((0x20, 0x26, 0x3a), (0x12, 0x15, 0x22), 10, 54),
                   rounded(11.5, 10.5, 52.5, 53.5, 6)))
    layers.append((GRID, rounded(15, 14, 49, 24, 2)))
    layers += gold(rect(37, 17, 46, 21), 17, 21, 0.4)
    for row, y in enumerate((29, 38, 47)):
        for column, x in enumerate((16, 26, 36)):
            layers += gold(rounded(x, y, x + 8, y + 6, 1.5, 3), y, y + 6, 0.6)
        layers += gold(rounded(44, y, 49, y + 6, 1.5, 3), y, y + 6, 0.6)
    return layers


def player_icon():
    layers = base()
    layers += gold(rounded(9, 8, 55, 56, 8), 8, 56)
    layers.append((vertical((0x20, 0x26, 0x3a), (0x12, 0x15, 0x22), 10, 54),
                   rounded(11.5, 10.5, 52.5, 53.5, 6)))
    # a music note: two heads joined by a beam
    layers += gold(circle(24, 43, 5.2), 38, 49, 0.8)
    layers += gold(circle(40, 40, 5.2), 35, 46, 0.8)
    layers += gold(rect(27.6, 19, 30.4, 43), 19, 43, 0.8)
    layers += gold(rect(43.6, 16, 46.4, 40), 16, 40, 0.8)
    layers += gold([(27.6, 18), (46.4, 14), (46.4, 21), (27.6, 25)], 14, 25, 0.8)
    return layers


ICONS = {
    "src/settings/NocturneSettings.rdef": settings_icon,
    "src/launcher/NocturneLauncher.rdef": launcher_icon,
    "src/dock/NocturneDock.rdef": dock_icon,
    "src/vitals/Vitals.rdef": vitals_icon,
    "src/network/Network.rdef": network_icon,
    "src/updates/Updates.rdef": updates_icon,
    "src/calculator/Calculator.rdef": calculator_icon,
    "src/player/Player.rdef": player_icon,
}


def rdef_block(data):
    lines = [BEGIN, "resource vector_icon {"]
    for i in range(0, len(data), 32):
        chunk = data[i:i + 32].hex()
        lines.append('\t$"%s"' % chunk)
    lines.append("};")
    lines.append(END)
    return "\n".join(lines) + "\n"


def write_rdef(path, block):
    with open(path) as handle:
        text = handle.read()
    if BEGIN in text:
        head = text[:text.index(BEGIN)].rstrip("\n")
        tail = text[text.index(END) + len(END):].lstrip("\n")
        text = head + "\n\n" + block + (("\n" + tail) if tail else "")
    else:
        text = text.rstrip("\n") + "\n\n" + block
    with open(path, "w") as handle:
        handle.write(text)


def preview(drawn):
    """A page with every icon at 128, 64, 32 and 16 pixels, drawn from the written bytes."""
    cells = []
    for name, data in drawn.items():
        sizes = "".join(make_icons.to_svg(data, size) for size in (128, 64, 32, 16))
        cells.append("<div><div class=\"sizes\">%s</div><p>%s</p></div>" % (sizes, name))
    page = ("<!DOCTYPE html><html><head><meta charset=\"utf-8\"><title>Nocturne app icons</title>"
            "<style>body{margin:0;padding:24px;background:#14161b;color:#aab2bf;font:12px Inter,"
            "sans-serif;display:flex;gap:28px;flex-wrap:wrap}.sizes{display:flex;gap:14px;"
            "align-items:flex-end}p{margin:8px 0 0}</style></head><body>%s</body></html>\n"
            % "".join(cells))
    with open(os.path.join(ROOT, "design", "icons", "nocturne-apps.html"), "w") as handle:
        handle.write(page)


def main():
    drawn = {}
    for relative, make in ICONS.items():
        data = hvif(make())
        make_icons.parse_hvif(data)  # raises when the bytes are not a valid icon
        write_rdef(os.path.join(ROOT, relative), rdef_block(data))
        drawn[os.path.basename(relative)] = data
        print("%-40s %4d bytes" % (relative, len(data)))
    preview(drawn)


if __name__ == "__main__":
    main()
