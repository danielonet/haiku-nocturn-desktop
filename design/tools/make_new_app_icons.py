#!/usr/bin/env python3
"""The icons of Nocturne Files, Nocturne Network and Nocturne Dock, drawn after the pictures
the design owner supplied: a cream page in an amber folder on a dark plate, a router with a blue
globe, and a dark tray with a window, a folder and a leaf in it.

The pictures are raster art, so the icons are redrawn here as vector shapes on the 64 by 64 grid
of Haiku's icons, with gradients for the volume, and written with hvif_writer.py. The HVIF
bytes go to design/icons/apps (next to the SVG for looking at), and make_app_icons.py puts them
into the programs' .rdef files.

    python3 design/tools/make_new_app_icons.py

Writes files.hvif, network.hvif, dock.hvif (and .svg) in design/icons/apps and a contact sheet,
new-icons-preview.png, in the same folder (Pillow needed for the sheet only). Needs Python 3.
"""

import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import make_icons  # noqa: E402
from hvif_writer import (Art, Path, ellipse, polygon, render, rounded_polygon,  # noqa: E402
	rounded_rect, thick_line)

OUT = os.path.join(os.path.dirname(os.path.dirname(HERE)), "design", "icons", "apps")


# -- helpers
def mapped(path, function):
	"""The same outline with every point (and control point) moved by "function"."""
	moved = Path()
	for point, before, after in path.anchors:
		moved.anchors.append((function(point), function(before), function(after)))
	return moved


def bilinear(a, b, c, d):
	"""A map from (u, v) in the unit square to the quad a (0,0), b (1,0), c (1,1), d (0,1)."""
	def at(u, v):
		top = (a[0] + (b[0] - a[0]) * u, a[1] + (b[1] - a[1]) * u)
		bottom = (d[0] + (c[0] - d[0]) * u, d[1] + (c[1] - d[1]) * u)
		return (top[0] + (bottom[0] - top[0]) * v, top[1] + (bottom[1] - top[1]) * v)
	return at


def quad(at, u0, v0, u1, v1):
	return polygon([at(u0, v0), at(u1, v0), at(u1, v1), at(u0, v1)])


def shadow(art, cx, cy, rx, ry):
	art.fill(ellipse(cx, cy, rx, ry), art.solid("#000000", 0.16))
	art.fill(ellipse(cx, cy, rx * 0.75, ry * 0.7), art.solid("#000000", 0.18))


# -- the file manager
def files():
	art = Art()
	centre = (32.0, 34.0)
	angle = math.radians(-8)

	def turn(point):
		x, y = point[0] - centre[0], point[1] - centre[1]
		return (centre[0] + x * math.cos(angle) - y * math.sin(angle),
			centre[1] + x * math.sin(angle) + y * math.cos(angle))

	def fill(path, style):
		art.fill(mapped(path, turn), style)

	def gradient(start, end, stops):
		return art.gradient(turn(start), turn(end), stops)

	# the dark plate, seen along its left edge
	fill(rounded_rect(7, 9, 45, 51, 3.2),
		gradient((7, 9), (7, 60), [(0, "#343c4a"), (1, "#171b24")]))
	# the folder behind the page
	fill(rounded_polygon([(10, 22), (11.5, 11), (24, 9), (26.5, 12.5), (50, 11), (51, 22)],
		[1.5, 2.2, 1.5, 1.5, 3, 0]),
		gradient((10, 9), (10, 22), [(0, "#ffd95e"), (1, "#e3a41c")]))
	# the cream page with its curled corner
	fill(rounded_polygon([(11, 18), (40, 16), (52, 26.5), (52, 57), (11, 57)],
		[1.5, 0, 0, 3, 2.5]),
		gradient((11, 16), (52, 57), [(0, "#fffdf2"), (1, "#dcd6bc")]))
	fill(polygon([(40, 16), (52, 26.5), (42, 26)]),
		gradient((40, 16), (50, 27), [(0, "#fbf8e8"), (1, "#b9b398")]))
	fill(thick_line([(40, 16.4), (41.6, 26), (51.6, 26.6)], 0.7), art.solid("#000000", 0.22))
	# the lip of the folder in front of the page
	fill(rounded_polygon([(9, 19.5), (10.5, 12.5), (24, 10.5), (26.8, 14), (38, 13), (38, 19.5)],
		[1.5, 2.2, 1.5, 1.5, 0, 0]),
		gradient((9, 10), (9, 20), [(0, "#ffdb62"), (1, "#eeb226")]))
	fill(thick_line([(11, 13), (24, 11.2)], 0.9), art.solid("#ffffff", 0.45))
	# the lines of the page
	fill(rounded_rect(17, 22.5, 9, 2.4, 1.2), art.solid("#3a86c8"))
	fill(rounded_rect(28, 22.5, 10, 2.4, 1.2), art.solid("#2c3748"))
	for y, width in ((28.5, 28), (32.5, 28), (36.5, 19)):
		fill(rounded_rect(16, y, width, 2, 1), art.solid("#d2ccb2"))
	# the picture
	fill(rounded_rect(18, 40.5, 12, 9, 1.6),
		gradient((18, 40), (30, 50), [(0, "#a7d46a"), (1, "#5ea23a")]))
	fill(ellipse(26.8, 46.8, 3.0, 3.0), art.solid("#f2b232", 0.95))
	# more lines, a small folder
	for y, width in ((44, 16), (48, 16), (52, 11)):
		fill(rounded_rect(33, y, width, 2, 1), art.solid("#9aa1ae"))
	fill(rounded_polygon([(15, 52), (18.5, 52), (19.5, 53.2), (22, 53.2), (22, 57), (15, 57)],
		[0.6, 0.6, 0.4, 0.6, 0.8, 0.8]), art.solid("#f2b82a"))
	return art


