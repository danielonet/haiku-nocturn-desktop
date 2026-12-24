#!/usr/bin/env python3
"""The file icons of Nocturne Files: the folder, the page and its kinds, the boxes, the gear.

Drawn after the first Tracker concept of the file manager design sheet (design/inserpation):
amber folders with a raised front, cream pages with a folded corner, volumetric boxes, all with
a soft shadow on the ground and a thin dark rim so they hold on a dark window. Each icon is
written as HVIF (for the program that puts them in Haiku's file type database), as SVG (to look
at, and kept in the repository) and the table that says which file type gets which icon.

    python3 design/tools/make_file_icons.py

Writes design/icons/files/NAME.hvif, NAME.svg, file-icons.tsv and preview.png (needs Pillow
for the preview only). Needs Python 3.
"""

import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import make_icons  # noqa: E402
from hvif_writer import (Art, ellipse, gear_points, polygon, rounded_polygon,  # noqa: E402
	rounded_rect, thick_line)

OUT = os.path.join(os.path.dirname(os.path.dirname(HERE)), "design", "icons", "files")

RIM = "#14161c"
INK = "#66645a"
AMBER = "#e0a010"


def shadow(art, cx=32, y=60.5, width=19):
	art.fill(ellipse(cx, y, width, 3), art.solid("#000000", 0.20))
	art.fill(ellipse(cx, y, width - 5, 2), art.solid("#000000", 0.22))


def folder():
	art = Art()
	shadow(art, 32, 56, 24)
	rim = art.solid(RIM, 0.92)
	art.fill(rounded_polygon([(3, 12), (25, 12), (29, 17), (61, 17), (61, 55), (3, 55)],
		[4, 3, 2, 4, 4, 4]), rim)
	art.fill(rounded_polygon([(4, 13), (24.4, 13), (28.4, 18), (60, 18), (60, 54), (4, 54)],
		[3, 2, 1, 3, 3, 3]),
		art.gradient((0, 13), (0, 54), [(0, "#c98a0c"), (1, "#8f5a06")]))
	# a sheet in the folder
	art.fill(rounded_rect(8, 21, 48, 24, 2),
		art.gradient((0, 21), (0, 45), [(0, "#fbf9ee"), (1, "#cfc9b0")]))
	art.fill(rounded_rect(10, 24, 30, 2, 1), art.solid(INK, 0.45))
	art.fill(rounded_rect(10, 29, 24, 2, 1), art.solid(INK, 0.35))
	# the front panel
	art.fill(rounded_rect(3, 26, 58, 30, 4), art.solid(RIM, 0.92))
	art.fill(rounded_rect(4, 27, 56, 28, 3),
		art.gradient((0, 27), (0, 55), [(0, "#ffd75e"), (0.55, "#f0b422"), (1, "#c88a10")]))
	art.fill(rounded_rect(5, 28, 54, 3, 1.5), art.solid("#ffffff", 0.42))
	art.fill(rounded_rect(5, 51, 54, 3, 1.5), art.solid("#000000", 0.10))
	return art


PAGE = [(12, 5), (40, 5), (52, 17), (52, 59), (12, 59)]


def page(art, band=None):
	"""A cream page with a folded corner."""
	shadow(art)
	art.fill(rounded_polygon([(11, 4), (40.4, 4), (53, 16.6), (53, 60), (11, 60)],
		[4, 0, 0, 4, 4]), art.solid(RIM, 0.92))
	art.fill(rounded_polygon(PAGE, [3, 0, 0, 3, 3]),
		art.gradient((0, 5), (0, 59), [(0, "#fdfbf1"), (1, "#d3cdb6")]))
	art.fill(thick_line([(13.6, 57), (13.6, 6.6), (39.4, 6.6)], 1.2), art.solid("#ffffff", 0.7))
	# the folded corner
	art.fill(polygon([(40, 5), (52, 17), (40, 17)]),
		art.gradient((40, 5), (50, 17), [(0, "#f6f2de"), (1, "#a8a38c")]))
	art.fill(thick_line([(40, 5), (40, 17), (52, 17)], 1.0), art.solid("#4a473a", 0.55))


def text_page(art):
	page(art)
	ink = art.solid(INK, 0.85)
	for line, (y, width) in enumerate([(24, 26), (29, 22), (34, 26), (39, 18), (44, 24)]):
		art.fill(rounded_rect(18, y, width, 2.6, 1.3), ink if line else art.solid("#3f3e36", 0.9))


def text():
	art = Art()
	text_page(art)
	return art


def generic():
	art = Art()
	page(art)
	ink = art.solid(INK, 0.5)
	art.fill(rounded_rect(18, 26, 24, 2.6, 1.3), ink)
	art.fill(rounded_rect(18, 31, 20, 2.6, 1.3), ink)
	art.fill(rounded_rect(18, 36, 24, 2.6, 1.3), ink)
	return art


