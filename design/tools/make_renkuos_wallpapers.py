#!/usr/bin/env python3
"""Cleans the four desktop wallpapers and makes the "renkuos" set from them.

The leaf pictures have a pegboard grid of small dots baked into the dark areas and along the
edges. Step one smooths everything except the artwork (outlines, veins, glowing leaves) and
puts a little grain back. Step two writes "renkuos" instead of "haiku" at the bottom right and
turns the grey-black ground into a lighter dark blue; the colored leaves keep their colors.

Needs Python 3, Pillow and the Noto Sans font.

    python3 make_renkuos_wallpapers.py <folder with the four pictures> <clean-folder> <renkuos-folder>

Run it on the original pictures. The clean folder holds the same names, the renkuos folder
names with " (RenkuOS)" added.
"""

import glob
import os
import shutil
import sys

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

FONT = "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf"

# the old word on each picture: left, top, right, bottom
WORDS = {
	"Relief": (2300, 1303, 2477, 1365),
	"Drift": (2361, 1351, 2508, 1398),
	"Veins": (2361, 1347, 2518, 1400),
	"Sprout": (2317, 1316, 2480, 1371),
}
# how strong an edge has to be to count as artwork: lower keeps fainter veins, but lets dots
# next to them stay. Veins has no dot grid and is left as it is.
EDGE = {"Relief": 9, "Drift": 12, "Sprout": 9}
# blue added to the ground, strongest on the darkest pixels, and a small lift
TINT = (4, 8, 28)
GAIN = 1.1
QUALITY = 93


def clamp(value):
	return max(0, min(255, int(value)))


def protect_mask(image, edge):
	"""White where there is artwork to keep: strong edges once the small dots are blurred
	away, and colored, glowing leaves."""
	gray = image.convert("L").filter(ImageFilter.GaussianBlur(3.2))
	across = ImageChops.difference(ImageChops.offset(gray, 3, 0), ImageChops.offset(gray, -3, 0))
	down = ImageChops.difference(ImageChops.offset(gray, 0, 3), ImageChops.offset(gray, 0, -3))
	strong = ImageChops.lighter(across, down).point(lambda v: 255 if v > edge else 0)
	red, green, blue = image.split()
	saturation = ImageChops.subtract(ImageChops.lighter(ImageChops.lighter(red, green), blue),
		ImageChops.darker(ImageChops.darker(red, green), blue)).filter(ImageFilter.GaussianBlur(3))
	colored = saturation.point(lambda v: 255 if v > 40 else 0)
	keep = ImageChops.lighter(strong, colored)
	keep = keep.filter(ImageFilter.MaxFilter(11)).filter(ImageFilter.GaussianBlur(3))
	# the offsets wrap around the picture, which draws false edges along the borders
	frame = Image.new("L", image.size, 255)
	ImageDraw.Draw(frame).rectangle([16, 16, image.width - 17, image.height - 17], fill=0)
	return ImageChops.multiply(keep, ImageChops.invert(frame))


def mirror_pad(image, pad):
	width, height = image.size
	out = Image.new(image.mode, (width + 2 * pad, height + 2 * pad))
	out.paste(image, (pad, pad))
	out.paste(image.crop((0, 0, width, pad)).transpose(Image.FLIP_TOP_BOTTOM), (pad, 0))
	out.paste(image.crop((0, height - pad, width, height)).transpose(Image.FLIP_TOP_BOTTOM),
		(pad, height + pad))
	out.paste(out.crop((pad, 0, 2 * pad, height + 2 * pad)).transpose(Image.FLIP_LEFT_RIGHT),
		(0, 0))
	out.paste(out.crop((width, 0, width + pad, height + 2 * pad)).transpose(Image.FLIP_LEFT_RIGHT),
		(width + pad, 0))
	return out


def remove_grid(image, edge):
	keep = protect_mask(image, edge)
	pad = 12
	# the filters leave the outermost pixels alone, so work on a mirrored, larger picture
	clean = mirror_pad(image, pad).filter(ImageFilter.MedianFilter(11))
	clean = clean.filter(ImageFilter.GaussianBlur(5))
	clean = clean.crop((pad, pad, pad + image.width, pad + image.height))
	# the rim still holds the dots that the mirror copied in: rebuild it from clean pixels
	# a little further in
	width, height = clean.size
	rim = 9
	clean.paste(clean.crop((0, rim, width, 2 * rim)).transpose(Image.FLIP_TOP_BOTTOM), (0, 0))
	clean.paste(clean.crop((0, height - 2 * rim, width, height - rim))
		.transpose(Image.FLIP_TOP_BOTTOM), (0, height - rim))
	clean.paste(clean.crop((rim, 0, 2 * rim, height)).transpose(Image.FLIP_LEFT_RIGHT), (0, 0))
	clean.paste(clean.crop((width - 2 * rim, 0, width, height)).transpose(Image.FLIP_LEFT_RIGHT),
		(width - rim, 0))
	# a little grain back, so the cleaned ground does not look flat
	grain = Image.effect_noise(image.size, 3).convert("RGB")
	clean = ImageChops.add(clean, grain, 1.0, -128)
	return Image.composite(image, clean, keep)