# -- the router and the globe
def network():
	art = Art()
	shadow(art, 32, 52.5, 24, 3)

	top = bilinear((5, 33), (39, 46), (57, 32), (30, 18))
	front = bilinear((5, 33), (39, 46), (37, 55), (6, 41))
	right = bilinear((39, 46), (57, 32), (57, 40), (37, 55))

	# the lid
	art.fill(polygon([top(0, 0), top(1, 0), top(1, 1), top(0, 1)]),
		art.gradient((5, 33), (57, 32), [(0, "#4a4e57"), (1, "#25272d")]))
	art.fill(quad(top, 0.13, 0.2, 0.85, 0.88), art.solid("#101114", 0.55))
	art.fill(quad(top, 0.15, 0.23, 0.83, 0.85),
		art.gradient((14, 24), (46, 40), [(0, "#555963"), (1, "#383b43")]))
	# the cable behind the box
	art.fill(thick_line([(22, 21.5), (15, 21), (9.5, 24), (6.5, 29.5), (8, 34)], 2.6),
		art.gradient((6, 21), (22, 34), [(0, "#2f6fc4"), (1, "#5aa0ec")]))
	art.fill(rounded_polygon([(22, 19), (26.5, 20.2), (26, 23.8), (21.5, 24)], 0.8),
		art.solid("#2b66b8"))
	art.fill(thick_line([(22.6, 20.6), (26, 21.4)], 0.8), art.solid("#8fc0f4", 0.8))

	# the globe, on the lid
	cx, cy, radius = 44.5, 22.5, 14
	art.fill(ellipse(cx, cy, radius + 0.7, radius + 0.7), art.solid("#bfe8ff", 0.4))
	art.fill(ellipse(cx, cy, radius, radius),
		art.gradient((cx - radius, cy - radius), (cx + radius, cy + radius),
			[(0, "#7cc4f4"), (0.5, "#2f7fd0"), (1, "#123f86")]))
	# the continents, as flat shapes inside the sphere
	land = [
		[(-9, -7), (-4, -9.5), (0, -7.5), (-1, -3), (-5, -1), (-8, -3.5)],
		[(-3, 1), (2, 0), (4, 4), (2.5, 9), (-0.5, 11), (-3, 6)],
		[(4.5, -8), (9.5, -5), (11, 0), (8, 2), (5, -2), (3.5, -5)],
		[(6, 5), (10, 4), (9, 8), (6, 9)],
	]
	for shape in land:
		art.fill(rounded_polygon([(cx + x, cy + y) for x, y in shape], 1.6),
			art.solid("#a9e3ff", 0.78))
	art.fill(ellipse(cx - 5, cy - 7, 6, 3.2), art.solid("#ffffff", 0.22))
	art.fill([ellipse(cx, cy, radius, radius),
		_reverse(ellipse(cx, cy, radius - 0.8, radius - 0.8))], art.solid("#d6f1ff", 0.5))

	# the right side with its slots, the front with its ports
	art.fill(polygon([right(0, 0), right(1, 0), right(1, 1), right(0, 1)]),
		art.gradient((39, 46), (57, 32), [(0, "#2b2d33"), (1, "#14161a")]))
	for k in range(4):
		u = 0.13 + k * 0.1
		art.fill(thick_line([right(u, 0.3), right(u, 0.78)], 1.1), art.solid("#08090b", 0.9))
		art.fill(thick_line([right(u + 0.045, 0.3), right(u + 0.045, 0.78)], 0.5),
			art.solid("#6a6e78", 0.5))
	art.fill(polygon([front(0, 0), front(1, 0), front(1, 1), front(0, 1)]),
		art.gradient((5, 33), (6, 55), [(0, "#33363d"), (1, "#17181c")]))
	art.fill(thick_line([front(0, 0.015), front(1, 0.015)], 0.8), art.solid("#8d919a", 0.55))
	for u in (0.07, 0.2, 0.33, 0.67):
		art.fill(quad(front, u, 0.36, u + 0.1, 0.9), art.solid("#a4a8b0"))
		art.fill(quad(front, u + 0.012, 0.48, u + 0.088, 0.86), art.solid("#0d0e11"))
		art.fill(quad(front, u + 0.025, 0.7, u + 0.075, 0.82), art.solid("#c0903a", 0.7))
		for k, light in enumerate(("#f2a834", "#52d466")):
			spot = front(u + 0.02 + 0.045 * k, 0.2)
			art.fill(ellipse(spot[0], spot[1], 0.85, 0.85), art.solid(light))
	for v, light in ((0.45, "#f2a834"), (0.75, "#52d466")):
		spot = front(0.53, v)
		art.fill(ellipse(spot[0], spot[1], 0.8, 0.8), art.solid(light))
	return art


