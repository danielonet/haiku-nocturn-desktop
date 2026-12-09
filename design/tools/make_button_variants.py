#!/usr/bin/env python3
"""Writes design/screens/window-buttons.html: variations on the three tab buttons.

    python3 design/tools/make_button_variants.py
"""
import os

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(os.path.dirname(HERE), "screens", "window-buttons.html")

INK = "#1a1606"          # text on the active tab
YEL = "#f5c542"          # active tab
GRAY_TAB = "#2a2e37"     # inactive tab
GRAY_INK = "#aab2bf"     # text on the inactive tab
RED, GREEN, BLUE = "#e5534b", "#3fae5a", "#4a8fe0"
PRED, PGREEN, PBLUE = "#f4a3a0", "#a3dcae", "#a8c9f2"


def x(c, w=1.4, s=8):
    return (f'<svg width="{s}" height="{s}" viewBox="0 0 8 8" stroke="{c}" stroke-width="{w}" '
            f'fill="none"><path d="M1 1l6 6M7 1 1 7"/></svg>')


def top(c, w=8, t=2):
    return f'<i style="display:block;width:{w}px;height:{t}px;background:{c}"></i>'


def box(size, bg, border, radius, inner, align="center", extra=""):
    b = f"border:1px solid {border};" if border else ""
    return (f'<span style="width:{size}px;height:{size}px;box-sizing:border-box;{b}'
            f'border-radius:{radius}px;background:{bg};display:flex;align-items:{align};'
            f'justify-content:center;flex:none;{extra}">{inner}</span>')


def trio(kind, active):
    ink = INK if active else GRAY_INK
    tab = YEL if active else GRAY_TAB
    if kind == "A":     # outlined squares, thick edge glyphs
        s = lambda inner, al="center": box(12, "transparent", ink, 0, inner, al)
        return [s(x(ink, 1.4, 8)),
                s(top(ink, 12, 3).replace("width:12px", "width:100%"), "flex-start"),
                s(top(ink, 12, 3).replace("width:12px", "width:100%"), "flex-end")], 8
    if kind == "B":     # mild fill, no outline
        m = (PRED, PGREEN, PBLUE) if active else ("#5a4048", "#3d5446", "#3b4a63")
        return [box(14, m[0], None, 3, x(ink)),
                box(14, m[1], None, 3, top(ink), "flex-start", "padding-top:3px"),
                box(14, m[2], None, 3, top(ink), "flex-end", "padding-bottom:3px")], 4
    if kind == "C":     # mild fill and a soft outline (what is installed)
        m = (PRED, PGREEN, PBLUE) if active else ("#5a4048", "#3d5446", "#3b4a63")
        o = "#7c6521" if active else "#6b7382"
        return [box(14, m[0], o, 3, x(ink)),
                box(14, m[1], o, 3, top(ink), "flex-start", "padding-top:2px"),
                box(14, m[2], o, 3, top(ink), "flex-end", "padding-bottom:2px")], 4
    if kind == "D":     # solid dots, glyphs inside
        c = (RED, GREEN, BLUE) if active else ("#6b7382",) * 3
        g = INK if active else "#14161b"
        return [box(12, c[0], None, 6, x(g, 1.3, 6)),
                box(12, c[1], None, 6, top(g, 6, 1.6), "flex-start", "padding-top:3px"),
                box(12, c[2], None, 6, top(g, 6, 1.6), "flex-end", "padding-bottom:3px")], 6
    if kind == "E":     # one joined capsule, thin dividers
        parts = [x(ink, 1.3, 8),
                 top(ink, 8, 2).replace("display:block", "display:block;margin-bottom:6px"),
                 top(ink, 8, 2).replace("display:block", "display:block;margin-top:6px")]
        cells = "".join(
            f'<span style="width:22px;height:16px;box-sizing:border-box;display:flex;'
            f'align-items:center;justify-content:center;'
            f'{"border-left:1px solid " + ink + ";" if i else ""}">{parts[i]}</span>'
            for i in range(3))
        return [f'<span style="display:flex;border:1px solid {ink};border-radius:8px;'
                f'overflow:hidden;background:{"rgba(26,22,6,.10)" if active else "rgba(255,255,255,.05)"}'
                f'">{cells}</span>'], 0
    if kind == "F":     # bare glyphs, no box
        s = lambda inner: box(14, "transparent", None, 0, inner)
        return [s(x(ink, 1.8, 9)),
                s(top(ink, 10, 3).replace("display:block", "display:block;margin-bottom:7px")),
                s(top(ink, 10, 3).replace("display:block", "display:block;margin-top:7px"))], 6
    if kind == "G":     # solid black tiles, tab-colored glyphs
        bg = INK if active else "#14161b"
        g = YEL if active else GRAY_INK
        return [box(14, bg, None, 2, x(g, 1.4)),
                box(14, bg, None, 2, top(g), "flex-start", "padding-top:3px"),
                box(14, bg, None, 2, top(g), "flex-end", "padding-bottom:3px")], 4
    if kind == "H":     # dark tiles, colored glyphs
        bg = "#1d2027"
        c = (RED, GREEN, BLUE) if active else ("#8b93a1",) * 3
        return [box(14, bg, "#3a3f4b", 4, x(c[0], 1.6)),
                box(14, bg, "#3a3f4b", 4, top(c[1]), "flex-start", "padding-top:3px"),
                box(14, bg, "#3a3f4b", 4, top(c[2]), "flex-end", "padding-bottom:3px")], 4
    raise ValueError(kind)


