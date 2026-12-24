#!/usr/bin/env python3
"""Draw an icon in Python and write it as HVIF, Haiku's vector icon format.

The icons of Nocturne's apps were drawn as SVG and exported by hand in Icon-O-Matic. A set of
file icons is too many for that, so this module writes the HVIF bytes itself. It knows what the
icons need: filled shapes made of straight lines and cubic curves, solid colors with alpha and
linear gradients. Coordinates are on the 64 by 64 grid of Haiku's icons.

    art = Art()
    top = art.gradient((0, 0), (0, 64), [(0, "#ffd75e"), (1, "#e0a010")])
    art.fill(rounded_rect(4, 22, 56, 32, 4), top)
    open("folder.hvif", "wb").write(art.hvif())
    open("folder.svg", "w").write(art.svg())

The bytes are checked by reading them back with make_icons.parse_hvif (see make_file_icons.py).
Needs Python 3.
"""

import math
import struct

KAPPA = 0.5522847498


def color(value, alpha=1.0):
	"""'#rrggbb' or (r, g, b) to (r, g, b, a) with 0 to 255 each."""
	if isinstance(value, str):
		value = value.lstrip("#")
		red, green, blue = int(value[0:2], 16), int(value[2:4], 16), int(value[4:6], 16)
	else:
		red, green, blue = value[:3]
	return (red, green, blue, int(round(alpha * 255)))


class Path:
	"""One closed outline: a list of anchors (point, control in, control out)."""

	def __init__(self):
		self.anchors = []
		self.closed = True

	def anchor(self, point, before=None, after=None):
		self.anchors.append((point, before or point, after or point))
		return self


def polygon(points):
	path = Path()
	for point in points:
		path.anchor(point)
	return path


def rounded_polygon(points, radius):
	"""A polygon with its corners rounded. radius is one number or one per point."""
	count = len(points)
	radii = radius if isinstance(radius, (list, tuple)) else [radius] * count
	path = Path()
	for i in range(count):
		here = points[i]
		before = points[(i - 1) % count]
		after = points[(i + 1) % count]
		r = radii[i]
		if r <= 0:
			path.anchor(here)
			continue

		def toward(target):
			length = math.hypot(target[0] - here[0], target[1] - here[1])
			amount = min(r, length / 2.0) / length
			return (here[0] + (target[0] - here[0]) * amount,
				here[1] + (target[1] - here[1]) * amount)

		start = toward(before)
		end = toward(after)
		# the curve leaves "start" toward the corner and arrives at "end" from it
		path.anchor(start, None, (start[0] + (here[0] - start[0]) * KAPPA,
			start[1] + (here[1] - start[1]) * KAPPA))
		path.anchor(end, (end[0] + (here[0] - end[0]) * KAPPA,
			end[1] + (here[1] - end[1]) * KAPPA), None)
	return path


def rounded_rect(x, y, width, height, radius):
	return rounded_polygon([(x, y), (x + width, y), (x + width, y + height), (x, y + height)],
		radius)


def ellipse(cx, cy, rx, ry):
	path = Path()
	for i in range(4):
		angle = math.radians(i * 90)
		point = (cx + rx * math.cos(angle), cy + ry * math.sin(angle))
		tangent = (-rx * math.sin(angle) * KAPPA, ry * math.cos(angle) * KAPPA)
		path.anchor(point, (point[0] - tangent[0], point[1] - tangent[1]),
			(point[0] + tangent[0], point[1] + tangent[1]))
	return path


def thick_line(points, width):
	"""An open line of the given width as a polygon, with mitered joins and flat ends."""
	half = width / 2.0
	left = []
	right = []
	count = len(points)
	for i in range(count):
		if i == 0:
			dx, dy = points[1][0] - points[0][0], points[1][1] - points[0][1]
			length = math.hypot(dx, dy)
			nx, ny = -dy / length, dx / length
			scale = 1.0
		elif i == count - 1:
			dx, dy = points[i][0] - points[i - 1][0], points[i][1] - points[i - 1][1]
			length = math.hypot(dx, dy)
			nx, ny = -dy / length, dx / length
			scale = 1.0
		else:
			ax, ay = points[i][0] - points[i - 1][0], points[i][1] - points[i - 1][1]
			bx, by = points[i + 1][0] - points[i][0], points[i + 1][1] - points[i][1]
			la, lb = math.hypot(ax, ay), math.hypot(bx, by)
			n1 = (-ay / la, ax / la)
			n2 = (-by / lb, bx / lb)
			nx, ny = n1[0] + n2[0], n1[1] + n2[1]
			length = math.hypot(nx, ny)
			nx, ny = nx / length, ny / length
			scale = 1.0 / max(0.3, nx * n1[0] + ny * n1[1])
		left.append((points[i][0] + nx * half * scale, points[i][1] + ny * half * scale))
		right.append((points[i][0] - nx * half * scale, points[i][1] - ny * half * scale))
	return polygon(left + right[::-1])


