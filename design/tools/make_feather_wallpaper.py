#!/usr/bin/env python3
"""The feather wallpapers at screen size, one picture in four colors.

The source is a 1344 x 756 picture (16:9). It is scaled to 2560 x 1440 with
the same aspect ratio, so nothing is stretched, then lightly sharpened and given
a little grain, which hides the banding the dark gradients would show.

The four desktops differ only in the color of the dark ground and the mist.
The feathers, the tree and the word keep their colors, because the change
touches only hues near the blue of the original. Needs Python 3 and Pillow.

    python3 make_feather_wallpaper.py [source] [output folder]
"""

import os
import sys

from PIL import Image, ImageChops, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
SOURCE = sys.argv[1] if len(sys.argv) > 1 else os.path.join(
	HERE, "..", "assets", "feathers", "feathers-1344x756.jpg")
OUTPUT = sys.argv[2] if len(sys.argv) > 2 else "."
WIDTH, HEIGHT = 2560, 1440

# Name, hue turn in degrees, saturation in percent, brightness in percent.
VARIANTS = [
	("1 - Relief", 0, 100, 100),
	("2 - Drift", -42, 105, 104),
	("3 - Veins", 62, 92, 108),
	("4 - Sprout", -180, 58, 112),
]
BLUE_HUE = 212		# hue of the ground in the picture, in degrees
BLUE_BELOW = 38		# degrees toward green that count as ground
BLUE_ABOVE = 110	# degrees toward purple; the glow around a leaf mixes in there


def ground_mask(hue):
	# 255 on the blue ground, falling to 0 away from it, so leaves stay put.
	def weight(value):
		distance = value * 360 / 255 - BLUE_HUE
		reach = BLUE_ABOVE if distance > 0 else BLUE_BELOW
		return int(max(0, min(255, (reach - abs(distance)) * 255 / 14)))
	return hue.point([weight(value) for value in range(256)])


def recolor(source, turn, saturation, brightness):
	if turn == 0 and saturation == 100 and brightness == 100:
		return source
	hue, sat, value = source.convert("HSV").split()
	mask = ground_mask(hue)
	steps = round(turn * 255 / 360)
	hue = Image.composite(hue.point([(v + steps) % 256 for v in range(256)]), hue, mask)
	sat = Image.composite(sat.point([min(255, v * saturation // 100) for v in range(256)]),
		sat, mask)
	value = Image.composite(value.point([min(255, v * brightness // 100) for v in range(256)]),
		value, mask)
	return Image.merge("HSV", (hue, sat, value)).convert("RGB")


def main():
	source = Image.open(SOURCE).convert("RGB")
	assert source.width * 9 == source.height * 16, "the picture is not 16:9"

	for name, turn, saturation, brightness in VARIANTS:
		picture = recolor(source, turn, saturation, brightness)

		# Two steps of Lanczos give a cleaner edge than one big step.
		step = picture.resize((picture.width * 3 // 2, picture.height * 3 // 2), Image.LANCZOS)
		scaled = step.resize((WIDTH, HEIGHT), Image.LANCZOS)
		scaled = scaled.filter(ImageFilter.UnsharpMask(radius=1.6, percent=70, threshold=2))

		grain = Image.effect_noise((WIDTH, HEIGHT), 5).convert("RGB")
		scaled = ImageChops.add(scaled, grain, scale=1.0, offset=-128)
		scaled.save(os.path.join(OUTPUT, "Nocturne Desktop %s.jpg" % name),
			quality=92, subsampling=0, optimize=True)


if __name__ == "__main__":
	main()
