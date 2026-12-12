#!/usr/bin/env python3
"""Four low-poly night wallpapers, one for each desktop (workspace).

Faceted gradient backgrounds in the style of Ubuntu's stock images, each with
one simple faceted figure: crescent moon, lighthouse, comet, sailboat.
Needs Python 3 and Pillow.

    python3 make_workspace_wallpapers.py [output-folder]
"""

import math
import os
import random
import sys

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, "..", "assets", "wallpapers")
W, H = 2560, 1440
SS = 2


def hexcolor(value):
	value = value.lstrip("#")
	return tuple(int(value[i:i + 2], 16) for i in (0, 2, 4))


def mix(a, b, t):
	return tuple(a[i] + (b[i] - a[i]) * t for i in range(3))


def shade(color, factor):
	if factor >= 1:
		return mix(color, (255, 255, 255), factor - 1)
	return tuple(c * factor for c in color)


class Canvas:
	def __init__(self):
		self.image = Image.new("RGBA", (W * SS, H * SS), (0, 0, 0, 255))
		self.draw = ImageDraw.Draw(self.image, "RGBA")

	def poly(self, points, color, alpha=255):
		scaled = [(x * W * SS, y * H * SS) for x, y in points]
		fill = tuple(int(max(0, min(255, c))) for c in color) + (alpha,)
		self.draw.polygon(scaled, fill=fill, outline=fill)

	def save(self, name):
		final = self.image.convert("RGB").resize((W, H), Image.LANCZOS)
		final.save(os.path.join(OUT, name), quality=92)


def facet_background(canvas, corners, seed, columns=14, rows=8, jitter=0.35, top=0.0, bottom=1.0):
	"""Jittered grid of triangles over a four corner gradient (top-left, top-right,
	bottom-left, bottom-right), with a soft light from the lower right."""
	rng = random.Random(seed)
	tl, tr, bl, br = [hexcolor(c) for c in corners]
	points = []
	for row in range(rows + 1):
		line = []
		for column in range(columns + 1):
			x = column / columns
			y = row / rows
			if 0 < column < columns:
				x += (rng.random() - 0.5) * jitter / columns
			if 0 < row < rows:
				y += (rng.random() - 0.5) * jitter / rows
			line.append((x, y))
		points.append(line)

	def color_at(x, y):
		topColor = mix(tl, tr, x)
		bottomColor = mix(bl, br, x)
		base = mix(topColor, bottomColor, y)
		light = (x + y) / 2
		return shade(base, 0.9 + 0.25 * light)

	for row in range(rows):
		for column in range(columns):
			a = points[row][column]
			b = points[row][column + 1]
			c = points[row + 1][column]
			d = points[row + 1][column + 1]
			if rng.random() < 0.5:
				triangles = [(a, b, c), (b, d, c)]
			else:
				triangles = [(a, b, d), (a, d, c)]
			for triangle in triangles:
				cx = sum(p[0] for p in triangle) / 3
				cy = sum(p[1] for p in triangle) / 3
				canvas.poly(triangle, shade(color_at(cx, cy), 0.9 + rng.random() * 0.22))


def stars(canvas, seed, count=70, area=(0, 0, 1, 0.6)):
	rng = random.Random(seed)
	for _ in range(count):
		x = area[0] + rng.random() * (area[2] - area[0])
		y = area[1] + rng.random() * (area[3] - area[1])
		size = 0.0012 + rng.random() * 0.0022
		alpha = int(90 + rng.random() * 150)
		canvas.poly([(x, y - size * 1.6), (x + size, y), (x, y + size * 1.6), (x - size, y)],
			(255, 240, 210), alpha)


def sea(canvas, top, colors, seed):
	"""A faceted sea from y=top to the bottom edge."""
	rng = random.Random(seed)
	columns, rows = 16, 4
	near, far = hexcolor(colors[0]), hexcolor(colors[1])
	grid = []
	for row in range(rows + 1):
		line = []
		for column in range(columns + 1):
			x = column / columns
			y = top + (1 - top) * (row / rows) ** 1.3
			if 0 < column < columns:
				x += (rng.random() - 0.5) * 0.5 / columns
			if 0 < row < rows:
				y += (rng.random() - 0.5) * 0.02
			line.append((x, y))
		grid.append(line)
	for row in range(rows):
		for column in range(columns):
			a, b = grid[row][column], grid[row][column + 1]
			c, d = grid[row + 1][column], grid[row + 1][column + 1]
			t = (row + 0.5) / rows
			base = mix(far, near, t)
			canvas.poly((a, b, c), shade(base, 0.85 + rng.random() * 0.3))
			canvas.poly((b, d, c), shade(base, 0.85 + rng.random() * 0.3))


