#!/usr/bin/env python3
"""Convert real Haiku icons to SVG for the mockups.

Haiku stores icons in its own vector format, HVIF. This script reads them
from two places and writes design/icons/<size>/<name>.svg:

  haiku:<file>[#<resource>[@<n>]]
      a vector icon in an .rdef file of a Haiku source checkout. Without a
      resource it takes the file's first vector icon. With one it takes the
      icon whose resource line contains that text; @2 picks the second match.
  depot:<package>
      the icon HaikuDepot shows for a package, from depot.haiku-os.org

Icons can hide or show shapes depending on the size they are drawn at (Haiku
calls this level of detail), so each size gets its own file. The list of
icons is in design/icons/icons.tsv.

    python3 make_icons.py --haiku /path/to/haiku

Needs Python 3 only. Clone Haiku with:
    git clone --depth 1 https://github.com/haiku/haiku.git
"""

import argparse
import csv
import os
import re
import struct
import sys
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
ICONS = os.path.join(os.path.dirname(HERE), "icons")
MANIFEST = os.path.join(ICONS, "icons.tsv")
CACHE = os.path.join(HERE, ".cache")  # git-ignored
DEPOT_URL = "https://depot.haiku-os.org/__pkgicon/%s.hvif"


# -- HVIF reader, following Haiku's src/libs/icon/flat_icon/FlatIconImporter.cpp

class Reader:
    def __init__(self, data):
        self.data, self.pos = data, 0

    def u8(self):
        if self.pos >= len(self.data):
            raise ValueError("HVIF data ends early")
        self.pos += 1
        return self.data[self.pos - 1]

    def take(self, n):
        if self.pos + n > len(self.data):
            raise ValueError("HVIF data ends early")
        self.pos += n
        return self.data[self.pos - n:self.pos]

    def u16(self):
        return struct.unpack("<H", self.take(2))[0]

    def f32(self):
        return struct.unpack("<f", self.take(4))[0]

    def coord(self):
        v = self.u8()
        if v & 128:
            return (((v & 127) << 8) | self.u8()) / 102.0 - 128.0
        return v - 32.0

    def float24(self):
        b = self.take(3)
        v = (b[0] << 16) | (b[1] << 8) | b[2]
        if v == 0:
            return 0.0
        sign = (v & 0x800000) >> 23
        exponent = ((v & 0x7E0000) >> 17) - 32
        mantissa = (v & 0x01FFFF) << 6
        bits = (sign << 31) | ((exponent + 127) << 23) | mantissa
        return struct.unpack("<f", struct.pack("<I", bits))[0]

    def color(self, alpha, gray):
        if gray:
            g = self.u8()
            return (g, g, g, self.u8() if alpha else 255)
        r, g, b = self.u8(), self.u8(), self.u8()
        return (r, g, b, self.u8() if alpha else 255)


GRADIENT_LINEAR = 0  # the others (circular, diamond, conic, xy, sqrt-xy) are drawn as radial


