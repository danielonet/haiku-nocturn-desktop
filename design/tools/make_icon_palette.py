#!/usr/bin/env python3
# Renders one palette image per icon group from the SVG files in design/icons.
# Needs cairosvg and Pillow: python3 -m venv v && v/bin/pip install cairosvg pillow
# Run from the repository root: v/bin/python design/tools/make_icon_palette.py

import glob
import io
import os

import cairosvg
from PIL import Image, ImageDraw, ImageFont

ICONS = 'design/icons'
OUT = 'design/icons/palette'
BACKGROUND = (20, 22, 27)
CARD = (28, 31, 38)
BORDER = (42, 46, 56)
TEXT = (170, 178, 191)
TITLE = (230, 233, 239)
FONTS = ['/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf']


def font(size):
	for path in FONTS:
		if os.path.exists(path):
			return ImageFont.truetype(path, size)
	return ImageFont.load_default()


def render(path, size):
	data = cairosvg.svg2png(url=path, output_width=size, output_height=size)
	return Image.open(io.BytesIO(data)).convert('RGBA')


def sheet(name, title, items, columns):
	# items: (path, label, size)
	cell_width, cell_height, gap, margin = 150, 170, 14, 32
	rows = (len(items) + columns - 1) // columns
	width = margin * 2 + columns * cell_width + (columns - 1) * gap
	height = margin * 2 + 44 + rows * cell_height + (rows - 1) * gap
	image = Image.new('RGB', (width, height), BACKGROUND)
	draw = ImageDraw.Draw(image)
	draw.text((margin, margin - 4), title, font=font(22), fill=TITLE)
	draw.text((margin, margin + 26), '%d icons' % len(items), font=font(13), fill=TEXT)
	small = font(12)
	for index, (path, label, size) in enumerate(items):
		x = margin + (index % columns) * (cell_width + gap)
		y = margin + 44 + (index // columns) * (cell_height + gap)
		draw.rounded_rectangle((x, y, x + cell_width, y + cell_height), 10, fill=CARD,
			outline=BORDER)
		icon = render(path, size)
		image.paste(icon, (x + (cell_width - size) // 2, y + 16 + (96 - size) // 2), icon)
		text_width = draw.textlength(label, font=small)
		draw.text((x + (cell_width - text_width) / 2, y + 128), label, font=small, fill=TEXT)
	os.makedirs(OUT, exist_ok=True)
	image.save(os.path.join(OUT, name + '.png'))
	print(name, len(items))


def named(folder):
	return [(p, os.path.splitext(os.path.basename(p))[0], 96)
		for p in sorted(glob.glob('%s/%s/*.svg' % (ICONS, folder)))]


def main():
	sheet('apps', 'Nocturne apps', named('apps'), 4)
	sheet('system', 'System', named('system'), 4)
	sheet('files', 'Files', named('files'), 4)
	sheet('folders', 'Folders', named('folders'), 4)
	others = []
	for size in ('16', '32', '40', '64'):
		for path in sorted(glob.glob('%s/%s/*.svg' % (ICONS, size))):
			label = '%s (%s)' % (os.path.splitext(os.path.basename(path))[0], size)
			others.append((path, label, 96 if size != '16' else 64))
	sheet('other', 'Other apps and places', others, 6)


main()
