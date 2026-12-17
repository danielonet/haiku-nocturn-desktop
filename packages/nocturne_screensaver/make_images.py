#!/usr/bin/env python3
"""Rebuild a package's images/ folder from its images.tsv.

For each row it downloads the source image (cached in build/image-sources),
crops it when the crop column says so, scales it to fit 2560x1600, writes it
as a JPEG with the title, credit and license in its EXIF data into the folder
of its group, and then writes images/CREDITS.txt.

Needs Python 3 and Pillow. Run it when images.tsv changes, then commit the
result. With no argument it rebuilds this folder (the standard photos); give
another package folder to rebuild that one, such as the extension pack:

    python3 make_images.py
    python3 make_images.py ../nocturne_screensaver_extras

Wikimedia's servers limit how fast one client may download. The script waits
when it is asked to, so a first run takes a few minutes.
"""

import csv
import os
import sys
import textwrap
import time
import unicodedata
import urllib.error
import urllib.parse
import urllib.request

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
PKG = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else HERE
MANIFEST = os.path.join(PKG, "images.tsv")
OUT = os.path.join(PKG, "images")
CACHE = os.path.join(PKG, "build", "image-sources")
# Package folder -> (title of CREDITS.txt, name of the package it goes into)
PACKAGES = {
    "nocturne_screensaver": ("Nocturne screen saver images", "nocturne_screensaver_images"),
    "nocturne_screensaver_extras": ("Nocturne screen saver extension pack", "nocturne_screensaver_extras"),
}
MAX_W, MAX_H = 2560, 1600
QUALITY = 88
USER_AGENT = "screensaver-image-fetch/1.0 (one-time download of freely licensed images)"

Image.MAX_IMAGE_PIXELS = None


def fetch(url):
    os.makedirs(CACHE, exist_ok=True)
    name = urllib.parse.unquote(url.rsplit("/", 1)[-1])
    path = os.path.join(CACHE, name)
    if os.path.exists(path):
        return path
    wait = 30
    while True:
        print("  downloading", url)
        req = urllib.request.Request(url, headers={"User-Agent": USER_AGENT})
        try:
            with urllib.request.urlopen(req, timeout=180) as r, open(path + ".part", "wb") as f:
                f.write(r.read())
            break
        except urllib.error.HTTPError as e:
            if e.code != 429:
                raise
            wait = int(e.headers.get("retry-after") or min(wait * 2, 600))
            print("  server is busy, waiting %d s" % wait)
            time.sleep(wait)
        except (urllib.error.URLError, TimeoutError, ConnectionError) as e:
            wait = min(wait * 2, 600)
            print("  connection failed (%s), waiting %d s" % (e, wait))
            time.sleep(wait)
    os.replace(path + ".part", path)
    time.sleep(5)
    return path


def fetch_best(url):
    """The manifest lists some photos as 1920 pixel thumbnails. Ask for the 3840 pixel one first,
    so a photo can be scaled to 2560 pixels; Wikimedia refuses a size larger than the original, and
    then the listed one is used."""
    if "/1920px-" in url:
        try:
            return fetch(url.replace("/1920px-", "/3840px-"))
        except urllib.error.HTTPError as e:
            print("  no 3840 pixel version (%s), using the listed one" % e.code)
    return fetch(url)


