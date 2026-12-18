#!/usr/bin/env python3
"""Write the SVG sources of the Nocturne icons for Haiku's own applications.

Same Heritage Dark style and the same drawing helpers as make_heritage_icon_svgs.py, for the
icons of Haiku's disk, Trash (empty and full), WebPositive, Tracker, Terminal, the Deskbar leaf
and HaikuDepot (design/inserpation/nocturne-system-icons.jpg). Open each SVG in Icon-O-Matic on
Haiku and export it as HVIF next to it (File, Export as, HVIF). The HVIF files go to
data/Nocturne/system-icons in the package.

    python3 design/tools/make_system_icon_svgs.py

Needs Python 3.
"""

import os

import make_heritage_icon_svgs as heritage
from make_heritage_icon_svgs import Icon, arc, ring

OUT = os.path.join(os.path.dirname(os.path.dirname(heritage.HERE)), "design", "icons", "system")

GOLD = "#f0b429"
BRONZE_LIGHT = "#e8c07a"
BRONZE_DARK = "#7a5530"


def leaf(icon, cx, cy, size, rotate=-35):
	"""A golden leaf of the given length, tip up, turned by rotate degrees around its middle."""
	fill = icon.gradient("#ffe88a", "#d98a12", (-size / 3, -size / 2, size * 0.66, size), 0.6, 1)

	def shape():
		half = size / 2.0
		wide = size * 0.36
		icon.path("M0 %.2f C%.2f %.2f %.2f %.2f 0 %.2f C%.2f %.2f %.2f %.2f 0 %.2f Z" % (
			half, wide, half * 0.4, wide, -half * 0.5, -half,
			-wide, -half * 0.5, -wide, half * 0.4, half), fill, "#9a5e0a", 0.7)
		icon.path("M0 %.2f L0 %.2f" % (half * 0.9, -half * 0.55), "none", "#a8680c", 0.8)
	icon.group("translate(%.2f %.2f) rotate(%d)" % (cx, cy, rotate), shape)


def disk():
	icon = Icon()
	top = icon.gradient("#6b7480", "#343b45", (6, 14, 54, 30), 1, 1)
	front = icon.gradient("#3d444e", "#1d2229", (6, 32, 30, 20))
	side = icon.gradient("#2e343c", "#12161b", (34, 24, 26, 28))
	icon.path("M4 33 L30 14 L60 24 L36 46 Z", "#12161b")
	icon.path("M4 30 L30 11 L60 21 L36 43 Z", top, "#9aa3ad", 0.8)
	icon.path("M4 30 L36 43 L36 52 L4 39 Z", front, "#0e1115", 0.8)
	icon.path("M36 43 L60 21 L60 30 L36 52 Z", side, "#0e1115", 0.8)
	icon.path("M10 33 L30 41 L30 43 L10 35 Z", "#0e1115")
	icon.circle(41, 47, 1.6, "#3fe0e8")
	leaf(icon, 33, 27, 18, -50)
	leaf(icon, 22, 33, 8, -60)
	return icon


def _can(icon):
	rim = icon.gradient("#f0d398", "#9a6a2e", (10, 8, 44, 12), 1, 0, "#fff0c8")
	body = icon.gradient("#5a626c", "#1e2329", (10, 14, 44, 44), 1, 0, "#7e8791")
	inside = icon.gradient("#1b1f24", "#3a424b", (14, 9, 36, 9))
	pedal = icon.gradient("#f0d398", "#8a5a22", (44, 52, 14, 8))
	icon.path("M13 16 L17 56 C18 59 46 59 47 56 L51 16 Z", body, "#15191d", 0.8)
	for x in (20, 26, 32, 38, 44):
		icon.path("M%d 20 L%d 55" % (x, x + (x - 32) * 0.08), "none", "#14181c", 1.2,
			' opacity="0.7"')
	icon.path("M21 22 L22 54", "none", "#9aa3ad", 0.8, ' opacity="0.35"')
	icon.path("M10 14 A22 6 0 1 0 54 14 A22 6 0 1 0 10 14 Z", rim, "#6a4a1c", 0.8)
	icon.path("M13.5 14 A18.5 4.6 0 1 0 50.5 14 A18.5 4.6 0 1 0 13.5 14 Z", inside)
	icon.path("M48 56 L58 56 L58 61 L46 61 Z", pedal, "#6a4a1c", 0.6)


def trash_empty():
	icon = Icon()
	_can(icon)
	return icon


