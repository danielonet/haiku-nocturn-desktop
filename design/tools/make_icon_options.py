#!/usr/bin/env python3
"""Cuts the Nocturne app icon and app image candidates out of the three lighthouse
pictures and writes design/screens/app-icon-options.html.

    python3 design/tools/make_icon_options.py 1.png 2.png 3.png

The three pictures are the generated sheets: each has an icon tile at the left or top
and the full scene. Icons are cut from the scenes, so all of them get the same rounded
square, and the tile that came with each picture is kept as a third choice.
"""
import os
import sys
from PIL import Image, ImageDraw

here = os.path.dirname(os.path.abspath(__file__))
out = os.path.join(here, '..', 'assets', 'app-icon')
os.makedirs(out, exist_ok=True)
srcs = [Image.open(p).convert('RGB') for p in sys.argv[1:4]]

# scene boxes in each picture, and square crops: (x, y, size)
SCENE = [(486, 163, 1515, 855), (520, 0, 1536, 1024), (0, 0, 1536, 1024)]
TILE = [(14, 262, 456, 730), (28, 222, 486, 726), (44, 36, 340, 332)]
KEEPER = [(520, 230, 480), (520, 225, 500), (240, 345, 620)]
LANTERN = [(640, 270, 300), (630, 240, 320), (370, 265, 340)]
IMAGE = [(486, 163, 1515, 806), (510, 0, 1536, 640), (0, 335, 1536, 1024)]
NAMES = ['Harbor light', 'Cape light', 'Headland light']


def squircle(img, size=512, radius=0.225, inset=0.0):
    img = img.resize((size, size), Image.LANCZOS).convert('RGBA')
    scale = 4
    mask = Image.new('L', (size * scale, size * scale), 0)
    d = ImageDraw.Draw(mask)
    m = int(inset * size * scale)
    d.rounded_rectangle((m, m, size * scale - 1 - m, size * scale - 1 - m), radius=int(radius * size * scale), fill=255)
    img.putalpha(mask.resize((size, size), Image.LANCZOS))
    return img


def crop_square(img, x, y, s):
    return img.crop((x, y, x + s, y + s))


