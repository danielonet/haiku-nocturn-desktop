#!/usr/bin/env python3
"""Draw the icons of the Nocturne apps and put them in the apps' .rdef files.

Each icon is a vector icon (HVIF) on a 64 by 64 grid: a dark rounded tile with
the Nocturne yellow. The script writes the icon as a `resource vector_icon`
block between two marker comments in src/<app>/<name>.rdef, and a preview
sheet to design/icons/nocturne-apps.png.

    python3 design/tools/make_app_icons.py

Needs Python 3 and Pillow (only for the preview).
"""

import math
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import make_icons  # noqa: E402  (the HVIF reader, used to check what is written)

TILE = (0x1d, 0x20, 0x27)
RIM = (0x3a, 0x3f, 0x4b)
YELLOW = (0xf5, 0xc5, 0x42)
GRAY = (0xaa, 0xb2, 0xbf)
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


def circle(cx, cy, radius, steps=20):
    return [(cx + radius * math.cos(2 * math.pi * i / steps),
             cy + radius * math.sin(2 * math.pi * i / steps)) for i in range(steps)]


def rect(x0, y0, x1, y1):
    return [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]


def line(x0, y0, x1, y1, width):
    dx, dy = x1 - x0, y1 - y0
    length = math.hypot(dx, dy)
    nx, ny = -dy / length * width / 2, dx / length * width / 2
    return [(x0 + nx, y0 + ny), (x1 + nx, y1 + ny), (x1 - nx, y1 - ny), (x0 - nx, y0 - ny)]


def bezier(p0, p1, p2, p3, steps=8):
    points = []
    for i in range(1, steps + 1):
        t = i / steps
        u = 1 - t
        points.append((u ** 3 * p0[0] + 3 * u * u * t * p1[0] + 3 * u * t * t * p2[0]
                       + t ** 3 * p3[0], u ** 3 * p0[1] + 3 * u * u * t * p1[1]
                       + 3 * u * t * t * p2[1] + t ** 3 * p3[1]))
    return points


def leaf(scale, dx, dy):
    # the leaf of the Nocturne logo: M5 20C5 11 11 5 20 4c-1 9-7 15-15 16z on a 24 grid
    start = (5, 20)
    points = [start]
    points += bezier(start, (5, 11), (11, 5), (20, 4))
    points += bezier((20, 4), (19, 13), (13, 19), (5, 20))
    return [(x * scale + dx, y * scale + dy) for x, y in points[:-1]]


def coord(value):
    if abs(value - round(value)) < 0.005 and -32 <= round(value) <= 95:
        return bytes([int(round(value)) + 32])
    scaled = int(round((value + 128.0) * 102.0))
    return bytes([0x80 | (scaled >> 8), scaled & 0xff])


def hvif(layers):
    """layers: a list of (color, points). One style and one path for each."""
    colors = []
    for color, _ in layers:
        if color not in colors:
            colors.append(color)
    out = bytearray(b"ncif")
    out.append(len(colors))
    for color in colors:
        out += bytes([3]) + bytes(color)
    out.append(len(layers))
    for _, points in layers:
        out += bytes([2 | 8, len(points)])
        for x, y in points:
            out += coord(x) + coord(y)
    out.append(len(layers))
    for index, (color, _) in enumerate(layers):
        out += bytes([10, colors.index(color), 1, index, 0])
    return bytes(out)


def base():
    return [(RIM, rounded(2, 2, 62, 62, 13)), (TILE, rounded(3, 3, 61, 61, 12))]


def settings_icon():
    layers = base()
    for y, knob in ((20, 42), (32, 24), (44, 36)):
        layers.append((GRAY, rect(13, y - 1.5, 51, y + 1.5)))
        layers.append((YELLOW, circle(knob, y, 5.5)))
    return layers


def launcher_icon():
    layers = base()
    layers.append((YELLOW, circle(28, 28, 14)))
    layers.append((TILE, circle(28, 28, 9)))
    layers.append((YELLOW, line(38, 38, 50, 50, 6)))
    return layers


def dock_icon():
    layers = base()
    layers.append((YELLOW, leaf(1.9, 9, 7)))
    layers.append((TILE, line(19, 47, 40, 24, 2.2)))
    return layers


