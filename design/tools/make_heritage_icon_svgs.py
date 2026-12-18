#!/usr/bin/env python3
"""Write the SVG sources of the Nocturne app icons in the Heritage Dark style.

Volumetric icons in the colors of BeOS and Haiku (design/inserpation/haiku-heritage-dark-mode.jpg):
bronze gears, cream plastic, a blue glass lens, a leaf green screen. They are drawn on a 64 by 64
grid with linear gradients only, no filters, so Icon-O-Matic imports them as they are. Open an SVG
in Icon-O-Matic on Haiku and export it as HVIF next to it (File, Export as, HVIF), then run
make_app_icons.py to put the HVIF in the apps' .rdef files.

    python3 design/tools/make_heritage_icon_svgs.py

Needs Python 3.
"""

import math
import os

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(os.path.dirname(os.path.dirname(HERE)), "design", "icons", "apps")

# the legacy palette of the design sheet
YELLOW = "#f9d342"
AMBER = "#e0a010"
SKY = "#3a86c8"
NAVY = "#16263b"
SLATE = "#182230"
LEAF = "#64a338"
CRIMSON = "#c83e3e"
CREAM = "#eaebd8"


class Icon:
	def __init__(self):
		self.defs = []
		self.body = []
		self.count = 0

	def gradient(self, top, bottom, box, dx=0, dy=1, middle=None):
		"""A linear gradient over box (x, y, width, height), in the units of the drawing.

		Icon-O-Matic ignores gradients that are relative to the bounding box of a shape, so the
		coordinates are absolute. (dx, dy) is the direction: (0, 1) runs from top to bottom,
		(1, 1) from the top left to the bottom right.
		"""
		bx, by, bw, bh = box
		self.count += 1
		name = "g%d" % self.count
		stops = '<stop offset="0" stop-color="%s"/>' % top
		if middle is not None:
			stops += '<stop offset="0.5" stop-color="%s"/>' % middle
		stops += '<stop offset="1" stop-color="%s"/>' % bottom
		self.defs.append('<linearGradient id="%s" gradientUnits="userSpaceOnUse" x1="%.2f" y1="%.2f" '
			'x2="%.2f" y2="%.2f">%s</linearGradient>' % (name,
				bx + bw * (0.5 - dx / 2.0), by + bh * (0.5 - dy / 2.0),
				bx + bw * (0.5 + dx / 2.0), by + bh * (0.5 + dy / 2.0), stops))
		return "url(#%s)" % name

	def path(self, data, fill, stroke=None, width=0, extra=""):
		line = ""
		if stroke is not None:
			line = ' stroke="%s" stroke-width="%s" stroke-linejoin="round" stroke-linecap="round"' % (
				stroke, width)
		self.body.append('<path d="%s" fill="%s"%s%s/>' % (data, fill, line, extra))

	def rect(self, x, y, w, h, radius, fill, stroke=None, width=0):
		line = ""
		if stroke is not None:
			line = ' stroke="%s" stroke-width="%s"' % (stroke, width)
		self.body.append('<rect x="%s" y="%s" width="%s" height="%s" rx="%s" fill="%s"%s/>'
			% (x, y, w, h, radius, fill, line))

	def circle(self, cx, cy, radius, fill, stroke=None, width=0):
		line = ""
		if stroke is not None:
			line = ' stroke="%s" stroke-width="%s"' % (stroke, width)
		self.body.append('<circle cx="%s" cy="%s" r="%s" fill="%s"%s/>' % (cx, cy, radius, fill, line))

	def group(self, transform, inner):
		self.body.append('<g transform="%s">' % transform)
		inner()
		self.body.append('</g>')

	def text(self):
		return ('<?xml version="1.0" encoding="UTF-8"?>\n'
			'<svg xmlns="http://www.w3.org/2000/svg" width="64" height="64" viewBox="0 0 64 64">'
			'<defs>%s</defs>%s</svg>\n' % ("".join(self.defs), "".join(self.body)))