def word_color(image, box):
	"""Mean color of the brightest pixels of the old word, a little darker."""
	crop = image.crop(box).convert("RGB")
	gray = crop.convert("L")
	pixels = sorted(((gray.getpixel((x, y)), crop.getpixel((x, y)))
		for y in range(crop.height) for x in range(crop.width)), key=lambda pair: pair[0])
	top = [pair[1] for pair in pixels[int(len(pixels) * 0.85):]]
	return tuple(int(sum(c[i] for c in top) / len(top) * 0.9) for i in range(3))


def erase_word(image, box):
	"""Replace the word with ground copied from just above it."""
	left, top, right, bottom = box
	pad = 14
	region = (left - pad, top - pad, right + pad, bottom + pad)
	height = region[3] - region[1]
	patch = image.crop((region[0], region[1] - height - 6, region[2], region[3] - height - 6))
	# match the brightness of the ground next to the word
	edge = image.crop((region[0], region[3], region[2], region[3] + 6)).convert("L")
	source = patch.convert("L").crop((0, patch.height - 6, patch.width, patch.height))
	delta = (sum(edge.getdata()) - sum(source.getdata())) / float(edge.width * edge.height)
	patch = patch.point(lambda v: clamp(v + delta))
	mask = Image.new("L", patch.size, 0)
	ImageDraw.Draw(mask).rectangle([pad // 2, pad // 2, patch.width - pad // 2,
		patch.height - pad // 2], fill=255)
	image.paste(patch, region[:2], mask.filter(ImageFilter.GaussianBlur(pad / 3)))


def write_word(image, box, text, color):
	"""Set the new word, right aligned with the old one, with a soft embossed edge."""
	left, top, right, bottom = box
	scale = 4
	size = 40.0
	for _ in range(60):
		font = ImageFont.truetype(FONT, int(size * scale))
		width = font.getlength("haiku") / scale
		if abs(width - (right - left)) < 1:
			break
		size *= (right - left) / width
	margin = 40
	# room for the new word, which can be wider than the old one
	room = max(right - left, int(font.getlength(text) / scale) + 1)
	canvas = Image.new("L", ((room + 2 * margin) * scale, (bottom - top + 2 * margin) * scale), 0)
	ImageDraw.Draw(canvas).text((canvas.width - margin * scale - font.getlength(text),
		canvas.height - margin * scale), text, font=font, fill=255, anchor="ls")
	mask = canvas.resize((canvas.width // scale, canvas.height // scale), Image.LANCZOS)
	# right aligned with the old word
	origin = (right + margin - mask.width, top - margin)
	light = ImageChops.offset(mask, 0, -1).point(lambda v: int(v * 0.35))
	dark = ImageChops.offset(mask, 0, 1).point(lambda v: int(v * 0.45))
	region = image.crop((origin[0], origin[1], origin[0] + mask.width, origin[1] + mask.height))
	region.paste((8, 12, 18), (0, 0), dark)
	region.paste(tuple(min(255, c + 30) for c in color), (0, 0), light)
	region.paste(color, (0, 0), mask)
	image.paste(region, origin)


def blue_ground(image):
	"""Turn the grey-black ground into a lighter dark blue; colored leaves keep their colors."""
	gray = image.convert("L")
	red, green, blue = image.split()
	saturation = ImageChops.subtract(ImageChops.lighter(ImageChops.lighter(red, green), blue),
		ImageChops.darker(ImageChops.darker(red, green), blue))
	# 255 on the grey ground, falling to 0 on strongly colored glows
	ground = saturation.point(lambda v: clamp(255 - (v - 34) * 255 / 46))
	ground = ground.filter(ImageFilter.GaussianBlur(4))

	def fade(level):
		return max(0.0, min(1.0, 1 - (level - 25) / 140.0))

	lifted = image.point([clamp(v * GAIN) for v in range(256)] * 3)
	tint = Image.merge("RGB", [gray.point([clamp(TINT[i] * fade(level)) for level in range(256)])
		for i in range(3)])
	return Image.composite(ImageChops.add(lifted, tint), image, ground)


def main():
	if len(sys.argv) != 4:
		print(__doc__)
		sys.exit(1)
	source, cleanFolder, renkuosFolder = sys.argv[1:]
	os.makedirs(cleanFolder, exist_ok=True)
	os.makedirs(renkuosFolder, exist_ok=True)
	for path in sorted(glob.glob(os.path.join(source, "*.jpg"))):
		name = os.path.basename(path)
		key = name.split(" - ")[1][:-4]
		box = WORDS[key]
		original = Image.open(path).convert("RGB")
		image = original
		if key in EDGE:
			image = remove_grid(original, EDGE[key])
			# the old word stays as it was in the clean set
			image.paste(original.crop((box[0] - 16, box[1] - 16, box[2] + 16, box[3] + 16)),
				(box[0] - 16, box[1] - 16))
		if key in EDGE:
			image.save(os.path.join(cleanFolder, name), quality=QUALITY)
		else:
			shutil.copyfile(path, os.path.join(cleanFolder, name))
		color = word_color(image, box)
		erase_word(image, box)
		write_word(image, box, "renkuos", color)
		blue_ground(image).save(os.path.join(renkuosFolder, name.replace(".jpg", " (RenkuOS).jpg")),
			quality=QUALITY)
		print(key)


if __name__ == "__main__":
	main()