def trash_full():
	icon = Icon()
	_can(icon)
	sheet = icon.gradient("#fbfaf0", "#cfcdb8", (16, 0, 32, 16), 0.6, 1)
	icon.path("M14 14 L18 3 L28 7 L30 15 Z", sheet, "#8a8878", 0.6)
	icon.path("M26 15 L28 2 L40 4 L42 15 Z", sheet, "#8a8878", 0.6)
	icon.path("M38 15 L42 5 L52 9 L50 16 Z", sheet, "#8a8878", 0.6)
	icon.path("M32 10 L35 8 L37 11 L34 12 Z", "#e4e2cf", "#8a8878", 0.5)
	icon.path("M18 14 A14 3 0 0 0 46 14 L46 15 A14 3.4 0 0 1 18 15 Z", "#14181c")
	return icon


def webpositive():
	icon = Icon()
	ocean = icon.gradient("#6fb4ec", "#0f2a52", (8, 4, 46, 46), 1, 1, "#2f74b8")
	land = icon.gradient("#8bc255", "#3d7a28", (14, 10, 30, 30), 1, 1)
	gold = icon.gradient("#fff0c0", "#a8742a", (4, 40, 56, 22), 1, 0, "#e8c07a")
	icon.path("M26 50 L38 50 L40 56 L24 56 Z", "#8a5a22")
	icon.path("M14 57 C14 53 50 53 50 57 C50 62 14 62 14 57 Z", gold, "#6a4a1c", 0.7)
	icon.circle(31, 27, 23, ocean, "#0a1a30", 1)
	icon.path("M16 18 C20 12 26 11 30 14 C32 18 27 20 28 24 C24 26 22 31 18 30 C14 27 14 22 16 18 Z",
		land)
	icon.path("M34 30 C40 28 46 31 47 36 C44 41 38 44 34 41 C32 37 31 33 34 30 Z", land)
	icon.path(arc(31, 27, 23, -80, 80), "none", "#ffffff", 0.9, ' opacity="0.25"')
	icon.path("M4 40 C16 54 44 52 58 30", "none", "#f0c050", 1.6, ' opacity="0.9"')
	icon.path("M36 23 L58 12 L47 38 L42 29 Z", "#fbf8ec", "#8a8878", 0.8)
	icon.path("M42 29 L58 12 L44 33 Z", "#c9c6b0")
	icon.path("M4 6 L10 6 L10 0 L14 0 L14 6 L20 6 L20 10 L14 10 L14 16 L10 16 L10 10 L4 10 Z",
		"#f0b429", "#9a6a10", 0.6, ' transform="translate(0 4) scale(0.9)"')
	return icon


def tracker():
	icon = Icon()
	cabinet = icon.gradient("#5a626c", "#232a31", (6, 22, 40, 38), 1, 1)
	drawer = icon.gradient("#e9c98a", "#a7762f", (10, 34, 34, 24))
	paper = icon.gradient("#fbf3d8", "#d8c996", (14, 26, 28, 10), 0.4, 1)
	rim = icon.gradient("#fff0c0", "#9a6a2e", (30, 4, 26, 26), 1, 1)
	glass = icon.gradient("#bfe0ff", "#3a6aa0", (36, 8, 16, 16), 1, 1)
	icon.path("M6 27 L24 20 L46 26 L46 58 L26 62 L6 56 Z", "#161a1f")
	icon.path("M6 26 L26 20 L46 26 L26 32 Z", "#7a838d", "#0e1115", 0.7)
	icon.path("M6 26 L26 32 L26 62 L6 56 Z", cabinet, "#0e1115", 0.7)
	icon.path("M26 32 L46 26 L46 56 L26 62 Z", "#2c333b", "#0e1115", 0.7)
	icon.path("M10 36 L26 40 L26 58 L10 54 Z", drawer, "#6a4a1c", 0.7)
	icon.path("M12 32 L26 34 L26 40 L12 36 Z", paper, "#8a7a4a", 0.6)
	icon.path("M17 45 L22 46.5 L22 48 L17 46.5 Z", "#5a3a12")
	icon.path("M32 40 L42 37", "none", "#9aa3ad", 1.4)
	icon.circle(43, 16, 11, glass)
	icon.path(ring(43, 16, 11.5, 8.3), rim, "#6a4a1c", 0.6)
	icon.path("M35 24 L26 34", "none", "#8a5a22", 4, "")
	icon.path("M35 24 L26 34", "none", "#e8c07a", 2)
	return icon


