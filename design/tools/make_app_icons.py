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
AMBER = (0xff, 0xdf, 0x8a)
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
        out += bytes([3 if len(color) == 3 else 1]) + bytes(color)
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


def vitals_icon():
    layers = base()
    for y in (22, 34, 46):
        layers.append((RIM, rect(11, y - 0.75, 53, y + 0.75)))
    trace = [(11, 42), (21, 42), (27, 20), (35, 48), (41, 31), (53, 31)]
    for (x0, y0), (x1, y1) in zip(trace, trace[1:]):
        layers.append((YELLOW, line(x0, y0, x1, y1, 4)))
    for x, y in trace[1:-1]:
        layers.append((YELLOW, circle(x, y, 2)))
    return layers


def arc(cx, cy, inner, outer, start, end, steps=10):
    """A band of a ring between two angles (degrees, 0 is right, 90 is down)."""
    points = [(cx + outer * math.cos(math.radians(start + (end - start) * i / steps)),
               cy + outer * math.sin(math.radians(start + (end - start) * i / steps)))
              for i in range(steps + 1)]
    points += [(cx + inner * math.cos(math.radians(end - (end - start) * i / steps)),
                cy + inner * math.sin(math.radians(end - (end - start) * i / steps)))
               for i in range(steps + 1)]
    return points


def network_icon():
    layers = base()
    for inner, outer in ((8, 13), (18, 23), (28, 33)):
        layers.append((YELLOW if inner < 28 else GRAY, arc(32, 46, inner, outer, 225, 315)))
    layers.append((YELLOW, circle(32, 46, 4.5)))
    return layers


def updates_icon():
    layers = base()
    layers.append((YELLOW, rect(28, 14, 36, 36)))
    layers.append((YELLOW, [(18, 34), (46, 34), (32, 50)]))
    layers.append((GRAY, rect(16, 52, 48, 55)))
    return layers


def clip_y(points, low, high):
    """Clip a polygon to the band low <= y <= high (Sutherland-Hodgman)."""
    def clip(points, inside, cross):
        out = []
        for i, current in enumerate(points):
            previous = points[i - 1]
            if inside(current):
                if not inside(previous):
                    out.append(cross(previous, current))
                out.append(current)
            elif inside(previous):
                out.append(cross(previous, current))
        return out

    def at(y):
        return lambda a, b: (a[0] + (b[0] - a[0]) * (y - a[1]) / (b[1] - a[1]), y)

    points = clip(points, lambda p: p[1] >= low, at(low))
    return clip(points, lambda p: p[1] <= high, at(high)) if points else points


def mix(a, b, t):
    return tuple(int(round(a[i] + (b[i] - a[i]) * t)) for i in range(3))


def crescent(cx, cy, radius, cut_x, cut_y, cut_radius, steps=40):
    """The moon circle minus a second circle, as one polygon."""
    moon = [(cx + radius * math.cos(2 * math.pi * i / steps),
             cy + radius * math.sin(2 * math.pi * i / steps)) for i in range(steps)]
    outside = [math.hypot(x - cut_x, y - cut_y) >= cut_radius for x, y in moon]
    start = next(i for i in range(steps) if outside[i] and not outside[i - 1])
    arc = []
    for k in range(steps):
        i = (start + k) % steps
        if not outside[i]:
            break
        arc.append(moon[i])
    cut = [(cut_x + cut_radius * math.cos(2 * math.pi * i / 60),
            cut_y + cut_radius * math.sin(2 * math.pi * i / 60)) for i in range(60)]
    inside = [p for p in cut if math.hypot(p[0] - cx, p[1] - cy) < radius]
    # the inner arc runs back from the end of the outer arc to its start
    if math.hypot(inside[0][0] - arc[-1][0], inside[0][1] - arc[-1][1]) > \
            math.hypot(inside[-1][0] - arc[-1][0], inside[-1][1] - arc[-1][1]):
        inside.reverse()
    return arc + inside