def ascii_text(text, fallback):
    """EXIF text fields hold ASCII only. Drop accents from Latin letters; for
    other scripts use the fallback, the author name from the file name."""
    if all(ord(c) < 128 or "LATIN" in unicodedata.name(c, "") for c in text):
        return unicodedata.normalize("NFKD", text).encode("ascii", "ignore").decode()
    return fallback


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
    licenses = sorted({r["license"] for r in rows if r["license"] != "Public domain"})
    folder = os.path.basename(PKG)
    title, package = PACKAGES.get(folder, (folder, folder))
    # Keep each license name on one line: wrap with no-break spaces, then restore them.
    groups = list(dict.fromkeys(r["group"] for r in rows))
    nbsp = "\u00a0"
    intro = (
        "%d photos from Wikimedia Commons, in %d groups: %s. Each one is free to "
        "use and share under the license named below. The license texts (%s) are "
        "in /boot/system/documentation/packages/%s/licenses."
    ) % (len(rows), len(groups), ", ".join(g.lower() for g in groups),
         ", ".join(l.replace(" ", nbsp) for l in licenses), package)
    wrapped = textwrap.wrap(intro, 72, break_on_hyphens=False, break_long_words=False)
    lines = [title, ""] + [l.replace(" ", " ") for l in wrapped] + [
        "",
        "Changes made by the Nocturne project are listed with each image:",
        "cropping, scaling to fit 2560x1600, and saving as JPEG. Colors are",
        "unchanged. A changed image keeps the license of the original.",
        "",
    ]
    group = None
    for r in rows:
        if r["group"] != group:
            group = r["group"]
            lines += [group, "=" * len(group), ""]
        lines += [
            r["file"],
            "  Title:   " + r["title"],
            "  Credit:  " + r["credit"],
            "  License: " + r["license"],
            "  Source:  " + r["page"],
            "  Changes: " + r["changes"],
            "",
        ]
    return "\n".join(lines)


def main():
    with open(MANIFEST, newline="", encoding="utf-8") as f:
        rows = list(csv.DictReader(f, delimiter="\t"))
    os.makedirs(OUT, exist_ok=True)

    # Remove images that are no longer listed.
    wanted = {os.path.join(r["group"], r["file"]) for r in rows} | {"CREDITS.txt"}
    for root, dirs, files in os.walk(OUT):
        for name in files:
            rel = os.path.relpath(os.path.join(root, name), OUT)
            if rel not in wanted:
                print("removing", rel)
                os.remove(os.path.join(root, name))

    # With NOCTURNE_NEW_ONLY=1 the images already made are kept as they are, and only the
    # rows without one are downloaded; their "Changes" lines are read from the old CREDITS.txt.
    old_changes = {}
    old_credits = os.path.join(OUT, "CREDITS.txt")
    if os.environ.get("NOCTURNE_NEW_ONLY") and os.path.exists(old_credits):
        name = None
        for line in open(old_credits, encoding="utf-8"):
            if line.endswith(".jpg\n") and not line.startswith(" "):
                name = line.strip()
            elif line.startswith("  Changes: ") and name:
                old_changes[name] = line[len("  Changes: "):].strip()

    for r in rows:
        if r["file"] in old_changes and os.path.exists(os.path.join(OUT, r["group"], r["file"])):
            r["changes"] = old_changes[r["file"]]
            continue
        print(r["group"], "/", r["file"])
        src = Image.open(fetch_best(r["source"]))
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
        author = os.path.splitext(r["file"])[0].rsplit("(", 1)[-1].rstrip(")")
        credit = ascii_text(r["credit"], author + ", Wikimedia Commons")
        exif[0x010E] = ascii_text(r["title"], r["title"])  # ImageDescription
        exif[0x013B] = credit  # Artist
        exif[0x8298] = "%s. License: %s. Source: %s" % (credit, r["license"], r["page"])  # Copyright
        kwargs = {"quality": QUALITY, "optimize": True, "progressive": True, "exif": exif}
        if icc:
            kwargs["icc_profile"] = icc
        folder = os.path.join(OUT, r["group"])
        os.makedirs(folder, exist_ok=True)
        im.save(os.path.join(folder, r["file"]), "JPEG", **kwargs)

    with open(os.path.join(OUT, "CREDITS.txt"), "w", encoding="utf-8") as f:
        f.write(credits_text(rows))
    print("wrote %d images to %s" % (len(rows), OUT))


if __name__ == "__main__":
    sys.exit(main())
