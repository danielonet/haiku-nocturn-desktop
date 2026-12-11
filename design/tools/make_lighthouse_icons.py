#!/usr/bin/env python3
"""Draws the lighthouse icon options for Nocturne as SVG and writes the page that compares them.

    python3 design/tools/make_lighthouse_icons.py

Each option has two drawings of the same idea, as a real icon does: a simple one for 16 to 48 px,
where only the tower, the lantern and one shooting star are left, and a full one for 64 px and up,
the About box and the splash screen. Output: design/assets/lighthouse/*.svg and
design/screens/lighthouse-options.html.
"""
import os

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', 'assets', 'lighthouse')
os.makedirs(OUT, exist_ok=True)

YELLOW = '#f5c542'
AMBER = '#ffdf8a'
CREAM = '#efe8d4'
SHADE = '#c9bf9f'
INK = '#14161d'
NAVY = '#0c1438'


def tile(tag, top, bottom, rim='#3a4f9a'):
    return (f'<defs><linearGradient id="{tag}sky" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="{top}"/>'
            f'<stop offset="1" stop-color="{bottom}"/></linearGradient>'
            f'<clipPath id="{tag}clip"><rect x="8" y="8" width="496" height="496" rx="112"/></clipPath></defs>'
            f'<rect x="4" y="4" width="504" height="504" rx="116" fill="{rim}"/>'
            f'<rect x="8" y="8" width="496" height="496" rx="112" fill="url(#{tag}sky)"/>')