def gear_points(cx, cy, outer, inner, teeth, turn=0.0):
	points = []
	for i in range(teeth):
		base = turn + i * 360.0 / teeth
		for delta, radius in ((-0.30, inner), (-0.17, outer), (0.17, outer), (0.30, inner)):
			angle = math.radians(base + delta * 360.0 / teeth)
			points.append((cx + radius * math.cos(angle), cy + radius * math.sin(angle)))
	return points


def reversed_path(path):
	"""The same outline run the other way, which makes it a hole when it is in the same shape."""
	flipped = Path()
	for point, before, after in reversed(path.anchors):
		flipped.anchors.append((point, after, before))
	return flipped


# -- the bytes

def _coord(value):
	if abs(value - round(value)) < 1e-6 and -32 <= round(value) <= 95:
		return bytes([int(round(value)) + 32])
	number = int(round((value + 128.0) * 102.0))
	if not 0 <= number < 32768:
		raise ValueError("coordinate %s is outside what HVIF can hold" % value)
	return bytes([0x80 | (number >> 8), number & 0xFF])


def _float24(value):
	if value == 0:
		return b"\x00\x00\x00"
	bits = struct.unpack("<I", struct.pack("<f", value))[0]
	sign = bits >> 31
	exponent = ((bits >> 23) & 0xFF) - 127 + 32
	if not 0 <= exponent < 64:
		raise ValueError("number %s does not fit a float24" % value)
	mantissa = (bits & 0x7FFFFF) >> 6
	packed = (sign << 23) | (exponent << 17) | mantissa
	return bytes([(packed >> 16) & 0xFF, (packed >> 8) & 0xFF, packed & 0xFF])


class Art:
	def __init__(self):
		self.styles = []	# ("solid", rgba) or ("linear", (x0, y0), (x1, y1), stops)
		self.paths = []
		self.shapes = []	# (style index, [path indices])

	def solid(self, value, alpha=1.0):
		style = ("solid", color(value, alpha))
		return self._style(style)

	def gradient(self, start, end, stops):
		"""A linear gradient from point "start" to point "end"; stops are (offset, color) or
		(offset, color, alpha)."""
		listed = []
		for stop in stops:
			alpha = stop[2] if len(stop) > 2 else 1.0
			listed.append((stop[0], color(stop[1], alpha)))
		return self._style(("linear", start, end, tuple(listed)))

	def _style(self, style):
		if style not in self.styles:
			self.styles.append(style)
		return self.styles.index(style)

	def fill(self, outline, style):
		"""Fills one outline or a list of them (the ones that run the other way are holes)."""
		outlines = outline if isinstance(outline, (list, tuple)) else [outline]
		indices = []
		for item in outlines:
			self.paths.append(item)
			indices.append(len(self.paths) - 1)
		self.shapes.append((style, indices))

	def hvif(self):
		data = bytearray(b"ncif")
		data.append(len(self.styles))
		for style in self.styles:
			if style[0] == "solid":
				red, green, blue, alpha = style[1]
				if alpha == 255:
					data += bytes([3, red, green, blue])
				else:
					data += bytes([1, red, green, blue, alpha])
			else:
				_, start, end, stops = style
				opaque = all(stop[1][3] == 255 for stop in stops)
				data += bytes([2, 0, 2 | (4 if opaque else 0), len(stops)])
				dx, dy = end[0] - start[0], end[1] - start[1]
				scale = 1.0 / 128.0
				matrix = [dx * scale, dy * scale, -dy * scale, dx * scale,
					(start[0] + end[0]) / 2.0, (start[1] + end[1]) / 2.0]
				for number in matrix:
					data += _float24(number)
				for offset, (red, green, blue, alpha) in stops:
					data.append(int(round(offset * 255)))
					data += bytes([red, green, blue]) if opaque else bytes([red, green, blue, alpha])
		data.append(len(self.paths))
		for path in self.paths:
			data += bytes([2 if path.closed else 0, len(path.anchors)])
			for point, before, after in path.anchors:
				for pair in (point, before, after):
					data += _coord(pair[0]) + _coord(pair[1])
		data.append(len(self.shapes))
		for style, indices in self.shapes:
			data += bytes([10, style, len(indices)]) + bytes(indices) + b"\x00"
		return bytes(data)

	def svg(self, size=64):
		"""The same picture as SVG, for looking at it and for the files kept in the repository."""
		defs = []
		body = []
		for number, style in enumerate(self.styles):
			if style[0] == "linear":
				_, start, end, stops = style
				items = "".join('<stop offset="%s" stop-color="#%02x%02x%02x"%s/>' % (
					("%.3f" % offset).rstrip("0").rstrip("."), red, green, blue,
					"" if alpha == 255 else ' stop-opacity="%.3f"' % (alpha / 255.0))
					for offset, (red, green, blue, alpha) in stops)
				defs.append('<linearGradient id="s%d" gradientUnits="userSpaceOnUse" x1="%.2f" '
					'y1="%.2f" x2="%.2f" y2="%.2f">%s</linearGradient>'
					% (number, start[0], start[1], end[0], end[1], items))
		for style, indices in self.shapes:
			data = ""
			for index in indices:
				path = self.paths[index]
				for i, (point, _, _) in enumerate(path.anchors):
					if i == 0:
						data += "M%.2f %.2f" % point
						continue
					previous = path.anchors[i - 1]
					data += "C%.2f %.2f %.2f %.2f %.2f %.2f" % (previous[2] + path.anchors[i][1]
						+ point)
				first = path.anchors[0]
				last = path.anchors[-1]
				data += "C%.2f %.2f %.2f %.2f %.2f %.2f Z" % (last[2] + first[1] + first[0])
			chosen = self.styles[style]
			if chosen[0] == "solid":
				red, green, blue, alpha = chosen[1]
				paint = '#%02x%02x%02x' % (red, green, blue)
				extra = "" if alpha == 255 else ' fill-opacity="%.3f"' % (alpha / 255.0)
			else:
				paint = "url(#s%d)" % style
				extra = ""
			body.append('<path d="%s" fill="%s"%s/>' % (data, paint, extra))
		return ('<?xml version="1.0" encoding="UTF-8"?>\n<svg xmlns="http://www.w3.org/2000/svg" '
			'width="%d" height="%d" viewBox="0 0 64 64"><defs>%s</defs>%s</svg>\n'
			% (size, size, "".join(defs), "".join(body)))


