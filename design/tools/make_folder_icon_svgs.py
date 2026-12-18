#!/usr/bin/env python3
"""Write the SVG sources of the launcher's folder glyphs in the Heritage Dark style.

One glyph for each name the launcher's folders can take (globe, speaker, camera, keyboard,
wrench, disk, box, gear, gamepad, leaf, toolbox, folder), after
design/inserpation/nocturne-folder-icons.jpg. Same helpers as make_heritage_icon_svgs.py. Open each
SVG in Icon-O-Matic on Haiku and export it as HVIF next to it (File, Export as, HVIF); the HVIF
files go to data/Nocturne/system-icons as folder-NAME.hvif.

    python3 design/tools/make_folder_icon_svgs.py

Needs Python 3.
"""

import os

import make_heritage_icon_svgs as heritage
from make_heritage_icon_svgs import Icon, arc, gear, ring
import make_system_icon_svgs as system

OUT = os.path.join(os.path.dirname(os.path.dirname(heritage.HERE)), "design", "icons", "folders")


def globe():
	icon = Icon()
	ocean = icon.gradient("#6fb4ec", "#0f2a52", (4, 6, 46, 46), 1, 1, "#2f74b8")
	land = icon.gradient("#8bc255", "#3d7a28", (10, 12, 30, 30), 1, 1)
	paper = icon.gradient("#fbfaf0", "#cfcdb8", (34, 40, 28, 20), 0.5, 1)
	icon.circle(27, 29, 22, ocean, "#0a1a30", 1)
	icon.path("M12 20 C16 14 22 13 26 16 C28 20 23 22 24 26 C20 28 18 33 14 32 C10 29 10 24 12 20 Z",
		land)
	icon.path("M30 32 C36 30 42 33 43 38 C40 43 34 46 30 43 C28 39 27 35 30 32 Z", land)
	icon.path("M4 40 C16 56 46 52 60 28", "none", "#f0b429", 2.4)
	icon.path("M34 24 L58 12 L47 38 L42 29 Z", "#fbf8ec", "#8a8878", 0.8)
	icon.path("M42 29 L58 12 L44 33 Z", "#c9c6b0")
	icon.path("M34 42 L62 42 L62 60 L34 60 Z", paper, "#8a8878", 0.8)
	icon.path("M34 42 L48 53 L62 42", "none", "#8a8878", 0.8)
	return icon


def speaker():
	icon = Icon()
	rim = icon.gradient("#f6dd9a", "#8a5a22", (4, 6, 46, 52), 1, 1, "#e8b84a")
	cone = icon.gradient("#4a4034", "#0e0b08", (10, 14, 34, 34), 1, 1)
	dust = icon.gradient("#f0d398", "#9a6a2e", (18, 22, 18, 18), 1, 1)
	icon.path("M6 18 C6 12 14 8 28 6 C38 6 44 12 44 32 C44 52 38 58 28 58 C14 56 6 52 6 46 Z",
		"#2a2e34", "#0c0f12", 1)
	icon.circle(26, 32, 22, rim, "#6a4a1c", 0.8)
	icon.circle(26, 32, 17, cone, "#0c0f12", 0.8)
	icon.circle(26, 32, 8, dust, "#6a4a1c", 0.8)
	for r, o in ((8, 1.0), (14, 0.8), (20, 0.6)):
		icon.path(arc(46, 32, r, -50, 50), "none", "#f0b429", 2.6, ' opacity="%s"' % o)
	return icon


def camera():
	icon = Icon()
	body = icon.gradient("#ffe08a", "#c8860e", (4, 14, 50, 38), 0.4, 1)
	top = icon.gradient("#f3f3ee", "#9aa0a6", (8, 8, 38, 10), 0, 1)
	lens = icon.gradient("#5a6068", "#0a0c0e", (14, 20, 28, 28), 1, 1)
	glass = icon.gradient("#7fb0e8", "#1a3a68", (20, 26, 16, 16), 1, 1)
	paper = icon.gradient("#fbfaf0", "#cfcdb8", (40, 32, 22, 28), 0.4, 1)
	icon.path("M10 8 L24 8 L27 14 L8 14 Z", top, "#6a6e72", 0.8)
	icon.rect(4, 14, 50, 38, 6, body, "#7a4e08", 1)
	icon.rect(4, 14, 50, 9, 4, "#fff4c8", None, 0)
	icon.circle(29, 34, 15, "#2a2e34", "#0a0c0e", 1)
	icon.circle(29, 34, 12, lens, "#0a0c0e", 0.8)
	icon.circle(29, 34, 7, glass)
	icon.circle(25, 30, 2, "#ffffff")
	icon.circle(47, 20, 2.4, "#c83e3e")
	icon.path("M42 34 L58 34 L62 38 L62 60 L42 60 Z", paper, "#8a8878", 0.8)
	icon.path("M46 44 L58 44 M46 49 L58 49 M46 54 L55 54", "none", "#a8a698", 1)
	return icon