def lighthouse_icon():
    """Nocturne's own icon: the lantern close up, picked from the lighthouse options
    (number 8 in design/screens/app-icon-options.html), redrawn in flat shapes so it
    stays sharp from 16 to 128 px."""
    glow, light, cream, shade, dark = (0x4d, 0x56, 0x78), YELLOW, (0xe8, 0xe2, 0xd0), (0xc9, 0xc0, 0xa6), (0x2b, 0x23, 0x18)
    layers = [((0x34, 0x49, 0x8f), rounded(2, 2, 62, 62, 13)), ((0x16, 0x21, 0x5a), rounded(3, 3, 61, 61, 12))]
    layers.append(((0x1f, 0x2f, 0x72), circle(32, 29, 23, 28)))
    for sign in (-1, 1):
        layers.append(((0x6a, 0x66, 0x58), [(32, 27), (32 + sign * 28, 17), (32 + sign * 28, 40), (32, 32)]))
        layers.append(((0xa8, 0x94, 0x5c), [(32, 28), (32 + sign * 28, 22), (32 + sign * 28, 35), (32, 31)]))
    layers.append(((0x3a, 0x45, 0x78), circle(32, 29, 16, 24)))
    layers.append(((0x8a, 0x73, 0x48), circle(32, 29, 11.5, 20)))
    layers.append(((0xc9, 0x9a, 0x3a), circle(32, 29, 8.5, 18)))
    for x, y in ((10, 11), (51, 9), (17, 19), (54, 23), (46, 14), (11, 41), (53, 44), (22, 8)):
        layers.append(((0xcf, 0xd8, 0xff), rect(x, y, x + 1.6, y + 1.6)))
    layers.append((cream, [(27, 37), (37, 37), (41, 61), (23, 61)]))
    layers.append((shade, [(32, 37), (37, 37), (41, 61), (32, 61)]))
    layers.append((light, rect(26, 23, 38, 34)))
    layers.append(((0x8a, 0x5e, 0x14), rect(31.4, 23, 32.6, 34)))
    layers.append((dark, [(24, 23), (40, 23), (36, 17.5), (28, 17.5)]))
    layers.append((dark, rect(31.2, 13.5, 32.8, 17.5)))
    layers.append((dark, rect(22, 34, 42, 37)))
    layers.append((light, rect(30.2, 44, 33.8, 50)))
    return layers


ICONS = {
    "src/settings/NocturneSettings.rdef": lighthouse_icon,
    "src/launcher/NocturneLauncher.rdef": launcher_icon,
    "src/dock/NocturneDock.rdef": dock_icon,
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
    from PIL import Image, ImageDraw
    sizes = (16, 32, 64)
    sheet = Image.new("RGB", (len(drawn) * 150 + 20, 150), (20, 22, 27))
    for n, (name, data) in enumerate(drawn.items()):
        styles, paths, shapes = make_icons.parse_hvif(data)
        x = 20 + n * 150
        for size in sizes:
            scale = 8
            canvas = Image.new("RGBA", (size * scale, size * scale), (0, 0, 0, 0))
            draw = ImageDraw.Draw(canvas)
            for shape in shapes:
                color = styles[shape["style"]]["color"]
                for index in shape["paths"]:
                    points = [(p[0][0] * size * scale / 64, p[0][1] * size * scale / 64)
                              for p in paths[index]["points"]]
                    draw.polygon(points, fill=color)
            canvas = canvas.resize((size, size), Image.LANCZOS)
            sheet.paste(canvas, (x, 20 if size == 64 else (90 if size == 32 else 125)), canvas)
    sheet.save(os.path.join(ROOT, "design", "icons", "nocturne-apps.png"))


def main():
    drawn = {}
    for relative, make in ICONS.items():
        data = hvif(make())
        make_icons.parse_hvif(data)  # raises when the bytes are not a valid icon
        write_rdef(os.path.join(ROOT, relative), rdef_block(data))
        drawn[os.path.basename(relative)] = data
        print("%-40s %4d bytes" % (relative, len(data)))
    try:
        preview(drawn)
    except ImportError:
        print("Pillow is not installed, no preview")


if __name__ == "__main__":
    main()