def _flatten(path, steps=14):
	"""The outline as a list of points, curves cut into short lines."""
	points = []
	anchors = path.anchors
	for i in range(len(anchors)):
		a = anchors[i]
		b = anchors[(i + 1) % len(anchors)]
		p0, c1, c2, p3 = a[0], a[2], b[1], b[0]
		if c1 == p0 and c2 == p3:
			points.append(p0)
			continue
		for step in range(steps):
			t = step / float(steps)
			u = 1 - t
			points.append((
				u * u * u * p0[0] + 3 * u * u * t * c1[0] + 3 * u * t * t * c2[0] + t ** 3 * p3[0],
				u * u * u * p0[1] + 3 * u * u * t * c1[1] + 3 * u * t * t * c2[1] + t ** 3 * p3[1]))
	return points


def render(art, size, background=None):
	"""A picture of the icon as a PIL image (RGBA), drawn four times larger and scaled down."""
	from PIL import Image, ImageDraw

	scale = 4
	big = size * scale
	canvas = Image.new("RGBA", (big, big), (0, 0, 0, 0))
	for style_index, indices in art.shapes:
		mask = Image.new("L", (big, big), 0)
		draw = ImageDraw.Draw(mask)
		for index in indices:
			flat = [(x * big / 64.0, y * big / 64.0) for x, y in _flatten(art.paths[index])]
			draw.polygon(flat, fill=255)
		style = art.styles[style_index]
		if style[0] == "solid":
			paint = Image.new("RGBA", (big, big), style[1])
		else:
			_, start, end, stops = style
			strip = Image.new("RGBA", (768, 2))
			for x in range(768):
				t = x / 256.0 - 1
				before = stops[0]
				after = stops[-1]
				for k in range(len(stops) - 1):
					if stops[k][0] <= t <= stops[k + 1][0]:
						before, after = stops[k], stops[k + 1]
				if t <= stops[0][0]:
					value = stops[0][1]
				elif t >= stops[-1][0]:
					value = stops[-1][1]
				else:
					span = (after[0] - before[0]) or 1
					mix = (t - before[0]) / span
					value = tuple(int(round(before[1][c] + (after[1][c] - before[1][c]) * mix))
						for c in range(4))
				strip.putpixel((x, 0), value)
				strip.putpixel((x, 1), value)
			dx, dy = end[0] - start[0], end[1] - start[1]
			den = dx * dx + dy * dy
			unit = 64.0 / big
			coefficients = (dx * unit / den * 256, dy * unit / den * 256,
				(1 - (start[0] * dx + start[1] * dy) / den) * 256, 0, 0, 1)
			paint = strip.transform((big, big), Image.AFFINE, coefficients, Image.BILINEAR)
		alpha = paint.getchannel("A")
		mask = Image.composite(mask, Image.new("L", (big, big), 0), mask)
		from PIL import ImageChops
		paint.putalpha(ImageChops.multiply(alpha, mask))
		canvas = Image.alpha_composite(canvas, paint)
	picture = canvas.resize((size, size), Image.LANCZOS)
	if background is not None:
		flat = Image.new("RGBA", (size, size), background)
		picture = Image.alpha_composite(flat, picture)
	return picture