def keyboard():
	icon = Icon()
	body = icon.gradient("#f6f3e0", "#b8b49c", (2, 22, 52, 28), 0.4, 1)
	key = icon.gradient("#ffffff", "#d4d1bc", (4, 24, 6, 5), 0, 1)
	nib = icon.gradient("#fff0a8", "#b8780c", (40, 4, 14, 40), 1, 1)
	icon.path("M2 50 L8 24 L56 24 L58 50 Z", body, "#6e6a54", 1)
	for row in range(4):
		for col in range(9):
			x = 10 + col * 5.0 - row * 1.5
			y = 27 + row * 5.6
			icon.rect(round(x, 1), round(y, 1), 4.0, 4.2, 0.8, key, "#8a8670", 0.4)
	icon.rect(16, 45.5, 28, 3, 0.8, key, "#8a8670", 0.4)
	icon.path("M44 4 L52 8 L38 42 L34 40 Z", nib, "#7a4e08", 0.9)
	icon.path("M34 40 L38 42 L35 52 L30 44 Z", "#2a2e34", "#0a0c0e", 0.6)
	icon.path("M36 44 L35 50", "none", "#f0d398", 0.8)
	return icon


def wrench():
	icon = Icon()
	steel = icon.gradient("#f4f4ee", "#7d858c", (0, 0, 24, 56), 1, 0)
	amber = icon.gradient("#ffd870", "#b8720c", (0, 0, 14, 24), 1, 0)
	shaft = icon.gradient("#d8dce0", "#6a7278", (0, 0, 6, 34), 1, 0)

	def spanner():
		icon.path("M0 4 C0 0 8 -2 10 4 L8 12 L2 12 Z M2 12 L8 12 L8 54 C8 60 2 60 2 54 Z",
			steel, "#4a5258", 0.9)
	icon.group("translate(40 8) rotate(40) translate(-5 0)", spanner)

	def driver():
		icon.path("M0 0 L12 0 L10 22 L2 22 Z", amber, "#6a4408", 0.9)
		icon.path("M4 22 L8 22 L8 56 L4 56 Z", shaft, "#4a5258", 0.8)
	icon.group("translate(22 8) rotate(-40) translate(-6 0)", driver)
	return icon


def disk():
	icon = Icon()
	case = icon.gradient("#8a939d", "#2c3239", (4, 6, 50, 50), 1, 1)
	plat = icon.gradient("#fafafa", "#9098a0", (10, 10, 38, 38), 1, 1, "#d8dce0")
	chip = icon.gradient("#4a5058", "#14181c", (38, 38, 22, 22), 1, 1)
	icon.rect(4, 6, 50, 50, 5, case, "#0c0f12", 1)
	icon.circle(29, 30, 20, plat, "#4a5258", 0.8)
	icon.circle(29, 30, 6, "#4a5258")
	icon.circle(29, 30, 2.4, "#d8dce0")
	icon.path("M10 46 L34 28 L38 32 L16 52 Z", "#f0c050", "#7a4e08", 0.8)
	icon.rect(38, 38, 22, 22, 3, chip, "#0a0c0e", 0.8)
	for i in range(4):
		icon.path("M%d 36 L%d 38 M%d 60 L%d 62 M36 %d L38 %d M60 %d L62 %d" % (
			42 + i * 5, 42 + i * 5, 42 + i * 5, 42 + i * 5, 42 + i * 5, 42 + i * 5, 42 + i * 5,
			42 + i * 5), "none", "#f0c050", 1.2)
	icon.rect(44, 44, 10, 10, 1.5, "#2a8aa0", "#0a3a4a", 0.6)
	return icon


def box():
	return system.haikudepot()


def gearset():
	icon = Icon()
	silver = icon.gradient("#f2f4f6", "#6a7278", (2, 4, 44, 44), 1, 1, "#aeb4ba")
	amber = icon.gradient("#ffd870", "#b8720c", (30, 32, 30, 30), 1, 1)
	icon.path(gear(26, 28, 25, 19, 10, 9), "#3a4046")
	icon.path(gear(26, 27, 24, 18.4, 10, 9), silver, "#4a5258", 0.8)
	icon.path(ring(26, 27, 11, 6.4), "#8a929a", "#4a5258", 0.6)
	icon.circle(26, 27, 5, "#2a2e34")
	icon.path(gear(46, 46, 14, 10.5, 8, 0), "#6a4408")
	icon.path(gear(46, 46, 13, 9.8, 8, 0), amber, "#6a4408", 0.7)
	icon.circle(46, 46, 4, "#6a4408")
	return icon


