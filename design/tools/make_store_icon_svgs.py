#!/usr/bin/env python3
"""Write the SVG sources of the Depot and Updates icons to design/icons/apps.

Both follow the colored, outlined style of the HaikuIcons sheet (design/inserpation): Depot is
the shopping cart with goods in it, Updates is the hotsync mark with two red arrows around a dark
core. Linear gradients with user-space coordinates only, so Icon-O-Matic imports them as they are.
Open an SVG in Icon-O-Matic on Haiku and export it as HVIF next to it (File, Export as, HVIF),
then run make_app_icons.py to put the HVIF in the apps' .rdef files.

    python3 design/tools/make_store_icon_svgs.py

Needs Python 3.
"""

import math
import os

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(os.path.dirname(os.path.dirname(HERE)), "design", "icons", "apps")
LINE = "#45433f"


def gradient(name, top, bottom, y1, y2, x1=32, x2=32):
    return ('<linearGradient id="%s" gradientUnits="userSpaceOnUse" x1="%.1f" y1="%.1f" '
            'x2="%.1f" y2="%.1f"><stop offset="0" stop-color="%s"/>'
            '<stop offset="1" stop-color="%s"/></linearGradient>'
            % (name, x1, y1, x2, y2, top, bottom))


def document(defs, body):
    return ('<?xml version="1.0" encoding="UTF-8"?>\n<svg xmlns="http://www.w3.org/2000/svg" '
            'width="64" height="64" viewBox="0 0 64 64"><defs>%s</defs>%s</svg>\n'
            % ("".join(defs), "".join(body)))


def depot():
    defs = [
        gradient("orange", "#f9b25c", "#d4521b", 4, 24),
        gradient("cream", "#fffaf0", "#d8cdb4", 8, 24),
        gradient("basket", "#fbfbf8", "#b9b9b1", 20, 42),
        gradient("wheel", "#6a6a66", "#2b2b29", 49, 59),
    ]
    body = []
    # goods first, so the front of the basket is drawn over their lower part
    body.append('<rect x="21" y="5" width="18" height="18" rx="2" fill="url(#orange)" '
                'stroke="%s" stroke-width="1.4" stroke-linejoin="round"/>' % LINE)
    body.append('<path d="M21 12 L39 12" stroke="#fde3b4" stroke-width="2" opacity="0.8"/>')
    body.append('<rect x="40" y="10" width="15" height="13" rx="2" fill="url(#cream)" '
                'stroke="%s" stroke-width="1.4" stroke-linejoin="round"/>' % LINE)
    body.append('<path d="M47.5 10 L47.5 23" stroke="#d6402b" stroke-width="3.2"/>')
    # the frame: handle, back leg and the bar under the basket
    body.append('<path d="M3 7 L10 7 L17 47 L53 47" fill="none" stroke="%s" stroke-width="4.4" '
                'stroke-linejoin="round" stroke-linecap="round"/>' % LINE)
    body.append('<path d="M3 7 L10 7 L17 47 L53 47" fill="none" stroke="#c9c9c1" '
                'stroke-width="2" stroke-linejoin="round" stroke-linecap="round"/>')
    body.append('<path d="M11.5 18 L61 18 L54.5 41 L19.5 41 Z" fill="url(#basket)" '
                'stroke="%s" stroke-width="1.6" stroke-linejoin="round"/>' % LINE)
    for x_top, x_bottom in ((25, 26), (35, 35.5), (45, 44.5), (55, 53.5)):
        body.append('<path d="M%s 19 L%s 40" stroke="#8d8d85" stroke-width="1.4"/>'
                    % (x_top, x_bottom))
    body.append('<path d="M15 29.5 L58 29.5" stroke="#8d8d85" stroke-width="1.4"/>')
    for x in (24, 48):
        body.append('<circle cx="%d" cy="54" r="5" fill="url(#wheel)" stroke="%s" '
                    'stroke-width="1.4"/>' % (x, LINE))
        body.append('<circle cx="%d" cy="54" r="1.8" fill="#d9d9d2"/>' % x)
    return document(defs, body)


def point(cx, cy, radius, degrees):
    angle = math.radians(degrees)
    return cx + radius * math.cos(angle), cy + radius * math.sin(angle)


def arc_path(cx, cy, radius, start, end):
    # one cubic piece per 45 degrees, angles in degrees with y down
    count = max(1, int(math.ceil(abs(end - start) / 45.0)))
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
    return path.strip()


def arrow(cx, cy, radius, start, end, fill):
    """A thick arc with an arrow head at its end, going clockwise on the screen."""
    parts = []
    path = arc_path(cx, cy, radius, start, end)
    parts.append('<path d="%s" fill="none" stroke="%s" stroke-width="10.5" '
                 'stroke-linecap="round"/>' % (path, LINE))
    parts.append('<path d="%s" fill="none" stroke="%s" stroke-width="7" '
                 'stroke-linecap="round"/>' % (path, fill))
    angle = math.radians(end)
    tangent = (-math.sin(angle), math.cos(angle))
    normal = (math.cos(angle), math.sin(angle))
    base = point(cx, cy, radius, end)
    tip = (base[0] + tangent[0] * 12, base[1] + tangent[1] * 12)
    left = (base[0] + normal[0] * 11, base[1] + normal[1] * 11)
    right = (base[0] - normal[0] * 11, base[1] - normal[1] * 11)
    head = "M%.2f %.2f L%.2f %.2f L%.2f %.2f Z" % (left + tip + right)
    parts.append('<path d="%s" fill="%s" stroke="%s" stroke-width="1.6" '
                 'stroke-linejoin="round"/>' % (head, fill, LINE))
    return parts


def updates():
    defs = [
        gradient("red", "#f7765a", "#c52d17", 6, 58),
        gradient("core", "#5a5a58", "#1d1d1c", 20, 44),
        gradient("shine", "#ffffff", "#ffffff", 21, 30),
    ]
    body = []
    body += arrow(32, 32, 22, 205, 330, "url(#red)")
    body += arrow(32, 32, 22, 25, 150, "url(#red)")
    body.append('<rect x="20" y="20" width="24" height="24" rx="6" fill="url(#core)" '
                'stroke="%s" stroke-width="1.6"/>' % LINE)
    body.append('<rect x="23" y="22.5" width="18" height="6" rx="3" fill="#ffffff" '
                'opacity="0.22"/>')
    body.append('<circle cx="32" cy="33" r="4" fill="#e9e9e2" stroke="%s" '
                'stroke-width="1.2"/>' % LINE)
    return document(defs, body)


def main():
    for name, text in (("depot", depot()), ("updates", updates())):
        with open(os.path.join(OUT, name + ".svg"), "w") as handle:
            handle.write(text)
        print(name)


if __name__ == "__main__":
    main()