def streak(tag, n, x, y, length, angle, width, opacity=1.0):
    """A shooting star: a bright head at (x, y) and a tail fading out behind it."""
    import math
    a = math.radians(angle)
    tx, ty = x - length * math.cos(a), y - length * math.sin(a)
    nx, ny = -math.sin(a) * width / 2, math.cos(a) * width / 2
    gid = f'{tag}st{n}'
    return (f'<defs><linearGradient id="{gid}" gradientUnits="userSpaceOnUse" x1="{x:.1f}" y1="{y:.1f}" x2="{tx:.1f}" y2="{ty:.1f}">'
            f'<stop offset="0" stop-color="#ffffff" stop-opacity="{opacity}"/><stop offset="1" stop-color="#bcd0ff" stop-opacity="0"/></linearGradient></defs>'
            f'<polygon points="{x + nx:.1f},{y + ny:.1f} {tx:.1f},{ty:.1f} {x - nx:.1f},{y - ny:.1f}" fill="url(#{gid})"/>'
            f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{width * 0.62:.1f}" fill="#fff" opacity="{opacity}"/>')


def star(x, y, r, color='#dbe4ff'):
    return f'<path d="M{x} {y - r}L{x + r * .28} {y - r * .28}L{x + r} {y}L{x + r * .28} {y + r * .28}L{x} {y + r}L{x - r * .28} {y + r * .28}L{x - r} {y}L{x - r * .28} {y - r * .28}Z" fill="{color}"/>'


def beam(tag, cx, cy, left, right, spread, reach, strength=0.55):
    gid = f'{tag}beam'
    out = (f'<defs><linearGradient id="{gid}R" gradientUnits="userSpaceOnUse" x1="{cx}" y1="{cy}" x2="{cx + reach}" y2="{cy}">'
           f'<stop offset="0" stop-color="{AMBER}" stop-opacity="{strength}"/><stop offset="1" stop-color="{AMBER}" stop-opacity="0.04"/></linearGradient>'
           f'<linearGradient id="{gid}L" gradientUnits="userSpaceOnUse" x1="{cx}" y1="{cy}" x2="{cx - reach}" y2="{cy}">'
           f'<stop offset="0" stop-color="{AMBER}" stop-opacity="{strength}"/><stop offset="1" stop-color="{AMBER}" stop-opacity="0.04"/></linearGradient></defs>')
    if right:
        out += f'<polygon points="{cx},{cy - 9} {cx + reach},{cy - spread} {cx + reach},{cy + spread * 0.55} {cx},{cy + 9}" fill="url(#{gid}R)"/>'
    if left:
        out += f'<polygon points="{cx},{cy - 9} {cx - reach},{cy - spread} {cx - reach},{cy + spread * 0.55} {cx},{cy + 9}" fill="url(#{gid}L)"/>'
    return out


def glow(tag, cx, cy, r):
    gid = f'{tag}glow'
    return (f'<defs><radialGradient id="{gid}"><stop offset="0" stop-color="{AMBER}" stop-opacity="0.85"/>'
            f'<stop offset="0.35" stop-color="{YELLOW}" stop-opacity="0.35"/><stop offset="1" stop-color="{YELLOW}" stop-opacity="0"/></radialGradient></defs>'
            f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="url(#{gid})"/>')


def lantern(cx, top, w, h, detail=True, roof=INK):
    x0 = cx - w / 2
    s = f'<rect x="{x0}" y="{top}" width="{w}" height="{h}" fill="{YELLOW}"/>'
    s += f'<rect x="{x0 + w * .18}" y="{top + h * .12}" width="{w * .64}" height="{h * .76}" fill="{AMBER}"/>'
    if detail:
        s += f'<rect x="{cx - 2.5}" y="{top}" width="5" height="{h}" fill="#8a5e14"/>'
    s += f'<polygon points="{x0 - w * .12},{top} {x0 + w * 1.12},{top} {cx + w * .26},{top - h * .55} {cx - w * .26},{top - h * .55}" fill="{roof}"/>'
    s += f'<circle cx="{cx}" cy="{top - h * .62}" r="{w * .07}" fill="{roof}"/>'
    return s


def tower(cx, top, bottom, w_top, w_bottom, detail=True, bands=0, band_color=None):
    s = (f'<polygon points="{cx - w_top / 2},{top} {cx + w_top / 2},{top} {cx + w_bottom / 2},{bottom} {cx - w_bottom / 2},{bottom}" fill="{CREAM}"/>'
         f'<polygon points="{cx + w_top * .08},{top} {cx + w_top / 2},{top} {cx + w_bottom / 2},{bottom} {cx + w_bottom * .1},{bottom}" fill="{SHADE}"/>')
    for i in range(bands):
        t0 = top + (bottom - top) * (0.18 + i * 0.3)
        t1 = t0 + (bottom - top) * 0.13
        wa = w_top + (w_bottom - w_top) * (t0 - top) / (bottom - top)
        wb = w_top + (w_bottom - w_top) * (t1 - top) / (bottom - top)
        s += f'<polygon points="{cx - wa / 2},{t0} {cx + wa / 2},{t0} {cx + wb / 2},{t1} {cx - wb / 2},{t1}" fill="{band_color}"/>'
    if detail:
        s += f'<rect x="{cx - 7}" y="{top + (bottom - top) * .34}" width="14" height="24" rx="3" fill="{INK}" opacity=".75"/>'
    return s


def gallery(cx, y, w, h=14):
    return f'<rect x="{cx - w / 2}" y="{y}" width="{w}" height="{h}" fill="{INK}"/>'


def wrap(inner):
    return f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 512 512" width="512" height="512">{inner}</svg>'


# ------------------------------------------------------------------ the options
def a_beacon(simple):
    t = 'a' + ('s' if simple else 'f')
    s = tile(t, '#0a1233', '#1d3f86') + f'<g clip-path="url(#{t}clip)">'
    if not simple:
        for x, y, r in ((90, 80, 9), (150, 150, 6), (430, 70, 8), (60, 250, 5), (455, 240, 6), (380, 150, 5), (225, 60, 5)):
            s += star(x, y, r)
        s += streak(t, 1, 410, 118, 150, 28, 9) + streak(t, 2, 330, 62, 95, 28, 6, .8)
    else:
        s += streak(t, 1, 405, 120, 170, 28, 20)
    s += glow(t, 256, 215, 170 if not simple else 140)
    s += beam(t, 256, 215, True, True, 70, 250, .5 if not simple else .6)
    s += '<polygon points="0,448 512,448 512,512 0,512" fill="#0b1a45"/>'
    s += tower(256, 262, 470, 62, 112, not simple, 0 if simple else 2, '#cdb77a')
    s += gallery(256, 246, 98, 18) + lantern(256, 176, 60, 70, not simple)
    s += '</g>'
    return wrap(s)


def b_headland(simple):
    t = 'b' + ('s' if simple else 'f')
    s = tile(t, '#0b1030', '#243f86') + f'<g clip-path="url(#{t}clip)">'
    if not simple:
        for x, y, r in ((300, 60, 8), (90, 70, 6), (440, 150, 7), (360, 40, 5), (50, 160, 5), (470, 60, 5)):
            s += star(x, y, r)
        s += streak(t, 1, 420, 110, 190, 24, 10) + streak(t, 2, 330, 70, 120, 24, 7, .85) + streak(t, 3, 470, 210, 100, 24, 6, .7)
    else:
        s += streak(t, 1, 430, 100, 200, 24, 22)
    s += '<polygon points="0,420 512,400 512,512 0,512" fill="#0b1a45"/>'
    s += beam(t, 168, 150, False, True, 60, 360, .6)
    s += glow(t, 168, 150, 120 if not simple else 100)
    s += f'<polygon points="0,380 120,350 250,372 330,420 330,512 0,512" fill="{INK}"/>'
    s += tower(168, 200, 372, 52, 92, not simple, 0 if simple else 2, '#cdb77a')
    s += gallery(168, 188, 84, 14) + lantern(168, 128, 50, 60, not simple)
    s += '</g>'
    return wrap(s)


def c_silhouette(simple):
    t = 'c' + ('s' if simple else 'f')
    s = tile(t, '#0a1030', '#3a4f9a', '#5c70b8') + f'<g clip-path="url(#{t}clip)">'
    s += f'<defs><linearGradient id="{t}hz" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#f5c542" stop-opacity="0"/><stop offset="1" stop-color="#f5a742" stop-opacity=".75"/></linearGradient></defs>'
    s += f'<rect x="0" y="260" width="512" height="252" fill="url(#{t}hz)"/>'
    if not simple:
        for x, y, r in ((90, 80, 8), (160, 150, 5), (420, 90, 7), (60, 230, 5), (330, 50, 5)):
            s += star(x, y, r)
        s += streak(t, 1, 400, 130, 170, 30, 9) + streak(t, 2, 300, 70, 90, 30, 6, .8)
    else:
        s += streak(t, 1, 395, 130, 170, 30, 20)
    s += glow(t, 256, 190, 130)
    s += f'<polygon points="0,430 150,410 260,440 400,415 512,435 512,512 0,512" fill="{NAVY}"/>'
    s += f'<polygon points="228,238 284,238 304,440 208,440" fill="{NAVY}"/>'
    s += f'<rect x="200" y="226" width="112" height="16" fill="{NAVY}"/>'
    s += lantern(256, 160, 62, 66, False, NAVY)
    s += '</g>'
    return wrap(s)


def d_crescent(simple):
    t = 'd' + ('s' if simple else 'f')
    s = tile(t, '#150f3a', '#2a3f86', '#5a4fae') + f'<g clip-path="url(#{t}clip)">'
    mr, cx, cr = (54, 412, 50) if not simple else (62, 418, 56)
    moon = (f'<mask id="{t}moon"><rect width="512" height="512" fill="#fff"/><circle cx="{cx}" cy="106" r="{cr}" fill="#000"/></mask>'
            f'<circle cx="390" cy="120" r="{mr}" fill="#f4e7b0" mask="url(#{t}moon)"/>')
    s += moon
    if not simple:
        for x, y, r in ((90, 80, 8), (170, 140, 5), (60, 220, 6), (300, 70, 5), (450, 250, 5)):
            s += star(x, y, r)
        s += streak(t, 1, 250, 120, 170, 22, 9) + streak(t, 2, 170, 60, 80, 22, 6, .8)
    else:
        s += streak(t, 1, 280, 110, 190, 22, 20)
    s += glow(t, 200, 250, 120)
    s += beam(t, 200, 250, False, True, 50, 300, .5)
    s += '<polygon points="0,440 512,430 512,512 0,512" fill="#0d1240"/>'
    s += tower(200, 292, 460, 50, 90, not simple, 0 if simple else 2, '#cdb77a')
    s += gallery(200, 278, 80, 13) + lantern(200, 222, 48, 56, not simple)
    s += '</g>'
    return wrap(s)


def e_badge(simple):
    t = 'e' + ('s' if simple else 'f')
    s = tile(t, '#0c1236', '#16296a', '#2c3f86') + f'<g clip-path="url(#{t}clip)">'
    s += f'<circle cx="256" cy="256" r="190" fill="#0f1a4a" stroke="{YELLOW}" stroke-width="{14 if simple else 10}"/>'
    s += f'<clipPath id="{t}disc"><circle cx="256" cy="256" r="182"/></clipPath><g clip-path="url(#{t}disc)">'
    if not simple:
        for x, y, r in ((160, 130, 6), (360, 150, 6), (130, 230, 5), (390, 250, 5), (300, 110, 5)):
            s += star(x, y, r)
        s += streak(t, 1, 380, 140, 130, 28, 8) + streak(t, 2, 320, 100, 70, 28, 5, .8)
    else:
        s += streak(t, 1, 375, 150, 130, 28, 16)
    s += glow(t, 256, 215, 110) + beam(t, 256, 215, True, True, 46, 190, .55)
    s += '<polygon points="0,400 512,400 512,512 0,512" fill="#0a1440"/>'
    s += tower(256, 255, 440, 50, 96, not simple, 0 if simple else 2, '#cdb77a')
    s += gallery(256, 243, 82, 14) + lantern(256, 187, 48, 56, not simple)
    s += '</g></g>'
    return wrap(s)


OPTIONS = [('beacon', 'Beacon', 'The tower centered, a beam to each side, two shooting stars. The calmest and most symmetric.', a_beacon),
           ('headland', 'Headland', 'The tower on a cliff at the left, one long beam across the sky, three shooting stars. The most like your picture.', b_headland),
           ('silhouette', 'Silhouette', 'A dark tower against a warm horizon glow. The strongest shape at 16 px.', c_silhouette),
           ('crescent', 'Crescent', 'A crescent moon, the tower low in the corner, a star crossing the beam. Quiet and a little violet.', d_crescent),
           ('badge', 'Badge', 'The scene in a round badge with a yellow ring. Stands out in the dock, and suits a splash screen.', e_badge)]

drawn = {}
for key, name, text, fn in OPTIONS:
    for mode in ('simple', 'full'):
        svg = fn(mode == 'simple')
        with open(os.path.join(OUT, f'{key}-{mode}.svg'), 'w') as f:
            f.write(svg)
        drawn[(key, mode)] = svg

css = '''
body{margin:0;background:#0b0c0f;font-family:Inter,sans-serif;color:#e6e8ec}
.sheet{width:1440px;height:900px;position:relative;overflow:hidden;background:#14161b;margin-bottom:12px}
h1{position:absolute;left:40px;top:26px;margin:0;font-size:24px;font-weight:600}
.lede{position:absolute;left:40px;top:62px;margin:0;font-size:14px;color:#aab2bf;width:1200px;line-height:1.5}
.card{position:absolute;top:128px;width:260px;height:740px;background:#1b1e24;border:1px solid #2a2e37;border-radius:10px}
.key{position:absolute;left:14px;top:12px;width:24px;height:24px;border-radius:50%;background:#f5c542;color:#1a1606;font-weight:700;font-size:12px;display:flex;align-items:center;justify-content:center}
.card h3{margin:0;padding:12px 16px 0 48px;font-size:15px;font-weight:600}
.card p{margin:0;padding:6px 16px 0 16px;font-size:12px;color:#8b93a1;line-height:1.45;height:72px}
.card .big{position:absolute;left:30px;top:96px;width:200px;height:200px}
.card .mid{position:absolute;left:16px;top:316px;display:flex;gap:12px;align-items:flex-end}
.card .tiny{position:absolute;left:16px;top:410px}
.dock{display:inline-flex;gap:10px;padding:8px 12px 6px;background:#1d2027;border:1px solid #2c313b;border-radius:14px}
.tile{display:flex;flex-direction:column;align-items:center;gap:4px}
.tile i{width:44px;height:44px;border-radius:10px;background:#262a33;display:flex;align-items:center;justify-content:center}
.tile b{width:18px;height:3px;border-radius:2px;background:#f5c542;display:block}
.small{display:flex;align-items:center;gap:12px;margin-top:14px}
.light{background:#e9dfc8;padding:8px 10px;display:inline-flex;align-items:center;gap:10px;border-radius:6px}
.lab{font-size:10px;color:#6b7382;margin:12px 0 4px}
.splash{position:absolute;left:16px;top:556px;width:228px;height:128px;overflow:hidden;border:1px solid #2c313b;background:radial-gradient(ellipse at 50% 40%,#1a2352,#080a16)}
.splash img{position:absolute;left:50%;top:10px;transform:translateX(-50%);width:76px;height:76px}
.splash span{position:absolute;left:0;right:0;top:90px;text-align:center;font-size:11px;font-weight:600;letter-spacing:1.5px;color:#e6e8ec}
.splash em{position:absolute;left:44px;right:44px;bottom:12px;height:3px;background:#2c313b}
.splash em:after{content:"";position:absolute;left:0;top:0;bottom:0;width:55%;background:#f5c542}
.full{position:absolute;left:16px;top:540px;font-size:10px;color:#6b7382}
'''
html = ['<!doctype html><html lang="en"><head><meta charset="utf-8"><title>Nocturne lighthouse icon options</title><meta name="viewport" content="width=1440">',
        '<link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600&amp;display=swap" rel="stylesheet">', f'<style>{css}</style></head><body>',
        '<div class="sheet"><h1>Lighthouse icon: 5 options, drawn as vectors</h1>'
        '<p class="lede">Each one is two drawings of the same idea. The simple drawing is used from 16 to 48 px: the tower, the lantern and one bold shooting star. '
        'The full drawing is used from 64 px up, in the About box and on the splash screen, and adds the stars, the sea and a second and third shooting star. '
        'Every card shows the large one, the dock at 44 px, the small sizes on dark and sepia, and a splash screen.</p>']
for n, (key, name, text, fn) in enumerate(OPTIONS):
    x = 40 + n * 276
    s_ = f'../assets/lighthouse/{key}-simple.svg'
    f_ = f'../assets/lighthouse/{key}-full.svg'
    html.append(f'<div class="card" style="left:{x}px"><div class="key">{n + 1}</div><h3>{name}</h3><p style="padding-top:36px;position:absolute;top:0">{text}</p>'
                f'<img class="big" src="{f_}" alt="">'
                f'<div class="mid"><img src="{f_}" width="96" height="96" alt=""><img src="{f_}" width="64" height="64" alt=""><img src="{s_}" width="48" height="48" alt=""></div>'
                f'<div class="tiny"><div class="dock"><div class="tile"><i><img src="{s_}" width="32" height="32" alt=""></i><b></b></div>'
                f'<div class="tile"><i><img src="{s_}" width="32" height="32" alt=""></i><b style="background:#4a505c"></b></div></div>'
                f'<div class="small"><img src="{s_}" width="32" height="32" alt=""><img src="{s_}" width="24" height="24" alt=""><img src="{s_}" width="16" height="16" alt="">'
                f'<div class="light"><img src="{s_}" width="32" height="32" alt=""><img src="{s_}" width="16" height="16" alt=""></div></div></div>'
                f'<div class="full">Splash screen</div><div class="splash"><img src="{f_}" alt=""><span>NOCTURNE</span><em></em></div></div>')
html.append('</div></body></html>')
with open(os.path.join(HERE, '..', 'screens', 'lighthouse-options.html'), 'w') as f:
    f.write('\n'.join(html))
print('wrote', len(drawn), 'drawings')