def gamepad():
	icon = Icon()
	body = icon.gradient("#f8f4e4", "#aaa690", (2, 12, 60, 44), 0.3, 1)
	icon.path("M10 14 C22 10 42 10 54 14 C62 18 64 44 60 52 C56 58 48 54 44 46 L20 46 C16 54 8 58 4 52 C0 44 2 18 10 14 Z",
		body, "#5e5a46", 1)
	icon.rect(10, 26, 16, 6, 1.5, "#3a3e44")
	icon.rect(15, 21, 6, 16, 1.5, "#3a3e44")
	for x, y, c in ((46, 22, "#d84a4a"), (53, 29, "#e8c030"), (46, 36, "#3a8ad8"),
			(39, 29, "#4aa84a")):
		icon.circle(x, y, 4, c, "#2a2e34", 0.7)
	icon.circle(28, 40, 2.6, "#5a5e64")
	icon.circle(36, 40, 2.6, "#5a5e64")
	return icon


def leaf():
	icon = Icon()
	green = icon.gradient("#b8e070", "#2a6a1c", (2, 12, 34, 46), 1, 1)
	gold = icon.gradient("#ffe88a", "#d9780c", (20, 18, 38, 42), 1, 1)
	icon.path("M6 56 C0 36 10 18 34 12 C36 34 26 52 6 56 Z", green, "#1e4a12", 0.9)
	icon.path("M8 54 C16 40 24 28 32 18", "none", "#e8f4b8", 0.9)
	icon.path("M26 62 C22 40 34 22 60 20 C62 44 50 60 26 62 Z", gold, "#8a4a08", 0.9)
	icon.path("M28 60 C38 46 48 34 56 24", "none", "#fff4c0", 0.9)
	icon.path("M44 2 A9 9 0 1 0 54 14 A7 7 0 1 1 44 2 Z", "#ffd060", "#b8780c", 0.6)
	return icon


def toolbox():
	icon = Icon()
	body = icon.gradient("#e6c89a", "#a47c4a", (4, 18, 56, 40), 0.3, 1)
	flap = icon.gradient("#d8b484", "#9a7040", (4, 18, 56, 18), 0.3, 1)
	icon.path("M22 18 L22 10 C22 6 42 6 42 10 L42 18", "none", "#6a4a1c", 3)
	icon.rect(4, 18, 56, 40, 5, body, "#6a4a1c", 1)
	icon.path("M4 23 C4 18 8 18 8 18 L56 18 C56 18 60 18 60 23 L60 34 C48 40 16 40 4 34 Z",
		flap, "#6a4a1c", 0.9)
	icon.path("M8 25 L56 25", "none", "#f6e6c4", 0.8, ' opacity="0.6"')
	icon.rect(27, 33, 10, 9, 1.5, "#f0c050", "#7a4e08", 0.8)
	icon.circle(32, 37, 1.5, "#4a3008")
	icon.rect(10, 30, 4, 22, 1.2, "#b88a54", "#6a4a1c", 0.5)
	icon.rect(50, 30, 4, 22, 1.2, "#b88a54", "#6a4a1c", 0.5)
	return icon


def folder():
	icon = Icon()
	back = icon.gradient("#c8965a", "#8a5a2a", (4, 10, 56, 46), 0.3, 1)
	front = icon.gradient("#f6d494", "#b07a34", (4, 22, 56, 36), 0.3, 1)
	icon.path("M4 14 C4 10 6 8 10 8 L24 8 L30 14 L54 14 C58 14 60 16 60 20 L60 52 L4 52 Z",
		back, "#6a4a1c", 1)
	icon.path("M4 26 C4 22 6 20 10 20 L54 20 C58 20 60 22 60 26 L60 54 C60 56 58 58 54 58 L10 58 C6 58 4 56 4 54 Z",
		front, "#6a4a1c", 1)
	icon.path("M8 24 L56 24", "none", "#fff4d0", 1, ' opacity="0.6"')
	return icon


ICONS = {
	"folder-globe": globe,
	"folder-speaker": speaker,
	"folder-camera": camera,
	"folder-keyboard": keyboard,
	"folder-wrench": wrench,
	"folder-disk": disk,
	"folder-box": box,
	"folder-gear": gearset,
	"folder-gamepad": gamepad,
	"folder-leaf": leaf,
	"folder-toolbox": toolbox,
	"folder-folder": folder,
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