def ribbon(canvas, outer, inner, color, seed, light=(1.0, -1.0)):
	"""Fill the strip between two point lists with triangles, each lit a little differently."""
	rng = random.Random(seed)
	for i in range(len(outer) - 1):
		quad = [outer[i], outer[i + 1], inner[i + 1], inner[i]]
		canvas.poly([quad[0], quad[1], quad[3]], shade(color, 0.7 + rng.random() * 0.5))
		canvas.poly([quad[1], quad[2], quad[3]], shade(color, 0.7 + rng.random() * 0.5))


def crescent(canvas, cx, cy, radius, color, seed):
	"""A crescent: the outer edge is an arc through the left, the inner edge is the same arc
	pulled to the right, so the two meet at the horns."""
	aspect = W / H
	steps = 18
	outer, inner = [], []
	for i in range(steps + 1):
		t = i / steps
		angle = math.radians(-65) - t * math.radians(230)
		ox, oy = radius * math.cos(angle), radius * math.sin(angle)
		pull = radius * 0.7 * math.sin(math.pi * t) ** 0.7
		outer.append((cx + ox / aspect, cy + oy))
		inner.append((cx + (ox + pull) / aspect, cy + oy))
	ribbon(canvas, outer, inner, color, seed)


def lighthouse(canvas, x0, ground, height, seed):
	rng = random.Random(seed)
	aspect = W / H
	u = height

	def pt(dx, dy):
		return (x0 + dx * u / aspect, ground + dy * u)

	# rock
	rock = [(-0.6, 0.04), (-0.4, -0.06), (-0.2, -0.16), (0.1, -0.2), (0.35, -0.1), (0.5, -0.03),
		(0.66, 0.04)]
	apex = (0.0, 0.04)
	for i in range(len(rock) - 1):
		canvas.poly([pt(*rock[i]), pt(*rock[i + 1]), pt(*apex)],
			shade(hexcolor("#2a2e3d"), 0.7 + rng.random() * 0.6))
	# tower, three vertical facets with two bands
	bottom_half, top_half = 0.16, 0.10
	bands = [(-0.12, -0.34, "#e9e4d8"), (-0.34, -0.56, "#b83b3b"),
		(-0.56, -0.78, "#e9e4d8"), (-0.78, -0.96, "#b83b3b")]
	for y_from, y_to, color in bands:
		def half(y):
			return bottom_half + (top_half - bottom_half) * (-y - 0.12) / 0.84
		xs_a = [-half(y_from), -half(y_from) / 3, half(y_from) / 3, half(y_from)]
		xs_b = [-half(y_to), -half(y_to) / 3, half(y_to) / 3, half(y_to)]
		for k, factor in enumerate((0.7, 1.0, 0.78)):
			canvas.poly([pt(xs_a[k], y_from), pt(xs_a[k + 1], y_from),
				pt(xs_b[k + 1], y_to), pt(xs_b[k], y_to)], shade(hexcolor(color), factor))
	# gallery, lantern, roof
	canvas.poly([pt(-0.14, -0.96), pt(0.14, -0.96), pt(0.14, -1.0), pt(-0.14, -1.0)],
		hexcolor("#2d3142"))
	canvas.poly([pt(-0.08, -1.0), pt(0.0, -1.0), pt(0.0, -1.12), pt(-0.08, -1.12)],
		hexcolor("#ffd166"))
	canvas.poly([pt(0.0, -1.0), pt(0.08, -1.0), pt(0.08, -1.12), pt(0.0, -1.12)],
		hexcolor("#ffe9a8"))
	canvas.poly([pt(-0.11, -1.12), pt(0.0, -1.12), pt(0.0, -1.24)], hexcolor("#3a3f55"))
	canvas.poly([pt(0.0, -1.12), pt(0.11, -1.12), pt(0.0, -1.24)], hexcolor("#23273a"))
	# the beams
	lamp = pt(0, -1.06)
	for sign in (-1, 1):
		canvas.poly([lamp, (lamp[0] + sign * 0.3, lamp[1] - 0.1 * 1.0),
			(lamp[0] + sign * 0.3, lamp[1] + 0.12)], (255, 226, 150), 30)
		canvas.poly([lamp, (lamp[0] + sign * 0.2, lamp[1] - 0.04),
			(lamp[0] + sign * 0.2, lamp[1] + 0.05)], (255, 236, 180), 34)


