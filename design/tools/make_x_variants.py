#!/usr/bin/env python3
"""Writes design/screens/window-buttons-x.html: options for the close button's X.

    python3 design/tools/make_x_variants.py
"""
import os

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(os.path.dirname(HERE), "screens", "window-buttons-x.html")
INK = "#1a1606"
YEL = "#f5c542"

BAR = f'<i style="display:block;width:100%;height:3px;background:{INK}"></i>'


def square(inner, align="center", fill=None, border=INK):
    bg = f"background:{fill};" if fill else ""
    return (f'<span style="width:12px;height:12px;box-sizing:border-box;border:1px solid {border};'
            f'{bg}display:flex;align-items:{align};justify-content:center;flex:none;'
            f'position:relative">{inner}</span>')


def svg(body, c=INK):
    return (f'<svg width="10" height="10" viewBox="0 0 10 10" style="position:absolute;left:0;'
            f'top:0" stroke="{c}" fill="none" shape-rendering="crispEdges">{body}</svg>')


OPTIONS = [
    ("1", "Now", "1px lines, inset 3. The one that looks thin.",
     svg('<path d="M2.5 2.5l5 5M7.5 2.5l-5 5" stroke-width="1"/>')),
    ("2", "2px", "Two pixels wide, same size.",
     svg('<path d="M2.5 2.5l5 5M7.5 2.5l-5 5" stroke-width="2"/>')),
    ("3", "2px, larger", "Two pixels wide and reaching further, inset 2.",
     svg('<path d="M2 2l6 6M8 2l-6 6" stroke-width="2"/>')),
    ("4", "3px, heavy", "As heavy as the 3px edge of zoom and minimize.",
     svg('<path d="M2.5 2.5l5 5M7.5 2.5l-5 5" stroke-width="3"/>')),
    ("5", "Blocks", "Square blocks along the diagonals, crisp at 12px.",
     svg(f'<g fill="{INK}" stroke="none"><rect x="1" y="1" width="2" height="2"/>'
         '<rect x="3" y="3" width="2" height="2"/><rect x="5" y="5" width="2" height="2"/>'
         '<rect x="7" y="7" width="2" height="2"/><rect x="7" y="1" width="2" height="2"/>'
         '<rect x="5" y="3" width="2" height="2"/><rect x="3" y="5" width="2" height="2"/>'
         '<rect x="1" y="7" width="2" height="2"/></g>')),
    ("6", "Bar-weight", "Two 3px bars crossing, matching the 3px edges.",
     svg('<path d="M1.5 1.5l7 7M8.5 1.5l-7 7" stroke-width="3" stroke-linecap="butt"/>')),
    ("7", "Filled square", "Close as a filled square with a tab-colored X, so it carries the same weight.",
     svg(f'<rect x="-1" y="-1" width="12" height="12" fill="{INK}" stroke="none"/>'
         f'<path d="M2.5 2.5l5 5M7.5 2.5l-5 5" stroke="{YEL}" stroke-width="2"/>')),
    ("8", "Bold, round", "2.5px lines with round ends, a softer weight.",
     svg('<path d="M2.5 2.5l5 5M7.5 2.5l-5 5" stroke-width="2.5" stroke-linecap="round"/>')),
]


def tab(x_inner):
    close = square(x_inner)
    zoom = square(BAR, "flex-start")
    mini = square(BAR, "flex-end")
    return (f'<div style="display:inline-flex;align-items:center;gap:4px;height:26px;padding:0 12px;'
            f'background:{YEL};color:{INK};font-size:12px;font-weight:600;white-space:nowrap">'
            f'{close}{zoom}{mini}<span style="margin-left:8px">Untitled 1</span></div>')


def card(i, key, name, text, inner):
    col, row = i % 4, i // 4
    left, top = 40 + col * 348, 124 + row * 352
    return f'''<div class="card" style="left:{left}px;top:{top}px">
<div class="key">{key}</div><h3>{name}</h3><p>{text}</p>
<div class="stage"><div class="z">{tab(inner)}</div></div>
<div class="small">{tab(inner)}<span>actual size</span></div></div>'''


def main():
    cards = "\n".join(card(i, *o) for i, o in enumerate(OPTIONS))
    html = f'''<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>Nocturne close button: X options</title>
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
.stage{{position:absolute;left:20px;right:20px;top:84px;height:150px;background:#14161b;border:1px solid #2a2e37;border-radius:6px;padding:52px 0 0 18px;box-sizing:border-box}}
.z{{transform:scale(2.3);transform-origin:left top;height:26px}}
.small{{position:absolute;left:20px;bottom:18px;display:flex;align-items:center;gap:14px;font-size:11px;color:#8b93a1}}
</style>
</head>
<body>
<div class="sheet">
<h1>Close button: 8 options for the X</h1>
<p class="lede">The same three outlined squares, with eight weights and shapes of the close mark. Each card shows the tab at 2.3 times the size and at actual size. The 3px edges of zoom and minimize stay as they are.</p>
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