def streak(x, y, length, angle, width, parts=4):
    """A shooting star: bright head at (x, y), the tail fades out behind it."""
    a = math.radians(angle)
    dx, dy = math.cos(a), math.sin(a)
    layers = []
    for i in range(parts):
        near, far = length * i / parts, length * (i + 1) / parts
        w0 = width * (1 - i / parts) / 2
        w1 = width * (1 - (i + 1) / parts) / 2 * 0.4
        nx, ny = -dy, dx
        points = [(x - dx * near + nx * w0, y - dy * near + ny * w0),
                  (x - dx * far + nx * w1, y - dy * far + ny * w1),
                  (x - dx * far - nx * w1, y - dy * far - ny * w1),
                  (x - dx * near - nx * w0, y - dy * near - ny * w0)]
        layers.append(((0xe8, 0xee, 0xff, int(235 - 190 * i / parts)), points))
    layers.append(((0xff, 0xff, 0xff, 255), circle(x, y, width * 0.62, 12)))
    return layers


def lighthouse_icon():
    """Nocturne's own icon: option 4 (Crescent) of design/screens/lighthouse-options.html,
    the simple drawing: a violet night sky, a crescent moon, a shooting star, and the
    lighthouse with its beam. The sky is a gradient made of sixteen bands, the glow and the
    beam are see-through shapes."""
    top, bottom = (0x15, 0x0f, 0x3a), (0x2a, 0x3f, 0x86)
    tile = rounded(3, 3, 61, 61, 12)
    layers = [((0x5a, 0x4f, 0xae), rounded(2, 2, 62, 62, 13))]
    bands = 16
    for i in range(bands):
        low, high = 3 + 58.0 * i / bands, 3 + 58.0 * (i + 1) / bands
        layers.append((mix(top, bottom, (i + 0.5) / bands), clip_y(tile, low - 0.05, high)))
    layers.append(((0xf4, 0xe7, 0xb0), crescent(52, 15, 8, 54.6, 13.4, 7.2)))
    layers += streak(35, 14, 24, 22, 2.6)
    for x, y in ((11, 10), (21, 17), (8, 27), (37, 9)):
        layers.append(((0xdb, 0xe4, 0xff), rect(x, y, x + 1.3, y + 1.3)))
    for radius, alpha in ((16, 12), (14.5, 14), (13, 16), (11.5, 18), (10, 20), (8.5, 24), (7, 30), (5.5, 40)):
        layers.append((AMBER + (alpha,), circle(25, 31, radius, 24)))
    layers.append((AMBER + (70,), [(25, 30), (63, 24.5), (63, 35), (25, 32.5)]))
    layers.append((AMBER + (60,), [(25, 30.5), (63, 29), (63, 33), (25, 32)]))
    layers.append(((0x0d, 0x12, 0x40), clip_y(tile, 54.5, 61)))
    layers.append(((0xef, 0xe8, 0xd4), [(21.9, 36.5), (28.1, 36.5), (30.6, 58), (19.4, 58)]))
    layers.append(((0xc9, 0xbf, 0x9f), [(25.5, 36.5), (28.1, 36.5), (30.6, 58), (25.6, 58)]))
    layers.append(((0x14, 0x16, 0x1d), rect(20, 34.8, 30, 36.5)))
    layers.append((YELLOW, rect(22, 27.8, 28, 34.8)))
    layers.append((AMBER, rect(23.1, 28.6, 26.9, 34)))
    layers.append(((0x14, 0x16, 0x1d), [(21.3, 27.8), (28.7, 27.8), (26.5, 23.9), (23.5, 23.9)]))
    return layers


ICONS = {
    "src/settings/NocturneSettings.rdef": lighthouse_icon,
    "src/launcher/NocturneLauncher.rdef": launcher_icon,
    "src/dock/NocturneDock.rdef": dock_icon,
    "src/vitals/Vitals.rdef": vitals_icon,
    "src/network/Network.rdef": network_icon,
    "src/updates/Updates.rdef": updates_icon,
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
            for shape in shapes:
                layer = Image.new("RGBA", canvas.size, (0, 0, 0, 0))
                draw = ImageDraw.Draw(layer)
                color = styles[shape["style"]]["color"]
                for index in shape["paths"]:
                    points = [(p[0][0] * size * scale / 64, p[0][1] * size * scale / 64)
                              for p in paths[index]["points"]]
                    draw.polygon(points, fill=tuple(color) if len(color) == 4 else tuple(color) + (255,))
                canvas = Image.alpha_composite(canvas, layer)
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