cands = []   # (file, title, text)
for i, im in enumerate(srcs):
    n = i + 1
    a = squircle(crop_square(im, *KEEPER[i]))
    a.save(os.path.join(out, f'icon-{n}a.png'))
    b = squircle(crop_square(im, *LANTERN[i]))
    b.save(os.path.join(out, f'icon-{n}b.png'))
    t = im.crop(TILE[i])
    side = min(t.size)
    t = t.crop(((t.width - side) // 2, (t.height - side) // 2, (t.width + side) // 2, (t.height + side) // 2))
    squircle(t, inset=0.02).save(os.path.join(out, f'icon-{n}c.png'))
    cands += [(f'icon-{n}a.png', f'{NAMES[i]}: keeper', 'Tower, house and rocks. The whole scene in a tile.'),
              (f'icon-{n}b.png', f'{NAMES[i]}: lantern', 'Close on the lantern and its beam. Reads best at 16 and 32 px.'),
              (f'icon-{n}c.png', f'{NAMES[i]}: as drawn', 'The tile that came with the picture, cut square.')]

for i, im in enumerate(srcs):
    x0, y0, x1, y1 = IMAGE[i]
    pic = im.crop((x0, y0, x1, y1)).resize((1280, round(1280 * (y1 - y0) / (x1 - x0))), Image.LANCZOS)
    pic.save(os.path.join(out, f'image-{i + 1}.jpg'), quality=88)

# ---------------------------------------------------------------- the page
css = """
body{margin:0;background:#0b0c0f}
.sheet{width:1440px;height:900px;position:relative;overflow:hidden;background:#14161b;font-family:Inter,sans-serif;color:#e6e8ec;margin-bottom:12px}
h1{position:absolute;left:40px;top:26px;margin:0;font-size:24px;font-weight:600}
.lede{position:absolute;left:40px;top:62px;margin:0;font-size:14px;color:#aab2bf;width:1180px;line-height:1.5}
.card{position:absolute;width:432px;height:240px;background:#1b1e24;border:1px solid #2a2e37;border-radius:10px}
.key{position:absolute;left:14px;top:12px;width:24px;height:24px;border-radius:50%;background:#f5c542;color:#1a1606;font-weight:700;font-size:12px;display:flex;align-items:center;justify-content:center}
.card h3{margin:0;padding:12px 16px 0 48px;font-size:14px;font-weight:600}
.card p{margin:0;padding:2px 16px 0 48px;font-size:11px;color:#8b93a1;line-height:1.4}
.big{position:absolute;left:18px;top:70px;width:148px;height:148px}
.col{position:absolute;left:190px;top:66px;right:16px}
.dock{display:inline-flex;align-items:flex-end;gap:10px;padding:8px 12px 6px;background:#1d2027;border:1px solid #2c313b;border-radius:14px}
.tile{display:flex;flex-direction:column;align-items:center;gap:4px}
.tile i{width:44px;height:44px;border-radius:10px;background:#262a33;display:flex;align-items:center;justify-content:center}
.tile b{width:18px;height:3px;border-radius:2px;background:#f5c542;display:block}
.tile.n b{background:#4a505c}
.row{display:flex;align-items:center;gap:12px;margin-top:12px}
.row span{font-size:10px;color:#6b7382}
.light{background:#e9dfc8;padding:8px 10px;display:inline-flex;align-items:center;gap:10px;border-radius:6px}
.ban{position:absolute;left:18px;right:18px;top:292px;height:0}
.imgcard{position:absolute;width:432px;height:396px;background:#1b1e24;border:1px solid #2a2e37;border-radius:10px;overflow:hidden}
.imgcard img.p{position:absolute;left:0;top:0;width:432px;height:270px;object-fit:cover}
.imgcard h3{position:absolute;left:48px;top:282px;margin:0;font-size:14px;font-weight:600}
.imgcard p{position:absolute;left:48px;top:304px;right:16px;margin:0;font-size:11px;color:#8b93a1;line-height:1.4}
.imgcard .key{top:280px}
.banner{position:absolute;left:16px;right:16px;bottom:14px;height:44px;overflow:hidden;border:1px solid #2c313b;background:#14161b;display:flex;align-items:center}
.banner img{position:absolute;inset:0;width:100%;height:100%;object-fit:cover;opacity:.75}
.banner span{position:relative;margin-left:14px;font-size:13px;font-weight:600;color:#f3f4f6;text-shadow:0 1px 6px #000}
.banner em{position:relative;margin-left:auto;margin-right:14px;font-style:normal;font-size:11px;color:#cfd5de}
"""
html = ['<!doctype html><html lang="en"><head><meta charset="utf-8"><title>Nocturne app icon: options</title>',
        '<meta name="viewport" content="width=1440">',
        '<link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600&amp;display=swap" rel="stylesheet">',
        f'<style>{css}</style></head><body>']
html.append('<div class="sheet"><h1>App icon: 9 options</h1><p class="lede">Three lighthouse pictures, each cut three ways. Every card shows the icon large, as a dock tile (the way it sits in the dock, with the yellow running line), on the sepia desktop, and at 32, 24 and 16 px. The lantern cuts hold up best when small.</p>')
for n, (f, title, text) in enumerate(cands):
    x = 40 + (n % 3) * 452
    y = 124 + (n // 3) * 256
    src = f'../assets/app-icon/{f}'
    html.append(f'<div class="card" style="left:{x}px;top:{y}px"><div class="key">{n + 1}</div><h3>{title}</h3><p>{text}</p>'
                f'<img class="big" src="{src}" alt="">'
                f'<div class="col"><div class="dock"><div class="tile"><i><img src="{src}" width="32" height="32" alt=""></i><b></b></div>'
                f'<div class="tile n"><i><img src="{src}" width="32" height="32" alt=""></i><b></b></div></div>'
                f'<div class="row"><div class="light"><img src="{src}" width="48" height="48" alt=""></div>'
                f'<img src="{src}" width="32" height="32" alt=""><img src="{src}" width="24" height="24" alt=""><img src="{src}" width="16" height="16" alt=""><span>48 · 32 · 24 · 16</span></div></div></div>')
html.append('</div>')
html.append('<div class="sheet"><h1>App image: 3 options</h1><p class="lede">The wide picture for the Nocturne app: the banner on top of Nocturne Settings, the About box, and the HaikuDepot page. The strip under each picture shows the banner at its real size.</p>')
for i in range(3):
    x = 40 + i * 452
    src = f'../assets/app-icon/image-{i + 1}.jpg'
    html.append(f'<div class="imgcard" style="left:{x}px;top:124px"><img class="p" src="{src}" alt=""><div class="key">{chr(65 + i)}</div><h3>{NAMES[i]}</h3>'
                f'<p>{["The tower on the left third, with the beam across the Milky Way.", "A tall tower and a long beam. The most sky.", "The lantern close up, the widest beam, the brightest."][i]}</p>'
                f'<div class="banner"><img src="{src}" alt=""><span>Nocturne</span><em>Version 0.3</em></div></div>')
html.append('</div></body></html>')
with open(os.path.join(here, '..', 'screens', 'app-icon-options.html'), 'w') as f:
    f.write('\n'.join(html))
print(len(cands), 'icons,', 3, 'images')