def arc(cx, cy, radius, start, end):
	"""Cubic Bezier path of an arc, angles in degrees, y down."""
	count = max(1, int(math.ceil(abs(end - start) / 90.0)))
	step = (end - start) / count
	path = ""
	for i in range(count):
		a = math.radians(start + i * step)
		b = math.radians(start + (i + 1) * step)
		k = 4.0 / 3.0 * math.tan((b - a) / 4.0)
		p0 = (cx + radius * math.cos(a), cy + radius * math.sin(a))
		p3 = (cx + radius * math.cos(b), cy + radius * math.sin(b))
		c1 = (p0[0] - k * radius * math.sin(a), p0[1] + k * radius * math.cos(a))
		c2 = (p3[0] + k * radius * math.sin(b), p3[1] - k * radius * math.cos(b))
		if i == 0:
			path += "M%.2f %.2f " % p0
		path += "C%.2f %.2f %.2f %.2f %.2f %.2f " % (c1 + c2 + p3)
	return path


def ring(cx, cy, outer, inner):
	"""A ring as one path: the inner circle runs the other way, so it is a hole."""
	first = arc(cx, cy, outer, 0, 360)
	second = arc(cx, cy, inner, 360, 0)
	return first + "Z " + second + "Z"


def gear(cx, cy, outer, inner, teeth, turn=0.0):
	"""A gear outline with trapezoid teeth."""
	points = []
	for i in range(teeth):
		base = turn + i * 360.0 / teeth
		for delta, radius in ((-0.30, inner), (-0.17, outer), (0.17, outer), (0.30, inner)):
			a = math.radians(base + delta * 360.0 / teeth)
			points.append((cx + radius * math.cos(a), cy + radius * math.sin(a)))
	return "M" + " L".join("%.2f %.2f" % p for p in points) + " Z"


def settings():
	icon = Icon()
	bronze = icon.gradient("#e0b27a", "#7a5530", (4.5, 17.5, 37, 37), 1, 1)
	bronze_dark = icon.gradient("#c79458", "#5d3f22", (3, 16, 40, 40), 1, 1)
	hole = icon.gradient("#3a2a1a", "#6a4a2a", (13.5, 26.5, 19, 19))
	steel = icon.gradient("#f2f2ec", "#8d949b", (0, 3, 20, 34), 1, 0)
	icon.path(gear(23, 36, 20, 15.5, 10, 9), bronze_dark)
	icon.path(gear(23, 36, 18.5, 14.5, 10, 9), bronze)
	icon.path(ring(23, 36, 9.5, 5.5), hole)
	icon.circle(23, 36, 5.2, "#4a331d")
	icon.path(gear(47, 17, 12, 9, 8, 0), bronze_dark)
	icon.path(gear(47, 17, 11, 8.3, 8, 0), bronze)
	icon.circle(47, 17, 4.2, hole)

	def wrench():
		icon.path("M7 3 L13 3 L13 10 C19 11 20 19 13 21 L13 37 L7 37 L7 21 C0 19 1 11 7 10 Z",
			steel, "#59636b", 0.8)
	icon.group("translate(47 45) rotate(-45) translate(-10 -20)", wrench)
	return icon


def calculator():
	icon = Icon()
	body = icon.gradient("#f4f3e4", "#bdbfa8", (10, 5, 44, 53), 0.6, 1)
	lcd = icon.gradient("#c9d9a8", "#8fa476", (15, 10, 34, 13))
	key = icon.gradient("#fbfbf0", "#c9cab4", (15, 28, 34, 28))
	amber = icon.gradient("#f9d342", "#d0881a", (39, 47, 10, 8))
	icon.rect(10, 6, 44, 54, 6, "#5b5d4f")
	icon.rect(10, 5, 44, 53, 6, body, "#8a8c78", 0.8)
	icon.rect(15, 10, 34, 13, 2.5, lcd, "#6b7a56", 0.8)
	for x in (20, 26, 32, 38):
		icon.rect(x, 13, 3.4, 7, 0.8, "#3d4a30")
	for row in range(3):
		for column in range(3):
			x = 15 + column * 12
			y = 28 + row * 9.5
			icon.rect(x, y, 10, 7.4, 2, key, "#8f907c", 0.6)
	icon.rect(39, 47, 10, 8, 2, amber, "#a8700e", 0.6)
	return icon


