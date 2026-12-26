#!/usr/bin/env python3
"""Put the icons of the Nocturne apps in the apps' .rdef files.

Most icons are gold glyphs with no tile behind them, after
design/inserpation/alternative-app-icon-set.jpg. Depot and Updates are colored, after the
HaikuIcons sheet (make_store_icon_svgs.py). The source of each icon is an SVG
in design/icons/apps (made by make_app_icon_svgs.py). The SVG was opened in Icon-O-Matic
on Haiku and exported as HVIF next to it (File, Export as, HVIF). This script writes the
HVIF bytes as a `resource vector_icon` block between two marker comments in
src/<app>/<name>.rdef, and a preview page to design/icons/nocturne-apps.html.

    python3 design/tools/make_app_icons.py

Needs Python 3.
"""

import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import make_icons  # noqa: E402  (the HVIF reader, used to check what is written)

BEGIN = "// begin icon (made by design/tools/make_app_icons.py)"
END = "// end icon"
ICONS = {
    "settings": "src/settings/NocturneSettings.rdef",
    "launcher": "src/launcher/NocturneLauncher.rdef",
    "dock": "src/dock/NocturneDock.rdef",
    "vitals": "src/vitals/Vitals.rdef",
    "network": "src/network/Network.rdef",
    "updates": "src/updates/Updates.rdef",
    "depot": "src/depot/Depot.rdef",
    "calculator": "src/calculator/Calculator.rdef",
    "player": "src/player/Player.rdef",
    "diskusage": "src/diskusage/DiskUsage.rdef",
    "files": "src/files/Files.rdef",
    "watchdog": "src/watchdog/Watchdog.rdef",
}


def rdef_block(data):
    lines = [BEGIN, "resource vector_icon {"]
    for i in range(0, len(data), 32):
        lines.append('\t$"%s"' % data[i:i + 32].hex())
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
    """A page with every icon at 128, 64, 32 and 16 pixels, drawn from the written bytes."""
    cells = []
    for name, data in drawn.items():
        sizes = "".join(make_icons.to_svg(data, size) for size in (128, 64, 32, 16))
        cells.append("<div><div class=\"sizes\">%s</div><p>%s</p></div>" % (sizes, name))
    page = ("<!DOCTYPE html><html><head><meta charset=\"utf-8\"><title>Nocturne app icons</title>"
            "<style>body{margin:0;padding:24px;background:#14161b;color:#aab2bf;font:12px Inter,"
            "sans-serif;display:flex;gap:28px;flex-wrap:wrap}.sizes{display:flex;gap:14px;"
            "align-items:flex-end}p{margin:8px 0 0}</style></head><body>%s</body></html>\n"
            % "".join(cells))
    with open(os.path.join(ROOT, "design", "icons", "nocturne-apps.html"), "w") as handle:
        handle.write(page)


def main():
    drawn = {}
    for name, relative in ICONS.items():
        with open(os.path.join(ROOT, "design", "icons", "apps", name + ".hvif"), "rb") as handle:
            data = handle.read()
        make_icons.parse_hvif(data)  # raises when the bytes are not a valid icon
        write_rdef(os.path.join(ROOT, relative), rdef_block(data))
        drawn[name] = data
        print("%-40s %4d bytes" % (relative, len(data)))
    preview(drawn)


if __name__ == "__main__":
    main()
