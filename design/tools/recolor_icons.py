#!/usr/bin/env python3
"""Move the icons of design/icons to the colors of the icon palettes sheet.

The palettes: one for the folders (and file icons), one for the Nocturne apps, one for the
system icons, each with a gold or amber body, blue, green and red accents and its own dark and
light neutrals. Every color of an icon becomes the palette color of the nearest hue, shifted by
how much lighter or darker the old color was, and grays follow the lightness ramp between the
group's dark, slate and light colors. Shapes do not change.

The SVG text is changed in place (fill, stroke and stop colors) and so are the HVIF bytes: only
the style section is rewritten, the paths and shapes are copied as they are.

Run from the repository root, once: the result is not mapped a second time safely.

    python3 design/tools/recolor_icons.py [--dry-run]
"""

import colorsys
import glob
import os
import re
import struct
import sys

ICONS = "design/icons"


def rgb(text):
	text = text.lstrip("#")
	return tuple(int(text[i:i + 2], 16) / 255.0 for i in (0, 2, 4))


def hls(text):
	return colorsys.rgb_to_hls(*rgb(text))


class Palette:
	def __init__(self, gold, amber, cream, green, blue, red, dark, slate, light):
		self.gold, self.amber, self.cream = gold, amber, cream
		self.green, self.blue, self.red = green, blue, red
		self.dark, self.slate, self.light = dark, slate, light
		# hue (0 to 1) of the accents that are not yellow
		self.accents = [(hls(green)[0], green), (hls(blue)[0], blue), (hls(red)[0], red)]


FOLDERS = Palette("#E2A638", "#C47B28", "#F0D598", "#7FA655", "#426992", "#C0503C",
	"#3C424E", "#5A6272", "#F4EEDC")
APPS = Palette("#E8AB30", "#B8801C", "#F2D890", "#689F38", "#3A7FB0", "#D9534F",
	"#2B313A", "#5C6573", "#E2E4DC")
SYSTEM = Palette("#E5A93B", "#B07A22", "#F5DDA0", "#6CA642", "#3B7FB2", "#C8553F",
	"#343E4B", "#5B6D82", "#F2F4F7")


def mix(first, second, amount):
	return tuple(first[i] + (second[i] - first[i]) * amount for i in range(3))


def clamp(value):
	return max(0.0, min(1.0, value))


def map_color(red, green, blue, palette):
	"""(r, g, b) with 0 to 255 each to the same, in the palette."""
	hue, lightness, saturation = colorsys.rgb_to_hls(red / 255.0, green / 255.0, blue / 255.0)
	if saturation < 0.16 or lightness < 0.06 or lightness > 0.96:
		# a neutral: the ramp dark - slate - light follows the old lightness
		dark, slate, light = rgb(palette.dark), rgb(palette.slate), rgb(palette.light)
		if lightness < 0.35:
			result = mix(dark, slate, clamp(lightness / 0.35))
		else:
			result = mix(slate, light, clamp((lightness - 0.35) / 0.55))
	else:
		hue_degrees = hue * 360.0
		if 15 <= hue_degrees <= 70:
			# the yellow family: the body, its shadow or its highlight
			if lightness > 0.74:
				base = palette.cream
			elif lightness < 0.40:
				base = palette.amber
			else:
				base = palette.gold
		else:
			def distance(item):
				gap = abs(item[0] * 360.0 - hue_degrees)
				return min(gap, 360.0 - gap)
			base = min(palette.accents, key=distance)[1]
		base_hue, base_lightness, base_saturation = hls(base)
		shifted = clamp(base_lightness + (lightness - 0.55) * 0.7)
		kept = clamp(base_saturation * (0.55 + 0.45 * min(1.0, saturation / 0.7)))
		result = colorsys.hls_to_rgb(base_hue, shifted, kept)
	return tuple(int(round(clamp(value) * 255)) for value in result)


HEX = re.compile(r"#([0-9a-fA-F]{6})\b")


def recolor_svg(text, palette):
	def change(match):
		value = match.group(1)
		red, green, blue = int(value[0:2], 16), int(value[2:4], 16), int(value[4:6], 16)
		return "#%02x%02x%02x" % map_color(red, green, blue, palette)
	return HEX.sub(change, text)


def recolor_hvif(data, palette):
	"""The icon with new colors; everything after the styles is copied as it is."""
	if data[:4] != b"ncif":
		raise ValueError("not an HVIF icon")
	position = 4
	count = data[position]
	position += 1
	out = bytearray(b"ncif")
	out.append(count)

	def take(size):
		nonlocal position
		chunk = data[position:position + size]
		if len(chunk) != size:
			raise ValueError("HVIF data ends early")
		position += size
		return chunk

	def color(alpha, gray):
		if gray:
			value = take(1)[0]
			return (value, value, value, take(1)[0] if alpha else 255)
		red, green, blue = take(3)
		return (red, green, blue, take(1)[0] if alpha else 255)

	def emit(source, opaque):
		red, green, blue = map_color(source[0], source[1], source[2], palette)
		return bytes([red, green, blue]) if opaque else bytes([red, green, blue, source[3]])

	for _ in range(count):
		kind = take(1)[0]
		if kind in (1, 3, 4, 5):
			source = color(kind in (1, 4), kind in (4, 5))
			if source[3] == 255:
				out += bytes([3]) + emit(source, True)
			else:
				out += bytes([1]) + emit(source, False)
		elif kind == 2:
			gradient_type, flags, stops = take(3)
			matrix = take(18) if flags & 2 else b""
			has_alpha, gray = not flags & 4, bool(flags & 16)
			items = []
			for _ in range(stops):
				offset = take(1)[0]
				items.append((offset, color(has_alpha, gray)))
			opaque = all(item[1][3] == 255 for item in items)
			new_flags = (flags & ~(4 | 16)) | (4 if opaque else 0)
			out += bytes([2, gradient_type, new_flags, stops]) + matrix
			for offset, source in items:
				out += bytes([offset]) + emit(source, opaque)
		else:
			raise ValueError("style type %d is not handled" % kind)
	out += data[position:]
	return bytes(out)


def palette_for(path):
	folder = os.path.basename(os.path.dirname(path))
	if folder in ("apps",):
		return APPS
	if folder in ("files", "folders"):
		return FOLDERS
	return SYSTEM


def main():
	dry = "--dry-run" in sys.argv
	changed = 0
	for path in sorted(glob.glob(ICONS + "/*/*.svg") + glob.glob(ICONS + "/*/*.hvif")):
		palette = palette_for(path)
		if path.endswith(".svg"):
			with open(path, encoding="utf-8") as handle:
				before = handle.read()
			after = recolor_svg(before, palette)
			if not dry:
				with open(path, "w", encoding="utf-8") as handle:
					handle.write(after)
		else:
			with open(path, "rb") as handle:
				before = handle.read()
			after = recolor_hvif(before, palette)
			if not dry:
				with open(path, "wb") as handle:
					handle.write(after)
		changed += before != after
	print("%d files %s" % (changed, "would change" if dry else "changed"))


if __name__ == "__main__":
	main()