def comet(canvas, x, y, radius, color, seed):
	rng = random.Random(seed)
	aspect = W / H
	angle = math.radians(-148)
	head = [(x + radius * math.cos(a) / aspect, y + radius * math.sin(a))
		for a in [math.radians(k * 60 + 15) for k in range(6)]]
	centre = (x, y)
	for i in range(6):
		canvas.poly([head[i], head[(i + 1) % 6], centre], shade(hexcolor(color), 0.8 + rng.random() * 0.6))
	# tail: three fanned ribbons that taper away
	for spread, length, tint in ((-0.5, 0.7, 0.9), (0.0, 1.0, 1.15), (0.5, 0.6, 0.8)):
		outer, inner = [], []
		steps = 8
		for i in range(steps + 1):
			t = i / steps
			a = angle + spread * t * 0.25
			dist = radius * (0.8 + length * 6 * t)
			width = radius * 1.0 * (1 - t) ** 1.0
			px, py = x + dist * math.cos(a) / aspect, y + dist * math.sin(a)
			nx, ny = -math.sin(a), math.cos(a)
			outer.append((px + nx * width / aspect, py + ny * width))
			inner.append((px - nx * width / aspect, py - ny * width))
		ribbon(canvas, outer, inner, shade(hexcolor(color), tint * 0.8), seed + int(spread * 100))


def sailboat(canvas, x0, y0, size, seed):
	rng = random.Random(seed)
	aspect = W / H

	def pt(dx, dy):
		return (x0 + dx * size / aspect, y0 + dy * size)

	hull = [(-0.55, -0.05), (0.6, -0.05), (0.4, 0.1), (-0.35, 0.1)]
	canvas.poly([pt(*hull[0]), pt(*hull[1]), pt(0.0, 0.1)], hexcolor("#3b2f3f"))
	canvas.poly([pt(*hull[0]), pt(0.0, 0.1), pt(*hull[3])], hexcolor("#2a212e"))
	canvas.poly([pt(*hull[1]), pt(*hull[2]), pt(0.0, 0.1)], hexcolor("#4b3b4d"))
	canvas.poly([pt(-0.02, -0.08), pt(0.01, -0.08), pt(0.01, -1.15), pt(-0.02, -1.15)],
		hexcolor("#d8cbb5"))
	canvas.poly([pt(0.03, -1.1), pt(0.03, -0.12), pt(0.5, -0.12)], hexcolor("#f4ead2"))
	canvas.poly([pt(0.03, -1.1), pt(0.03, -0.12), pt(0.2, -0.12)], hexcolor("#d9ccb0"))
	canvas.poly([pt(-0.05, -1.0), pt(-0.05, -0.12), pt(-0.5, -0.12)], hexcolor("#c7b99c"))
	canvas.poly([pt(-0.05, -1.0), pt(-0.05, -0.12), pt(-0.22, -0.12)], hexcolor("#a89a80"))


def make(name, corners, seed, scene):
	canvas = Canvas()
	facet_background(canvas, corners, seed)
	scene(canvas)
	canvas.save(name)
	print("wrote", name)


def scene_moon(canvas):
	stars(canvas, 1, 60)
	crescent(canvas, 0.55, 0.48, 0.3, hexcolor("#f2c14e"), 11)


def scene_lighthouse(canvas):
	stars(canvas, 2, 50, (0, 0, 1, 0.45))
	sea(canvas, 0.74, ("#0c2a3a", "#1d5a6e"), 21)
	lighthouse(canvas, 0.5, 0.80, 0.52, 22)


def scene_comet(canvas):
	stars(canvas, 3, 90)
	comet(canvas, 0.7, 0.4, 0.07, "#ffd9a0", 31)


def scene_boat(canvas):
	stars(canvas, 4, 45, (0, 0, 1, 0.4))
	crescent(canvas, 0.78, 0.2, 0.1, hexcolor("#f6e0a4"), 41)
	sea(canvas, 0.62, ("#1c1230", "#5a2a5c"), 42)
	sailboat(canvas, 0.45, 0.67, 0.34, 43)


if __name__ == "__main__":
	os.makedirs(OUT, exist_ok=True)
	make("Nocturne Desktop 1 - Moon.png", ("#1b1646", "#3d2470", "#2a1252", "#7a2f6b"), 1, scene_moon)
	make("Nocturne Desktop 2 - Lighthouse.png", ("#071a2e", "#0f3a52", "#0b2a3f", "#1f6a78"), 2,
		scene_lighthouse)
	make("Nocturne Desktop 3 - Comet.png", ("#2b0f2a", "#5a1d3a", "#40142e", "#9a3b3a"), 3, scene_comet)
	make("Nocturne Desktop 4 - Sailboat.png", ("#0e1b2e", "#2a2d63", "#1c2250", "#a24b5c"), 4, scene_boat)
