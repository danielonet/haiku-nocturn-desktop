#!/usr/bin/env python3
"""Draw the icons of the Nocturne apps and put them in the apps' .rdef files.

Each icon is a vector icon (HVIF) on a 64 by 64 grid: an amber line drawing with no tile
and no gloss (option C of design/screens/app-icon-flat-options.html). The script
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

BEGIN = "// begin icon (made by design/tools/make_app_icons.py)"
END = "// end icon"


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
    return bytes([3 if len(fill) == 3 else 1]) + bytes(fill)


def hvif(layers):
    """layers: a list of (fill, points), a fill being a color."""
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


def flat(color, polygons):
    return [(color, polygon) for polygon in polygons]


def stroke(points, width, closed=False):
    """A line along the points, as polygons: a quad for each part, a dot on the ends and on
    the bends, so the line has round caps and round joins."""
    polygons = []
    count = len(points)
    for i in range(count if closed else count - 1):
        a, b = points[i], points[(i + 1) % count]
        if a != b:
            polygons.append(line(a[0], a[1], b[0], b[1], width))
    for i, (x, y) in enumerate(points):
        if not closed and i in (0, count - 1):
            bend = True
        else:
            before = points[i - 1]
            after = points[(i + 1) % count]
            first = math.atan2(y - before[1], x - before[0])
            second = math.atan2(after[1] - y, after[0] - x)
            turn = abs((second - first + math.pi) % (2 * math.pi) - math.pi)
            bend = turn > math.radians(25)
        if bend:
            polygons.append(circle(x, y, width / 2.0, 12))
    return polygons


def band(outer, inner):
    """The ring between two closed outlines as one polygon; the seam is walked out and back."""
    return outer + [outer[0], inner[0]] + inner[::-1]


def ring(cx, cy, radius, width, steps=32):
    return band(circle(cx, cy, radius + width / 2.0, steps), circle(cx, cy, radius - width / 2.0, steps))


def arc_line(cx, cy, radius, start, end, width, steps=14):
    """An arc of a circle drawn with a line, round at both ends."""
    polygons = [arc(cx, cy, radius - width / 2.0, radius + width / 2.0, start, end, steps)]
    for angle in (start, end):
        a = math.radians(angle)
        polygons.append(circle(cx + radius * math.cos(a), cy + radius * math.sin(a), width / 2.0, 12))
    return polygons


# The icons are line drawings in amber on nothing: no tile, no frame, no gloss. A small second
# part is cream. They are drawn on the 64 by 64 grid with a 4 wide line.
AMBER = (0xf0, 0xb3, 0x23)
CREAM = (0xf5, 0xf5, 0xe9)
WIDTH = 4.0


def launcher_icon():
    layers = flat(AMBER, [ring(28, 28, 14, WIDTH)])
    layers += flat(CREAM, stroke([(39, 39), (52, 52)], 5))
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
    layers = flat(AMBER, stroke(leaf, WIDTH, True))
    layers += flat(CREAM, stroke([at(6, 19), at(16, 8)], 3))
    layers += flat(AMBER, stroke([at(6, 19), at(3, 22)], WIDTH))
    return layers


def vitals_icon():
    trace = [(6, 34), (19, 34), (26, 15), (35, 50), (42, 26), (47, 34), (58, 34)]
    return flat(AMBER, stroke(trace, WIDTH))


def network_icon():
    layers = []
    for radius in (11, 21, 31):
        layers += flat(AMBER, arc_line(32, 48, radius, 225, 315, WIDTH))
    layers += flat(CREAM, [circle(32, 49, 3.5, 16)])
    return layers


def updates_icon():
    layers = flat(AMBER, stroke([(32, 9), (32, 38)], WIDTH))
    layers += flat(AMBER, stroke([(20, 28), (32, 40), (44, 28)], WIDTH))
    layers += flat(AMBER, stroke([(13, 47), (13, 55), (51, 55), (51, 47)], WIDTH))
    return layers


def settings_icon():
    layers = flat(AMBER, [ring(32, 32, 13, WIDTH)])
    for i in range(8):
        a = math.radians(45 * i)
        layers += flat(AMBER, stroke([(32 + 20 * math.cos(a), 32 + 20 * math.sin(a)),
                                      (32 + 26 * math.cos(a), 32 + 26 * math.sin(a))], WIDTH))
    layers += flat(CREAM, [circle(32, 32, 3.5, 16)])
    return layers


def calculator_icon():
    layers = flat(AMBER, [band(rounded(11, 6, 53, 58, 11), rounded(15, 10, 49, 54, 7))])
    layers += flat(AMBER, stroke([(21, 21), (43, 21)], WIDTH))
    for y in (33, 44):
        for x in (23, 32, 41):
            layers += flat(CREAM, [circle(x, y, 2.8, 12)])
    return layers


def player_icon():
    layers = flat(AMBER, [ring(19, 46, 6, WIDTH, 24), ring(43, 42, 6, WIDTH, 24)])
    layers += flat(AMBER, stroke([(25, 46), (25, 16), (49, 12), (49, 42)], WIDTH))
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