def _reverse(path):
	flipped = Path()
	for point, before, after in reversed(path.anchors):
		flipped.anchors.append((point, after, before))
	return flipped


# -- the dock: a tray
def dock():
	art = Art()
	shadow(art, 33, 55.5, 27, 3.2)

	left, back, right, front = (5, 34), (47, 19.5), (59, 29), (19, 48)
	depth = 4.2

	def lower(point):
		return (point[0], point[1] + depth)

	top = bilinear(left, back, right, front)

	# the sides of the slab
	art.fill(polygon([left, front, lower(front), lower(left)]),
		art.gradient((5, 34), (19, 52), [(0, "#2a2d34"), (1, "#14161a")]))
	art.fill(polygon([front, right, lower(right), lower(front)]),
		art.gradient((19, 48), (59, 33), [(0, "#1e2025"), (1, "#0f1013")]))
	art.fill(thick_line([front, right], 0.8), art.solid("#6c707a", 0.7))
	art.fill(thick_line([left, front], 0.8), art.solid("#8a8e98", 0.55))
	# the top and its sunken floor
	art.fill(polygon([left, back, right, front]),
		art.gradient((5, 34), (59, 29), [(0, "#4b4f58"), (1, "#2a2d34")]))
	art.fill(quad(top, 0.07, 0.1, 0.93, 0.9), art.solid("#101215", 0.7))
	art.fill(quad(top, 0.09, 0.13, 0.91, 0.88),
		art.gradient((10, 30), (52, 40), [(0, "#252830"), (1, "#1a1c21")]))
	# the yellow wall at the back, with its raised tab
	def edge(s):
		return (left[0] + (back[0] - left[0]) * s, left[1] + (back[1] - left[1]) * s)

	heights = [(0.0, 3.0), (0.1, 10.5), (0.47, 10.5), (0.55, 4.3), (1.0, 4.3)]
	wall = [edge(s) for s, _ in heights]
	crest = [(edge(s)[0], edge(s)[1] - h) for s, h in heights]
	art.fill(rounded_polygon(crest + wall[::-1], [2.2, 1.6, 1.4, 1.2, 0.8, 0, 0, 0, 0, 0]),
		art.gradient((5, 20), (5, 36), [(0, "#ffe867"), (1, "#e8b21c")]))
	art.fill(thick_line([crest[1], crest[2]], 0.9), art.solid("#ffffff", 0.45))

	# a window
	def item(origin, size):
		axis_u = (0.95 * size, -0.33 * size)
		axis_v = (0.55 * size, 0.62 * size)
		return bilinear(origin, (origin[0] + axis_u[0], origin[1] + axis_u[1]),
			(origin[0] + axis_u[0] + axis_v[0], origin[1] + axis_u[1] + axis_v[1]),
			(origin[0] + axis_v[0], origin[1] + axis_v[1]))

	window = item((11.2, 36.4), 11)
	art.fill(polygon([window(0, 0.04), window(1.04, 0.04), window(1.04, 1.1), window(0, 1.1)]),
		art.solid("#000000", 0.35))
	art.fill(polygon([window(0, -0.02), window(1.02, -0.02), window(1.02, 1.0), window(0, 1.0)]),
		art.gradient((15, 33), (28, 44), [(0, "#6f879f"), (1, "#3d5066")]))
	art.fill(quad(window, 0.1, 0.28, 0.9, 0.88), art.solid("#f1e9d0"))
	for k in range(2):
		spot = window(0.13 + 0.12 * k, 0.12)
		art.fill(ellipse(spot[0], spot[1], 0.7, 0.7), art.solid("#eac26a"))

	# a folder
	folder = item((24.2, 31.4), 11.5)
	art.fill(polygon([folder(0, 0.05), folder(0.4, 0.05), folder(0.48, 0.0), folder(1, 0.0),
		folder(1, 0.95), folder(0, 0.95)]), art.solid("#d98a1c"))
	art.fill(quad(folder, 0.08, 0.1, 0.9, 0.55), art.solid("#f3ead0"))
	art.fill(polygon([folder(0, 0.42), folder(1, 0.38), folder(1, 1.0), folder(0, 1.0)]),
		art.gradient((27, 30), (39, 40), [(0, "#ffc650"), (1, "#eb9f26")]))
	art.fill(thick_line([folder(0.02, 0.44), folder(0.98, 0.4)], 0.8), art.solid("#fff0b0", 0.7))

	# a leaf
	points = []
	length, width = 14.0, 6.2
	for k in range(0, 13):
		t = k / 12.0
		points.append((t * length, -width * math.sin(math.pi * t) ** 0.85 * (1 - 0.25 * t)))
	for k in range(12, -1, -1):
		t = k / 12.0
		points.append((t * length, width * 0.95 * math.sin(math.pi * t) ** 0.85 * (1 - 0.25 * t)))
	spin = math.radians(-38)

	def lay(point):
		x, y = point
		return (40.5 + x * math.cos(spin) - y * math.sin(spin) * 0.8,
			33.2 + x * math.sin(spin) * 0.8 + y * math.cos(spin) * 0.8)

	art.fill(mapped(polygon(points), lay),
		art.gradient((41, 22), (54, 34), [(0, "#7cc43c"), (1, "#2f8a2a")]))
	art.fill(thick_line([lay((1, 0)), lay((11.5, 0))], 0.9), art.solid("#d6f0b0", 0.7))
	art.fill(thick_line([lay((-2.5, 0.4)), lay((1, 0))], 1.0), art.solid("#3c8f2a"))
	return art


ICONS = {"files": files, "network": network, "dock": dock}


def main():
	sheet = []
	for name, make in ICONS.items():
		art = make()
		data = art.hvif()
		make_icons.parse_hvif(data)  # raises when the bytes are not a valid icon
		with open(os.path.join(OUT, name + ".hvif"), "wb") as handle:
			handle.write(data)
		with open(os.path.join(OUT, name + ".svg"), "w") as handle:
			handle.write(art.svg())
		print("%-10s %5d bytes" % (name, len(data)))
		sheet.append(art)
	try:
		from PIL import Image
	except ImportError:
		return
	width = 3 * 288
	picture = Image.new("RGBA", (width, 288 + 80), (46, 48, 54, 255))
	for i, art in enumerate(sheet):
		picture.alpha_composite(render(art, 256), (i * 288 + 16, 16))
		for k, size in enumerate((64, 32, 16)):
			picture.alpha_composite(render(art, size), (i * 288 + 16 + k * 90, 288 + 4))
	picture.save(os.path.join(OUT, "new-icons-preview.png"))


if __name__ == "__main__":
	main()