def code():
	art = Art()
	page(art)
	gold = art.gradient((0, 26), (0, 46), [(0, "#f6c23a"), (1, "#b87400")])
	art.fill(thick_line([(28, 28), (19.5, 36), (28, 44)], 4), gold)
	art.fill(thick_line([(36, 28), (44.5, 36), (36, 44)], 4), gold)
	art.fill(thick_line([(34.4, 26), (29.6, 46)], 3), art.solid("#8f5a06", 0.9))
	return art


def image():
	art = Art()
	page(art)
	art.fill(rounded_rect(17, 25, 30, 24, 2.4), art.solid("#2a2e38", 0.8))
	art.fill(rounded_rect(18, 26, 28, 22, 1.6),
		art.gradient((0, 26), (0, 48), [(0, "#9bd0f4"), (1, "#3a86c8")]))
	art.fill(ellipse(38.5, 32, 3.2, 3.2), art.solid("#ffd75e"))
	art.fill(rounded_polygon([(18, 48), (18, 42), (25, 34), (31, 41), (35, 37.5), (46, 46),
		(46, 48)], [1.6, 0, 0, 0, 0, 0, 1.6]),
		art.gradient((0, 34), (0, 48), [(0, "#8bc255"), (1, "#3d7a28")]))
	return art


def audio():
	art = Art()
	page(art)
	gold = art.gradient((0, 24), (0, 49), [(0, "#f6c23a"), (1, "#b87400")])
	art.fill(polygon([(29.5, 45), (29.5, 27), (32.5, 27), (32.5, 45)]), gold)
	art.fill(polygon([(43.5, 42), (43.5, 24), (46.5, 24), (46.5, 42)]), gold)
	art.fill(polygon([(29.5, 27), (46.5, 23.5), (46.5, 28), (29.5, 31.5)]), gold)
	art.fill(ellipse(26.3, 45.5, 4.8, 3.8), gold)
	art.fill(ellipse(40.3, 42.5, 4.8, 3.8), gold)
	return art


def video():
	art = Art()
	page(art)
	art.fill(rounded_rect(17, 24, 30, 26, 2.4),
		art.gradient((0, 24), (0, 50), [(0, "#3a4250"), (1, "#171b22")]))
	hole = art.solid("#aab3c2", 0.85)
	for i in range(4):
		y = 27 + i * 6
		art.fill(rounded_rect(19, y, 3, 3.4, 0.8), hole)
		art.fill(rounded_rect(42, y, 3, 3.4, 0.8), hole)
	art.fill(rounded_polygon([(28, 30), (28, 44), (40.5, 37)], 1.2),
		art.gradient((0, 30), (0, 44), [(0, "#f6c23a"), (1, "#c98a0c")]))
	return art


def document():
	art = Art()
	page(art)
	art.fill(rounded_rect(18, 24, 21, 9.5, 2.2),
		art.gradient((0, 24), (0, 33.5), [(0, "#ec625a"), (1, "#b02e2e")]))
	art.fill(rounded_rect(21, 27.2, 15, 3, 1.3), art.solid("#ffffff", 0.88))
	ink = art.solid(INK, 0.8)
	art.fill(rounded_rect(18, 38, 27, 2.6, 1.3), ink)
	art.fill(rounded_rect(18, 43, 23, 2.6, 1.3), ink)
	art.fill(rounded_rect(18, 48, 17, 2.6, 1.3), ink)
	return art


def box(top_light, top_dark, front_light, front_dark, tape="#f4efd8", teeth="#5a3a0c"):
	art = Art()
	shadow(art, 32, 58.5, 24)
	rim = art.solid(RIM, 0.92)
	art.fill(rounded_polygon([(6.4, 24.6), (14, 11), (50, 11), (57.6, 24.6)], 2), rim)
	art.fill(rounded_rect(7, 23, 50, 35, 3.4), rim)
	art.fill(rounded_polygon([(8.4, 24), (15, 12.6), (49, 12.6), (55.6, 24)], 1.4),
		art.gradient((0, 12), (0, 24), [(0, top_light), (1, top_dark)]))
	art.fill(rounded_rect(8, 24, 48, 33, 2.6),
		art.gradient((0, 24), (0, 57), [(0, front_light), (1, front_dark)]))
	art.fill(rounded_rect(9, 25, 46, 2.4, 1.2), art.solid("#ffffff", 0.35))
	# the tape and the zipper
	band = art.solid(tape, 0.9)
	art.fill(polygon([(28, 12.6), (36, 12.6), (37.2, 24), (26.8, 24)]), band)
	art.fill(rect_plain(26.8, 24, 10.4, 33), band)
	dark = art.solid(teeth, 0.85)
	for i in range(6):
		art.fill(rounded_rect(29.2 if i % 2 == 0 else 32.6, 27 + i * 5, 2.6, 2.6, 0.6), dark)
	return art


def rect_plain(x, y, width, height):
	return polygon([(x, y), (x + width, y), (x + width, y + height), (x, y + height)])


def archive():
	return box("#f2c978", "#d29a3e", "#d9a24a", "#8e5c18")


def package():
	return box("#a9d4f6", "#5a9bd6", "#5ea3dc", "#2a5c94", "#f4efd8", "#16385e")


