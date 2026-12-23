#!/usr/bin/env python3
"""The RenkuOS copies of the feather wallpaper, in the same four colors.

Takes the first 2560 x 1440 picture that make_feather_wallpaper.py writes, replaces the word HAIKU
at the bottom right with RENKUOS (the same thin capitals, the same color, set in the same
place and kept clear of the leaves) and turns the grey-black ground into the lighter dark blue
of the other RenkuOS pictures. The colored leaves keep their colors. Then the three other
colorings of make_feather_wallpaper.py are made from that blue picture, so the four RenkuOS
desktops match the four plain ones.

Needs Python 3, Pillow and the Noto Sans Display font.

    python3 make_renkuos_feather_wallpaper.py <feather picture> <output folder>
"""

import os
import sys

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from make_feather_wallpaper import VARIANTS, recolor  # noqa: E402
from make_renkuos_wallpapers import blue_ground  # noqa: E402

FONT = "/usr/share/fonts/truetype/noto/NotoSansDisplay-Regular.ttf"

# where the old word is: left, top, right, bottom of the letters
WORD = (1864, 1178, 2395, 1293)
# the band that is rebuilt from the ground above and below it
BAND = (1846, 1160, 2412, 1308)
# capital height and gap between letters of the new word, in pixels
CAP_HEIGHT = 68
GAP = 22
QUALITY = 92


def erase_word(image):
	"""Fill the band with a vertical blend of the ground just above and just below it, plus
	grain like the rest of the picture."""
	left, top, right, bottom = BAND
	width = right - left
	# the ground changes slowly along a row, so take a few rows just outside the band and
	# smooth them hard along the row: one row of grain copied down the band would show as
	# streaks
	def strip(y):
		row = image.crop((left, y, right, y + 4)).resize((width, 1), Image.BOX)
		small = row.resize((width // 48, 1), Image.BOX)
		return small.resize((width, 1), Image.BICUBIC)

	above = strip(top - 6)
	below = strip(bottom + 2)
	height = bottom - top
	fill = Image.new("RGB", (width, height))
	for y in range(height):
		t = y / float(height - 1)
		row = Image.blend(above, below, t)
		fill.paste(row, (0, y))
	grain = Image.effect_noise((width, height), 5).convert("RGB")
	fill = ImageChops.add(fill, grain, 1.0, -128)
	mask = Image.new("L", (width, height), 0)
	ImageDraw.Draw(mask).rectangle([8, 8, width - 9, height - 9], fill=255)
	image.paste(fill, (left, top), mask.filter(ImageFilter.GaussianBlur(4)))


def word_color(image):
	"""The color of the old word, from its brightest pixels."""
	crop = image.crop(WORD).convert("RGB")
	gray = crop.convert("L")
	pixels = sorted(((gray.getpixel((x, y)), crop.getpixel((x, y)))
		for y in range(crop.height) for x in range(crop.width)), key=lambda pair: pair[0])
	top = [pair[1] for pair in pixels[int(len(pixels) * 0.97):]]
	return tuple(int(sum(c[i] for c in top) / len(top)) for i in range(3))


def write_word(image, text, color):
	scale = 4
	size = 100
	font = ImageFont.truetype(FONT, size * scale)
	capital = font.getbbox("H", anchor="ls")
	size = int(size * CAP_HEIGHT * scale / float(capital[3] - capital[1]))
	font = ImageFont.truetype(FONT, size * scale)
	left, top, right, bottom = WORD
	letters = [font.getlength(character) for character in text]
	total = int(sum(letters) + GAP * scale * (len(text) - 1))
	canvas = Image.new("L", (total + 40 * scale, CAP_HEIGHT * scale + 40 * scale), 0)
	draw = ImageDraw.Draw(canvas)
	x = 20 * scale
	for character, advance in zip(text, letters):
		draw.text((x, 20 * scale + CAP_HEIGHT * scale), character, font=font, fill=255, anchor="ls")
		x += advance + GAP * scale
	mask = canvas.resize((canvas.width // scale, canvas.height // scale), Image.LANCZOS)
	# right aligned with the old word, bottom on the old baseline
	origin = (right - mask.width + 20, bottom - CAP_HEIGHT - 20)
	region = image.crop((origin[0], origin[1], origin[0] + mask.width, origin[1] + mask.height))
	region.paste(color, (0, 0), mask)
	image.paste(region, origin)
	print("word from x=%d to x=%d" % (origin[0] + 20, right))


def main():
	if len(sys.argv) != 3:
		print(__doc__)
		sys.exit(1)
	image = Image.open(sys.argv[1]).convert("RGB")
	assert image.size == (2560, 1440), "run it on the 2560 x 1440 feather picture"
	color = word_color(image)
	erase_word(image)
	write_word(image, "RENKUOS", color)
	base = blue_ground(image)
	for name, turn, saturation, brightness in VARIANTS:
		picture = recolor(base, turn, saturation, brightness)
		picture.save(os.path.join(sys.argv[2], "Nocturne Desktop %s (RenkuOS).jpg" % name),
			quality=QUALITY, subsampling=0, optimize=True)


main()