VARIANTS = [
    ("A", "Outlined squares", "The first idea: thin black squares, a thick edge for zoom and minimize."),
    ("B", "Mild fill", "Rounded, filled with pale red, green and blue, no outline."),
    ("C", "Mild fill and outline", "What is installed now: the fills with a soft olive outline."),
    ("D", "Dots", "Solid red, green and blue dots. The glyphs sit inside, smaller."),
    ("E", "One capsule", "The three buttons joined in one rounded strip with thin dividers."),
    ("F", "Bare glyphs", "No box at all: an X and a thick top or bottom line, with more air."),
    ("G", "Black tiles", "Solid near-black tiles with yellow glyphs, the strongest contrast."),
    ("H", "Dark tiles", "Dock-colored tiles with a thin rim and red, green and blue glyphs."),
]


def tab(kind, active, title="Untitled 1"):
    items, gap = trio(kind, active)
    bg = YEL if active else GRAY_TAB
    ink = INK if active else GRAY_INK
    weight = 600 if active else 400
    return (f'<div style="display:inline-flex;align-items:center;gap:{gap}px;height:26px;'
            f'padding:0 12px;background:{bg};color:{ink};font-size:12px;font-weight:{weight};'
            f'white-space:nowrap">{"".join(items)}<span style="margin-left:{max(6, 12 - gap)}px">'
            f'{title}</span></div>')


def card(i, name, text):
    col, row = i % 4, i // 4
    left, top = 40 + col * 348, 124 + row * 352
    return f'''<div class="card" style="left:{left}px;top:{top}px">
<div class="key">{name[0]}</div><h3>{name[1]}</h3><p>{text}</p>
<div class="stage"><div class="z">{tab(name[0], True)}</div>
<div class="z" style="margin-top:22px">{tab(name[0], False, "Terminal")}</div></div>
<div class="small">{tab(name[0], True)}<span>actual size</span></div></div>'''


def main():
    cards = "\n".join(card(i, (v[0], v[1]), v[2]) for i, v in enumerate(VARIANTS))
    html = f'''<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>Nocturne window buttons: 8 variations</title>
<meta name="viewport" content="width=1440">
<link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600&amp;display=swap" rel="stylesheet">
<style>
body{{margin:0;background:#0b0c0f}}
.sheet{{width:1440px;height:900px;position:relative;overflow:hidden;background:#14161b;font-family:Inter,sans-serif;color:#e6e8ec}}
h1{{position:absolute;left:40px;top:28px;margin:0;font-size:24px;font-weight:600}}
.lede{{position:absolute;left:40px;top:66px;margin:0;font-size:14px;color:#aab2bf;width:1100px;line-height:1.5}}
.card{{position:absolute;width:324px;height:330px;background:#1b1e24;border:1px solid #2a2e37;border-radius:10px}}
.card h3{{margin:0;padding:16px 20px 2px 54px;font-size:15px;font-weight:600}}
.card p{{margin:0;padding:0 20px 0 54px;font-size:12px;color:#8b93a1;line-height:1.5;height:36px}}
.key{{position:absolute;left:16px;top:14px;width:26px;height:26px;border-radius:50%;background:#f5c542;color:#1a1606;font-weight:700;font-size:13px;display:flex;align-items:center;justify-content:center}}
.stage{{position:absolute;left:20px;right:20px;top:84px;height:150px;background:#14161b;border:1px solid #2a2e37;border-radius:6px;padding:22px 0 0 18px;box-sizing:border-box}}
.z{{transform:scale(1.9);transform-origin:left top;height:26px}}
.small{{position:absolute;left:20px;bottom:18px;display:flex;align-items:center;gap:14px;font-size:11px;color:#8b93a1}}
</style>
</head>
<body>
<div class="sheet">
<h1>Window buttons: 8 variations</h1>
<p class="lede">Close, zoom and minimize on the left of the tab, in that order, in eight styles. Each card shows the active tab and an inactive one at about twice the size, and the active tab at actual size. Pick a letter, or mix: for example the shape of E with the colors of D.</p>
{cards}
</div>
</body>
</html>
'''
    with open(OUT, "w") as handle:
        handle.write(html)
    print(OUT)


if __name__ == "__main__":
    main()
