#!/usr/bin/env python3
"""The feather wallpaper at screen size.

The source is a 1344 x 756 picture (16:9). It is scaled to 2560 x 1440 with
the same aspect ratio, so nothing is stretched, then lightly sharpened and given
a little grain, which hides the banding the dark gradients would show.
Needs Python 3 and Pillow.

    python3 make_feather_wallpaper.py [source] [output]
"""

import os
import sys

from PIL import Image, ImageChops, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
SOURCE = sys.argv[1] if len(sys.argv) > 1 else os.path.join(
	HERE, "..", "assets", "feathers", "feathers-1344x756.jpg")
OUTPUT = sys.argv[2] if len(sys.argv) > 2 else "feathers-2560x1440.jpg"
WIDTH, HEIGHT = 2560, 1440


def main():
	source = Image.open(SOURCE).convert("RGB")
	assert source.width * 9 == source.height * 16, "the picture is not 16:9"

	# Two steps of Lanczos give a cleaner edge than one big step.
	step = source.resize((source.width * 3 // 2, source.height * 3 // 2), Image.LANCZOS)
	scaled = step.resize((WIDTH, HEIGHT), Image.LANCZOS)
	scaled = scaled.filter(ImageFilter.UnsharpMask(radius=1.6, percent=70, threshold=2))

	grain = Image.effect_noise((WIDTH, HEIGHT), 5).convert("RGB")
	scaled = ImageChops.add(scaled, grain, scale=1.0, offset=-128)
	scaled.save(OUTPUT, quality=92, subsampling=0, optimize=True)


main()