def executable():
	art = Art()
	shadow(art, 32, 59, 20)
	outer = gear_points(32, 31, 27, 21, 10, 0)
	art.fill(polygon([(x * 1.0, y * 1.0) for x, y in gear_points(32, 31, 28.2, 22.2, 10, 0)]),
		art.solid(RIM, 0.92))
	art.fill(polygon(outer), art.gradient((10, 4), (54, 58),
		[(0, "#ffd75e"), (0.5, "#e0a010"), (1, "#8f5a06")]))
	art.fill(ellipse(32, 31, 14, 14), art.solid(RIM, 0.55))
	art.fill(ellipse(32, 31, 13, 13),
		art.gradient((20, 19), (44, 43), [(0, "#c98a0c"), (1, "#ffd75e")]))
	art.fill(ellipse(32, 31, 7, 7), art.solid("#1b1d24"))
	art.fill(ellipse(32, 31, 5.2, 5.2),
		art.gradient((0, 26), (0, 36), [(0, "#2d3038"), (1, "#101216")]))
	return art


ICONS = {
	"folder": folder,
	"file": generic,
	"text": text,
	"code": code,
	"image": image,
	"audio": audio,
	"video": video,
	"document": document,
	"archive": archive,
	"package": package,
	"executable": executable,
}

# which file type gets which icon; types that are not listed keep Haiku's own icon
TYPES = [
	("application/x-vnd.Be-directory", "folder"),
	("text", "text"),
	("text/plain", "text"),
	("text/x-email", "text"),
	("text/x-partial-email", "text"),
	("text/x-vnd.Be-MailDraft", "text"),
	("text/x-source-code", "code"),
	("text/x-makefile", "code"),
	("text/x-jamfile", "code"),
	("text/x-patch", "code"),
	("text/x-vnd.be.resourcedef", "code"),
	("text/html", "code"),
	("application/xhtml+xml", "code"),
	("image", "image"),
	("audio", "audio"),
	("video", "video"),
	("application/pdf", "document"),
	("application/postscript", "document"),
	("application/vnd.oasis.opendocument.text", "document"),
	("application/vnd.oasis.opendocument.text-template", "document"),
	("application/vnd.oasis.opendocument.spreadsheet", "document"),
	("application/vnd.oasis.opendocument.presentation", "document"),
	("application/vnd.openxmlformats-officedocument.wordprocessingml.document", "document"),
	("application/vnd.openxmlformats-officedocument.spreadsheetml.sheet", "document"),
	("application/vnd.openxmlformats-officedocument.presentationml.presentation", "document"),
	("application/zip", "archive"),
	("application/x-gzip", "archive"),
	("application/x-bzip2", "archive"),
	("application/x-xz", "archive"),
	("application/x-lzip", "archive"),
	("application/x-tar", "archive"),
	("application/x-7z-compressed", "archive"),
	("application/x-rar", "archive"),
	("application/x-lharc", "archive"),
	("application/x-xar", "archive"),
	("application/java-archive", "archive"),
	("application/x-vnd.haiku-package", "package"),
	("application/x-vnd.Be-elfexecutable", "executable"),
	("application/octet-stream", "file"),
]


def preview():
	"""A sheet of all the icons at 96 pixels and the first rows at the small sizes."""
	from PIL import Image, ImageDraw
	import hvif_writer

	names = list(ICONS)
	background = (29, 32, 41, 255)
	columns = 6
	rows = (len(names) + columns - 1) // columns
	sheet = Image.new("RGBA", (columns * 128 + 16, rows * 128 + 16 + 90), background)
	draw = ImageDraw.Draw(sheet)
	for number, name in enumerate(names):
		x = 16 + (number % columns) * 128
		y = 8 + (number // columns) * 128
		sheet.alpha_composite(hvif_writer.render(ICONS[name](), 96), (x, y))
		draw.text((x, y + 100), name, fill=(230, 230, 220, 255))
	y = rows * 128 + 16
	x = 16
	for name in names:
		for size in (48, 32, 16):
			sheet.alpha_composite(hvif_writer.render(ICONS[name](), size), (x, y + (48 - size)))
			x += size + 6
		x += 8
		if x > sheet.width - 130:
			x = 16
			y += 56
	sheet.save(os.path.join(OUT, "preview.png"))


def main():
	os.makedirs(OUT, exist_ok=True)
	for name, build in ICONS.items():
		art = build()
		data = art.hvif()
		styles, paths, shapes = make_icons.parse_hvif(data)
		assert len(shapes) == len(art.shapes) and len(paths) == len(art.paths), name
		with open(os.path.join(OUT, name + ".hvif"), "wb") as handle:
			handle.write(data)
		with open(os.path.join(OUT, name + ".svg"), "w") as handle:
			handle.write(art.svg())
		print("%-11s %5d bytes, %d shapes" % (name, len(data), len(shapes)))
	with open(os.path.join(OUT, "file-icons.tsv"), "w") as handle:
		for mime, name in TYPES:
			assert name in ICONS, name
			handle.write("%s\t%s\n" % (mime, name))
	preview()



main()
