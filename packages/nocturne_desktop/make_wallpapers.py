#!/usr/bin/env python3
"""Rebuild the wallpapers/ folder from wallpapers.tsv.

For each row it downloads the source image (cached in build/wallpaper-sources),
crops it to 16:9 when the crop column says so, scales it to fit 2560x1600,
writes it as a JPEG with the title, credit and license in its EXIF data, and
then writes wallpapers/CREDITS.txt.

Needs Python 3 and Pillow. Run it when wallpapers.tsv changes, then commit the
result; build.sh only packages what is already in wallpapers/.

    python3 make_wallpapers.py
"""

import csv
import os
import sys
import urllib.request

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
MANIFEST = os.path.join(HERE, "wallpapers.tsv")
OUT = os.path.join(HERE, "wallpapers")
CACHE = os.path.join(HERE, "build", "wallpaper-sources")
MAX_W, MAX_H = 2560, 1600
QUALITY = 88

Image.MAX_IMAGE_PIXELS = None


def fetch(url):
    os.makedirs(CACHE, exist_ok=True)
    path = os.path.join(CACHE, url.rsplit("/", 1)[-1])
    if not os.path.exists(path):
        print("  downloading", url)
        req = urllib.request.Request(url, headers={"User-Agent": "nocturne-wallpapers/1.0"})
        with urllib.request.urlopen(req, timeout=180) as r, open(path + ".part", "wb") as f:
            f.write(r.read())
        os.replace(path + ".part", path)
    return path


def crop(im, ratio):
    w, h = map(float, ratio.split(":"))
    target = w / h
    W, H = im.size
    if W / H > target:
        nw = round(H * target)
        left = (W - nw) // 2
        return im.crop((left, 0, left + nw, H))
    nh = round(W / target)
    top = (H - nh) // 2
    return im.crop((0, top, W, top + nh))


def credits_text(rows):
    lines = [
        "Nocturne wallpapers",
        "",
        "These images are free to use and share under the licenses named below.",
        "Each one keeps its credit; the full license texts are in",
        "/boot/system/data/licenses (CC-BY 4.0, Unsplash License).",
        "",
        "Changes made by the Nocturne project are listed with each image:",
        "cropping, scaling to fit 2560x1600, and saving as JPEG. Colors are",
        "unchanged.",
        "",
    ]
    for r in rows:
        lines += [
            r["file"],
            "  Title:   " + r["title"],
            "  Credit:  " + r["credit"],
            "  License: " + r["license"],
            "  Source:  " + r["page"],
        ]
        lines.append("  Changes: " + r["changes"])
        lines.append("")
    return "\n".join(lines)


def main():
    with open(MANIFEST, newline="", encoding="utf-8") as f:
        rows = list(csv.DictReader(f, delimiter="\t"))
    os.makedirs(OUT, exist_ok=True)
    wanted = {r["file"] for r in rows} | {"CREDITS.txt"}
    for name in os.listdir(OUT):
        if name not in wanted:
            print("removing", name)
            os.remove(os.path.join(OUT, name))

    for r in rows:
        print(r["file"])
        src = Image.open(fetch(r["source"]))
        icc = src.info.get("icc_profile")
        im = src.convert("RGB")
        changes = []
        if r["crop"]:
            im = crop(im, r["crop"])
            changes.append("cropped to " + r["crop"])
        size = im.size
        im.thumbnail((MAX_W, MAX_H), Image.LANCZOS)
        if im.size != size:
            changes.append("scaled to %dx%d" % im.size)
        changes.append("saved as JPEG")
        r["changes"] = ", ".join(changes)
        exif = Image.Exif()
        exif[0x010E] = r["title"]  # ImageDescription
        exif[0x013B] = r["credit"]  # Artist
        exif[0x8298] = "%s. License: %s. Source: %s" % (r["credit"], r["license"], r["page"])  # Copyright
        kwargs = {"quality": QUALITY, "optimize": True, "progressive": True, "exif": exif}
        if icc:
            kwargs["icc_profile"] = icc
        im.save(os.path.join(OUT, r["file"]), "JPEG", **kwargs)

    with open(os.path.join(OUT, "CREDITS.txt"), "w", encoding="utf-8") as f:
        f.write(credits_text(rows))
    print("wrote %d wallpapers to %s" % (len(rows), OUT))


if __name__ == "__main__":
    sys.exit(main())
