#!/usr/bin/env python3
"""Write the SVG sources of the Nocturne app icons to design/icons/apps.

Gold glyphs on a 64 by 64 grid with no tile behind them. Strokes are 5 to 8 units wide so the
icons still read at 16 pixels. Open an SVG in Icon-O-Matic on Haiku and export it as HVIF next
to it (File, Export as, HVIF), then run make_app_icons.py to put the HVIF in the apps' .rdef
files.

    python3 design/tools/make_app_icon_svgs.py

Needs Python 3.
"""

import math
import os

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(os.path.dirname(os.path.dirname(HERE)), "design", "icons", "apps")
GOLD = "url(#gold)"
SCALE = 1.1


def arc(cx, cy, radius, start, end):
    """Cubic Bezier path of an arc, angles in degrees, y down."""
    count = max(1, int(math.ceil(abs(end - start) / 90.0)))
    step = (end - start) / count
    path = ""
    for i in range(count):
        a = math.radians(start + i * step)
        b = math.radians(start + (i + 1) * step)
        k = 4.0 / 3.0 * math.tan((b - a) / 4.0)
        p0 = (cx + radius * math.cos(a), cy + radius * math.sin(a))
        p3 = (cx + radius * math.cos(b), cy + radius * math.sin(b))
        c1 = (p0[0] - k * radius * math.sin(a), p0[1] + k * radius * math.cos(a))
        c2 = (p3[0] + k * radius * math.sin(b), p3[1] - k * radius * math.cos(b))
        if i == 0:
            path += "M%.2f %.2f " % p0
        path += "C%.2f %.2f %.2f %.2f %.2f %.2f " % (c1 + c2 + p3)
    return path


def circle(cx, cy, radius):
    first = arc(cx, cy, radius, 0, 180)
    second = arc(cx, cy, radius, 180, 360)
    return first + second[second.index("C"):] + "Z"


def triangle(cx, cy, angle, size):
    points = []
    for delta, factor in ((0, 1.0), (140, 0.8), (220, 0.8)):
        a = math.radians(angle + delta)
        points.append((cx + size * factor * math.cos(a), cy + size * factor * math.sin(a)))
    return "M%.2f %.2f L%.2f %.2f L%.2f %.2f Z" % (points[0] + points[1] + points[2])


def stroke(path, width):
    return ('<path d="%s" fill="none" stroke="%s" stroke-width="%s" stroke-linecap="round" '
            'stroke-linejoin="round"/>' % (path, GOLD, width))


def fill(path):
    return '<path d="%s" fill="%s"/>' % (path, GOLD)


def square(x, y, width, height, radius):
    return ('<rect x="%s" y="%s" width="%s" height="%s" rx="%s" fill="%s"/>'
            % (x, y, width, height, radius, GOLD))


def gear():
    points = []
    teeth = 8
    for i in range(teeth):
        angle = i * 2 * math.pi / teeth
        for delta, radius in ((-0.20, 18.5), (-0.14, 25), (0.14, 25), (0.20, 18.5)):
            points.append((32 + radius * math.cos(angle + delta),
                           32 + radius * math.sin(angle + delta)))
    return "M" + " L".join("%.2f %.2f" % point for point in points) + " Z"


def icons():
    result = {}
    result["launcher"] = (stroke(circle(27, 27, 15), 6)
        + '<path d="%s" fill="#f6cd6a" fill-opacity="0.16"/>' % circle(27, 27, 12)
        + stroke("M39 39 L52 52", 8))
    result["dock"] = (
        '<rect x="6" y="20" width="52" height="24" rx="8" fill="#f6cd6a" fill-opacity="0.16" '
        'stroke="%s" stroke-width="5"/>' % GOLD
        + "".join(square(x, 28, 8, 8, 2) for x in (15, 28, 41)))
    result["vitals"] = stroke("M6 34 H20 L27 14 L37 50 L44 34 H58", 6)
    result["network"] = (stroke(arc(32, 48, 12, 225, 315), 6.5)
        + stroke(arc(32, 48, 23, 225, 315), 6.5) + stroke(arc(32, 48, 34, 225, 315), 6.5)
        + fill(circle(32, 48, 5.5)))
    result["updates"] = (stroke(arc(32, 32, 24, 200, 335), 6) + fill(triangle(54, 24, 105, 9))
        + stroke(arc(32, 32, 24, 20, 155), 6) + fill(triangle(10, 40, -75, 9))
        + stroke("M32 20 V40", 6) + stroke("M23 32 L32 41 L41 32", 6))
    result["settings"] = (fill(gear()) + '<circle cx="32" cy="32" r="11" fill="#1b2136"/>'
        + '<circle cx="32" cy="32" r="5" fill="%s"/>' % GOLD)
    result["calculator"] = (
        '<rect x="14" y="6" width="36" height="52" rx="7" fill="none" stroke="%s" '
        'stroke-width="5"/>' % GOLD + square(21, 13, 22, 9, 2)
        + "".join(square(x, y, 8, 7, 1.5) for y in (29, 39, 49) for x in (21, 35)))
    result["player"] = (fill("M12 26 H21 L33 16 V48 L21 38 H12 Z")
        + stroke(arc(33, 32, 11, -48, 48), 5.5) + stroke(arc(33, 32, 21, -48, 48), 5.5))
    return result


def document(body):
    return ('<?xml version="1.0" encoding="UTF-8"?>\n'
            '<svg xmlns="http://www.w3.org/2000/svg" width="64" height="64" viewBox="0 0 64 64">'
            '<defs><linearGradient id="gold" gradientUnits="userSpaceOnUse" x1="32" y1="8" '
            'x2="32" y2="56"><stop offset="0" stop-color="#f9d775"/>'
            '<stop offset="1" stop-color="#d4902a"/></linearGradient></defs>'
            '<g transform="translate(32 32) scale(%s) translate(-32 -32)">%s</g></svg>\n'
            % (SCALE, body))


def main():
    for name, body in icons().items():
        with open(os.path.join(OUT, name + ".svg"), "w") as handle:
            handle.write(document(body))
        print(name)


if __name__ == "__main__":
    main()