def terminal():
	icon = Icon()
	shell = icon.gradient("#6a727c", "#20262c", (6, 4, 52, 46), 1, 1)
	glass = icon.gradient("#2a2418", "#0c0a06", (12, 10, 36, 28), 1, 1)
	stand = icon.gradient("#4a525c", "#1a1f24", (18, 50, 28, 10))
	icon.path("M24 50 L40 50 L44 58 L20 58 Z", stand, "#0e1115", 0.7)
	icon.path("M14 58 L50 58 L50 61 L14 61 Z", "#14181c")
	icon.path("M8 8 C8 4 12 3 16 3 L52 5 C57 6 57 10 57 12 L57 44 C57 48 54 50 50 50 L14 50 C9 50 8 47 8 44 Z",
		shell, "#0a0d10", 1)
	icon.path("M12 10 C12 8 14 7 16 7 L48 9 C51 9.5 52 11 52 13 L52 40 C52 43 50 45 47 45 L17 45 C13 45 12 43 12 41 Z",
		glass, "#c9a24a", 1.4)
	icon.path("M18 17 L25 22 L18 27", "none", "#f6c85a", 2.4)
	icon.path("M28 29 L38 29", "none", "#f6c85a", 2.4)
	icon.path("M14 12 L40 12", "none", "#ffffff", 1.2, ' opacity="0.18"')
	icon.circle(50, 47, 1.4, "#e0a010")
	return icon


def deskbar():
	icon = Icon()
	button = icon.gradient("#6a727c", "#1c2127", (3, 6, 58, 54), 1, 1)
	well = icon.gradient("#1a1f25", "#434b55", (10, 12, 44, 42), 0.4, 1)
	icon.path(arc(32, 36, 29, 0, 360) + "Z", "#0c0f12")
	icon.path(arc(32, 33, 29, 0, 360) + "Z", button, "#9aa3ad", 0.8)
	icon.path(arc(32, 33, 23, 0, 360) + "Z", well, "#0e1115", 0.8)
	leaf(icon, 33, 32, 30, -40)
	return icon


def haikudepot():
	icon = Icon()
	card = icon.gradient("#dcb27a", "#a87a44", (4, 28, 56, 34), 1, 1)
	card_dark = icon.gradient("#b88a54", "#7e5630", (4, 28, 56, 34), 1, 1)
	flap = icon.gradient("#ecc690", "#c79458", (4, 14, 56, 20), 0.6, 1)
	disc = icon.gradient("#f4f4f8", "#a8aab8", (34, 4, 22, 22), 1, 1, "#d8d8e8")
	blue = icon.gradient("#6aaeea", "#2a62a0", (12, 16, 16, 16), 1, 1)
	yellow = icon.gradient("#ffe27a", "#d89a14", (24, 22, 14, 14), 1, 1)
	red = icon.gradient("#ee6a5e", "#b02a2a", (34, 18, 14, 14), 1, 1)
	icon.path("M4 22 L16 12 L26 18 L20 28 Z", flap, "#7e5630", 0.8)
	icon.path("M60 22 L48 12 L38 18 L44 28 Z", flap, "#7e5630", 0.8)
	icon.circle(46, 14, 10, disc, "#7a7c8c", 0.8)
	icon.circle(46, 14, 2.4, "#3a3c4c")
	icon.path("M12 22 L22 16 L30 20 L20 27 Z", blue, "#1e4a7a", 0.6)
	icon.path("M12 22 L20 27 L20 36 L12 31 Z", "#3a78b8", "#1e4a7a", 0.6)
	icon.path("M30 26 L40 22 L46 26 L36 31 Z", red, "#7a1e1e", 0.6)
	icon.path("M30 26 L36 31 L36 38 L30 34 Z", "#c04038", "#7a1e1e", 0.6)
	icon.path("M24 28 L32 25 L38 29 L30 33 Z", yellow, "#8a5a08", 0.6)
	icon.path("M4 28 L32 38 L32 62 L4 52 Z", card, "#6a4a1c", 0.8)
	icon.path("M32 38 L60 28 L60 52 L32 62 Z", card_dark, "#6a4a1c", 0.8)
	icon.path("M4 28 L32 38 L60 28", "none", "#7e5630", 0.8)
	icon.path("M32 42 L32 62", "none", "#8a6030", 2, ' opacity="0.6"')
	icon.path("M42 44 L52 41 L52 47 L42 50 Z", "#f4eedc", "#8a7a4a", 0.5, ' opacity="0.9"')
	return icon


ICONS = {
	"disk": disk,
	"trash": trash_empty,
	"trash-full": trash_full,
	"webpositive": webpositive,
	"tracker": tracker,
	"terminal": terminal,
	"deskbar": deskbar,
	"haikudepot": haikudepot,
}


def main():
	os.makedirs(OUT, exist_ok=True)
	for name, build in ICONS.items():
		path = os.path.join(OUT, name + ".svg")
		with open(path, "w") as handle:
			handle.write(build().text())
		print("wrote", path)


if __name__ == "__main__":
	main()