def parse_hvif(data):
    r = Reader(data)
    if r.take(4) != b"ncif":
        raise ValueError("not an HVIF icon")

    styles = []
    for _ in range(r.u8()):
        kind = r.u8()
        if kind in (1, 3, 4, 5):
            alpha = kind in (1, 4)
            gray = kind in (4, 5)
            styles.append({"color": r.color(alpha, gray)})
        elif kind == 2:
            gtype, flags, count = r.u8(), r.u8(), r.u8()
            matrix = [r.float24() for _ in range(6)] if flags & 2 else None
            alpha, gray = not flags & 4, bool(flags & 16)
            stops = [(r.u8() / 255.0, r.color(alpha, gray)) for _ in range(count)]
            styles.append({"gradient": gtype, "matrix": matrix, "stops": stops})
        else:
            r.take(r.u16())
            styles.append({"color": (0, 0, 0, 0)})

    paths = []
    for _ in range(r.u8()):
        flags, count = r.u8(), r.u8()
        points = []
        if flags & 8:  # no curves
            for _ in range(count):
                p = (r.coord(), r.coord())
                points.append((p, p, p))
        elif flags & 4:  # commands
            commands = r.take((count + 3) // 4)
            last = (0.0, 0.0)
            for i in range(count):
                cmd = (commands[i // 4] >> ((i % 4) * 2)) & 3
                if cmd == 0:
                    p = (r.coord(), last[1])
                    pts = (p, p, p)
                elif cmd == 1:
                    p = (last[0], r.coord())
                    pts = (p, p, p)
                elif cmd == 2:
                    p = (r.coord(), r.coord())
                    pts = (p, p, p)
                else:
                    pts = tuple((r.coord(), r.coord()) for _ in range(3))
                points.append(pts)
                last = pts[0]
        else:
            for _ in range(count):
                points.append(tuple((r.coord(), r.coord()) for _ in range(3)))
        paths.append({"points": points, "closed": bool(flags & 2)})

    shapes = []
    for _ in range(r.u8()):
        if r.u8() != 10:
            r.take(r.u16())
            continue
        shape = {"style": r.u8()}
        shape["paths"] = [r.u8() for _ in range(r.u8())]
        flags = r.u8()
        shape["matrix"] = None
        if flags & 2:
            shape["matrix"] = [r.float24() for _ in range(6)]
        elif flags & 32:
            shape["matrix"] = [1, 0, 0, 1, r.coord(), r.coord()]
        shape["lod"] = (0.0, 4.0)
        if flags & 8:
            shape["lod"] = (r.u8() / 63.75, r.u8() / 63.75)
        shape["transformers"] = []
        if flags & 16:
            for _ in range(r.u8()):
                kind = r.u8()
                if kind == 20:
                    shape["transformers"].append(("affine", [r.f32() for _ in range(6)]))
                elif kind == 21:
                    width, join, miter = r.u8() - 128.0, r.u8(), r.u8()
                    shape["transformers"].append(("contour", width, join, miter))
                elif kind == 22:
                    shape["transformers"].append(("perspective", [r.float24() for _ in range(9)]))
                elif kind == 23:
                    width, options, miter = r.u8() - 128.0, r.u8(), r.u8()
                    shape["transformers"].append(("stroke", width, options & 15, options >> 4, miter))
                else:
                    r.take(r.u16())
        shapes.append(shape)
    return styles, paths, shapes


# -- SVG writer, following Haiku's src/libs/icon/IconRenderer.cpp

JOINS = {0: "miter", 1: "miter", 2: "round", 3: "bevel", 4: "miter"}
CAPS = {0: "butt", 1: "square", 2: "round"}


def num(v):
    s = "%.3f" % v
    s = s.rstrip("0").rstrip(".")
    return "0" if s in ("-0", "") else s


def matrix_attr(m):
    return "matrix(%s)" % " ".join(num(v) for v in m)


def multiply(a, b):
    """The affine matrix for applying b, then a (both as sx shy shx sy tx ty)."""
    return [
        a[0] * b[0] + a[2] * b[1], a[1] * b[0] + a[3] * b[1],
        a[0] * b[2] + a[2] * b[3], a[1] * b[2] + a[3] * b[3],
        a[0] * b[4] + a[2] * b[5] + a[4], a[1] * b[4] + a[3] * b[5] + a[5],
    ]


def perspective(m, p):
    x, y = p
    w = m[2] * x + m[5] * y + m[8] or 1e-9
    return ((m[0] * x + m[3] * y + m[6]) / w, (m[1] * x + m[4] * y + m[7]) / w)


def path_data(path, project=None):
    pts = path["points"]
    if project:
        pts = [tuple(project(p) for p in pt) for pt in pts]
    if not pts:
        return ""
    out = ["M%s %s" % (num(pts[0][0][0]), num(pts[0][0][1]))]
    pairs = list(zip(pts, pts[1:]))
    if path["closed"]:
        pairs.append((pts[-1], pts[0]))
    for (p0, _, out0), (p1, in1, _) in pairs:
        if out0 == p0 and in1 == p1:
            out.append("L%s %s" % (num(p1[0]), num(p1[1])))
        else:
            out.append("C%s %s %s %s %s %s" % tuple(num(v) for v in (*out0, *in1, *p1)))
    if path["closed"]:
        out.append("Z")
    return "".join(out)


def rgba(c):
    return "#%02x%02x%02x" % c[:3], c[3] / 255.0


def to_svg(data, size, title=""):
    styles, paths, shapes = parse_hvif(data)
    scale = size / 64.0
    defs, body, ids = [], [], {}

    def paint(index, extra):
        style = styles[index] if index < len(styles) else {"color": (0, 0, 0, 0)}
        if "color" in style:
            color, alpha = rgba(style["color"])
            return color, alpha
        m = style["matrix"] or [1, 0, 0, 1, 0, 0]
        if extra:
            m = multiply(extra, m)
        gid = "g%d" % len(defs)
        stops = "".join(
            '<stop offset="%s" stop-color="%s"%s/>' % (
                num(off), rgba(c)[0],
                "" if c[3] == 255 else ' stop-opacity="%s"' % num(c[3] / 255.0))
            for off, c in style["stops"])
        if style["gradient"] == GRADIENT_LINEAR:
            defs.append('<linearGradient id="%s" gradientUnits="userSpaceOnUse" x1="-64" y1="0" '
                        'x2="64" y2="0" gradientTransform="%s">%s</linearGradient>'
                        % (gid, matrix_attr(m), stops))
        else:
            defs.append('<radialGradient id="%s" gradientUnits="userSpaceOnUse" cx="0" cy="0" '
                        'r="64" gradientTransform="%s">%s</radialGradient>'
                        % (gid, matrix_attr(m), stops))
        return "url(#%s)" % gid, 1.0

    for shape in shapes:
        lo, hi = shape["lod"]
        if not (scale >= lo and (scale <= hi or hi >= 4.0)):
            continue
        affine, project, stroke, contour = None, None, None, None
        for t in shape["transformers"]:
            if t[0] == "affine":
                affine = t[1] if affine is None else multiply(t[1], affine)
            elif t[0] == "perspective":
                project = (lambda m: lambda p: perspective(m, p))(t[1])
            elif t[0] == "stroke":
                stroke = t
            elif t[0] == "contour":
                contour = t
        d = "".join(path_data(paths[i], project) for i in shape["paths"] if i < len(paths))
        if not d:
            continue
        fill, alpha = paint(shape["style"], None)
        opacity = "" if alpha >= 1 else ' fill-opacity="%s"' % num(alpha)
        if stroke:
            _, width, join, cap, miter = stroke
            el = ('<path d="%s" fill="none" stroke="%s" stroke-width="%s" stroke-linejoin="%s" '
                  'stroke-linecap="%s" stroke-miterlimit="%s"%s/>'
                  % (d, fill, num(abs(width)), JOINS.get(join, "miter"), CAPS.get(cap, "butt"),
                     num(max(miter, 1)), "" if alpha >= 1 else ' stroke-opacity="%s"' % num(alpha)))
        elif contour and contour[1] > 0:
            _, width, join, miter = contour
            el = ('<path d="%s" fill="%s" stroke="%s" stroke-width="%s" stroke-linejoin="%s" '
                  'stroke-miterlimit="%s"%s%s/>'
                  % (d, fill, fill, num(2 * width), JOINS.get(join, "miter"), num(max(miter, 1)),
                     opacity, "" if alpha >= 1 else ' stroke-opacity="%s"' % num(alpha)))
        elif contour and contour[1] < 0:
            # An inset contour: the shape minus a band of the given width along its edge.
            _, width, join, miter = contour
            mid = "m%d" % len(ids)
            ids[mid] = True
            defs.append('<mask id="%s" maskUnits="userSpaceOnUse" x="-128" y="-128" width="384" '
                        'height="384"><path d="%s" fill="#fff"/><path d="%s" fill="none" '
                        'stroke="#000" stroke-width="%s" stroke-linejoin="%s"/></mask>'
                        % (mid, d, d, num(-2 * width), JOINS.get(join, "miter")))
            el = '<path d="%s" fill="%s"%s mask="url(#%s)"/>' % (d, fill, opacity, mid)
        else:
            el = '<path d="%s" fill="%s"%s/>' % (d, fill, opacity)
        groups = []
        if shape["matrix"]:
            groups.append(shape["matrix"])
        if affine:
            groups.append(affine)
        for m in reversed(groups):
            el = '<g transform="%s">%s</g>' % (matrix_attr(m), el)
        body.append(el)

    head = ('<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 64 64">'
            % (size, size))
    if title:
        head += "<title>%s</title>" % title.replace("&", "&amp;").replace("<", "&lt;")
    if defs:
        head += "<defs>%s</defs>" % "".join(defs)
    return head + "".join(body) + "</svg>\n"


# -- sources

def rdef_icon(path, selector=""):
    text = open(path, encoding="utf-8", errors="replace").read()
    which = 1
    if "@" in selector:
        selector, n = selector.rsplit("@", 1)
        which = int(n)
    found = 0
    for m in re.finditer(r"^resource[^\n]*(?:VICN|vector_icon)[^\n]*$", text, re.M):
        if selector and selector not in m.group(0):
            continue
        found += 1
        if found < which:
            continue
        end = text.index("};", m.end())
        hexdata = "".join(re.findall(r'\$"([0-9A-Fa-f]*)"', text[m.end():end]))
        return bytes.fromhex(hexdata)
    raise LookupError("no vector icon %r in %s" % (selector or "(first)", path))


def depot_icon(package):
    os.makedirs(CACHE, exist_ok=True)
    path = os.path.join(CACHE, package + ".hvif")
    if not os.path.exists(path):
        print("  downloading", DEPOT_URL % package)
        req = urllib.request.Request(DEPOT_URL % package, headers={"User-Agent": "nocturne-design/1.0"})
        with urllib.request.urlopen(req, timeout=60) as r:
            data = r.read()
        with open(path, "wb") as f:
            f.write(data)
    return open(path, "rb").read()


def load(source, haiku):
    kind, _, ref = source.partition(":")
    if kind == "depot":
        return depot_icon(ref)
    if kind == "haiku":
        if not haiku:
            raise SystemExit("make_icons.py: --haiku is needed for %s" % source)
        file, _, selector = ref.partition("#")
        return rdef_icon(os.path.join(haiku, file), selector)
    raise SystemExit("make_icons.py: unknown source %s" % source)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--haiku", help="path to a Haiku source checkout")
    ap.add_argument("files", nargs="*", help="convert these .hvif files to SVG instead")
    ap.add_argument("--size", type=int, default=64, help="size for converted files")
    args = ap.parse_args()

    if args.files:
        for f in args.files:
            sys.stdout.write(to_svg(open(f, "rb").read(), args.size))
        return 0

    with open(MANIFEST, newline="", encoding="utf-8") as f:
        rows = list(csv.DictReader(f, delimiter="\t"))
    written = set()
    for row in rows:
        data = load(row["source"], args.haiku)
        for size in row["sizes"].split(","):
            size = int(size)
            out = os.path.join(ICONS, str(size), row["name"] + ".svg")
            os.makedirs(os.path.dirname(out), exist_ok=True)
            with open(out, "w", encoding="utf-8") as f:
                f.write(to_svg(data, size, row["title"]))
            written.add(os.path.relpath(out, ICONS))
        print(row["name"], row["sizes"])

    for d in os.listdir(ICONS):
        if d.isdigit():
            for name in os.listdir(os.path.join(ICONS, d)):
                rel = os.path.join(d, name)
                if rel not in written:
                    print("removing", rel)
                    os.remove(os.path.join(ICONS, rel))
    print("wrote %d files to %s" % (len(written), ICONS))
    return 0


if __name__ == "__main__":
    sys.exit(main())