def vitals():
	icon = Icon()
	frame = icon.gradient("#f1f0e2", "#b4b6a2", (5, 7, 54, 45), 0.5, 1)
	screen = icon.gradient("#1d2c3a", "#0f1b27", (10, 12, 44, 30))
	chip = icon.gradient("#6e7378", "#2a2e33", (45, 45, 14, 14))
	icon.rect(5, 8, 54, 46, 6, "#55574a")
	icon.rect(5, 7, 54, 45, 6, frame, "#85877a", 0.8)
	icon.rect(10, 12, 44, 30, 3, screen, "#6b6d5f", 1)
	icon.path("M12 29 L20 29 L24 21 L29 38 L34 17 L38 33 L41 29 L52 29", "none", YELLOW, 2.2)
	icon.rect(13, 36, 5, 4, 1, LEAF)
	icon.rect(20, 33, 5, 7, 1, LEAF)
	icon.rect(27, 35, 5, 5, 1, LEAF)
	icon.rect(24, 52, 16, 4, 1.5, "#b4b6a2", "#85877a", 0.6)
	icon.rect(18, 55, 28, 4, 2, frame, "#85877a", 0.6)
	icon.rect(45, 45, 14, 14, 2.5, chip, "#14171a", 0.8)
	icon.rect(49, 49, 6, 6, 1, "#a9adb2")
	for i in range(4):
		icon.rect(46.5 + i * 3.2, 43, 1.4, 2.5, 0.4, "#c9ccd0")
		icon.rect(46.5 + i * 3.2, 59, 1.4, 2.5, 0.4, "#c9ccd0")
	return icon


def network():
	icon = Icon()
	globe = icon.gradient("#6fb2ea", "#2a62a0", (37, 4, 24, 24), 0.4, 1)
	box = icon.gradient("#eceee8", "#9aa0a5", (10, 38, 46, 16))
	top = icon.gradient("#ffffff", "#c8ccd0", (10, 38, 46, 6))
	screen = icon.gradient("#7fb8ec", "#3a6fae", (7.5, 9.5, 16, 10.5))
	icon.path("M24 20 L41 20", "none", AMBER, 1.6, ' stroke-dasharray="2.5 2.5"')
	icon.path("M32 36 L32 30 L16 30 L16 25", "none", AMBER, 1.6, ' stroke-dasharray="2.5 2.5"')
	icon.path("M46 36 L50 28", "none", AMBER, 1.6, ' stroke-dasharray="2.5 2.5"')
	# the globe
	icon.circle(49, 16, 12, globe, "#1e4f86", 1)
	icon.path("M42 12 C45 8 49 10 50 13 C51 17 46 17 46 21 C43 21 41 16 42 12 Z", LEAF)
	icon.path("M52 19 C55 18 58 21 56 24 C53 25 51 22 52 19 Z", LEAF)
	# the screen
	icon.rect(6, 8, 19, 14, 2, "#6a6c60", "#4a4c42", 0.6)
	icon.rect(7.5, 9.5, 16, 10.5, 1, screen)
	icon.rect(12, 23, 7, 2.4, 0.8, "#8e9094")
	# the switch
	icon.rect(10, 38, 46, 16, 3, box, "#6a7076", 0.9)
	icon.rect(10, 38, 46, 6, 3, top)
	for i in range(5):
		icon.rect(15 + i * 8, 46, 5, 4.4, 1, "#2f3f55")
	icon.circle(52, 41, 1.2, LEAF)
	# the cable
	icon.path("M24 50 C24 58 14 55 10 60", "none", SKY, 2.8)
	icon.rect(6, 58, 8, 4.4, 1, "#d8dadc", "#6a7076", 0.6)
	return icon


def launcher():
	icon = Icon()
	glass = icon.gradient("#bfe1fb", "#3a86c8", (11.5, 11.5, 31, 31), 0.5, 1)
	rim = icon.gradient("#fbe27a", "#b27a12", (7, 7, 40, 40), 1, 1)
	handle = icon.gradient("#8a6a3c", "#4b3519", (38, 38, 18, 18), 1, 0)
	icon.path("M42 42 L57 57", "none", "#4b3519", 9)
	icon.path("M42 42 L56 56", "none", handle, 6.5)
	icon.path("M38 38 L45 45", "none", rim, 7.5)
	icon.circle(27, 27, 20, rim)
	icon.circle(27, 27, 15.5, glass, "#8a5a0e", 1)
	icon.path("M15 24 C16 17 22 13 29 13", "none", "#ffffff", 2.6, ' opacity="0.8"')
	icon.path("M22 31 L27 22 L32 31 L25 28 Z", AMBER)
	icon.circle(27, 29, 4.2, LEAF, "#3f6a1f", 0.8)
	icon.circle(8, 8, 2.6, YELLOW)
	icon.circle(57, 12, 1.8, YELLOW)
	return icon


def dock():
	icon = Icon()
	bar = icon.gradient("#8d949f", "#3c444f", (3, 38, 58, 20))
	top = icon.gradient("#c8ced6", "#6f7782", (3, 38, 58, 10))
	arrow = icon.gradient("#fbe27a", "#d08a14", (18, 4, 35, 30), 1, -1)
	icon.path("M3 48 L10 38 L54 38 L61 48 L61 55 C61 57 59 58 57 58 L7 58 C5 58 3 57 3 55 Z",
		bar, "#242a33", 1)
	icon.path("M3 48 L10 38 L54 38 L61 48 Z", top)
	icon.rect(13, 42, 8, 8, 1.6, SKY, "#1e4f86", 0.7)
	icon.rect(24, 42, 8, 8, 1.6, "#1c1f24", "#6d7279", 0.7)
	icon.path("M36 42 L40 50 L44 42 L41 44 Z", AMBER)
	icon.rect(46, 42, 6, 8, 1.2, CREAM, "#8a8c78", 0.7)
	icon.path("M18 34 C26 32 34 22 42 8 L37 7 L52 4 L53 19 L48 16 C40 30 30 38 18 34 Z", arrow,
		"#9a620c", 0.8)
	icon.circle(15, 26, 1.6, "#9fb0c2")
	icon.circle(21, 20, 1.2, "#9fb0c2")
	return icon


def player():
	icon = Icon()
	cabinet = icon.gradient("#4b4f55", "#1c1f22", (4, 6, 30, 52), 1, 1)
	gold = icon.gradient("#fbe27a", "#a8700e", (8, 27, 22, 22), 1, 1)
	cone = icon.gradient("#5a5d62", "#16181b", (9, 28, 20, 20), 1, 1)
	reel = icon.gradient("#f6f6f0", "#8c9298", (31, 7, 28, 28), 1, 1)
	icon.rect(4, 6, 30, 52, 5, cabinet, "#0f1113", 1)
	icon.circle(19, 17, 6.5, gold, "#6a470a", 0.8)
	icon.circle(19, 17, 3.6, "#2a2d31")
	icon.circle(19, 40, 12, gold, "#6a470a", 1)
	icon.circle(19, 40, 9, cone)
	icon.circle(19, 40, 3.6, "#9aa0a6", "#3a3d42", 0.8)
	icon.circle(45, 21, 15, "#2e3135", "#14161a", 1)
	icon.circle(45, 21, 12.5, reel, "#5a6067", 0.8)
	for i in range(5):
		a = math.radians(-90 + i * 72)
		icon.circle(45 + 7.2 * math.cos(a), 21 + 7.2 * math.sin(a), 2.7, "#23272c")
	icon.circle(45, 21, 2.2, "#23272c")
	icon.rect(36, 42, 24, 16, 2, "#23272c", "#0f1113", 0.8)
	for i in range(3):
		icon.rect(38.5 + i * 7, 45, 5, 10, 1, CREAM)
	return icon


def updates():
	icon = Icon()
	box = icon.gradient("#e6c08a", "#a8783c", (8, 26, 48, 34))
	lid = icon.gradient("#f2d7a8", "#c9985a", (8, 26, 48, 16))
	green = icon.gradient("#a5d96a", "#4f8a26", (21, 3, 22, 21))
	icon.path("M8 34 L32 42 L56 34 L56 52 L32 60 L8 52 Z", box, "#6e4a1e", 1)
	icon.path("M8 34 L32 26 L56 34 L32 42 Z", lid, "#6e4a1e", 1)
	icon.path("M26 30 L38 34 L38 41 L26 37 Z", "#f4eedc", None, 0, ' opacity="0.85"')
	icon.path("M25 20 L25 8 L21 8 L32 -1 L43 8 L39 8 L39 20 Z", green, "#356016", 1,
		' transform="translate(0 4)"')
	return icon


ICONS = {
	"settings": settings,
	"calculator": calculator,
	"vitals": vitals,
	"network": network,
	"launcher": launcher,
	"dock": dock,
	"player": player,
	"updates": updates,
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
