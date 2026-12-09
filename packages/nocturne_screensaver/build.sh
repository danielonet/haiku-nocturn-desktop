#!/bin/bash
# Builds the Nocturne screen saver image packages (.hpkg) on Haiku.
#
#   nocturne_screensaver_images  the 60 standard photos in images/
#                                (12 each for night sky, lighthouses, winter forest, rain, forest)
#   nocturne_screensaver_extras  the extension pack: the 60 photos in
#                                ../nocturne_screensaver_extras/images (20 more per group),
#                                requires nocturne_screensaver_images
#
# Both are data packages (architecture "any"). They install the photos into one
# folder per group under data/artwork/screensaver/nocturne, so the extension
# pack's photos land in the same group folders as the standard ones.
#
#   ./build.sh                 build both
#   ./build.sh 0.3-1           build a different version-revision
#
# Then install with:
#   pkgman install build/nocturne_screensaver_images-<version>-any.hpkg
#   pkgman install build/nocturne_screensaver_extras-<version>-any.hpkg   (optional)
#
# Run make_images.py first for each package folder whose images/ is missing.

set -euo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
extras="$(cd "$here/../nocturne_screensaver_extras" && pwd)"
version="${1:-0.3-1}"
provides_version="${version%-*}"
artwork="data/artwork/screensaver/nocturne"

if ! command -v package >/dev/null 2>&1; then
	echo "build.sh: the 'package' tool was not found. Run this on Haiku." >&2
	exit 1
fi

# Print each argument as an indented, quoted line for a licenses or copyrights block.
quoted_lines() {
	local line
	for line in "$@"; do
		printf '\t"%s"\n' "$line"
	done
}

# license_names DIR: the names of the license texts in DIR, one per argument line.
license_names() {
	local f
	for f in "$1"/*; do
		basename "$f"
	done
}

# write_package_info STAGE NAME SUMMARY DESCRIPTION REQUIRES LICENSES
write_package_info() {
	local stage="$1" name="$2" summary="$3" description="$4" requires="$5" licenses="$6"
	{
		printf 'name\t\t\t%s\n' "$name"
		printf 'version\t\t\t%s\n' "$version"
		printf 'architecture\t\tany\n'
		printf 'summary\t\t\t"%s"\n' "$summary"
		printf 'description\t\t"%s"\n' "$description"
		printf 'packager\t\t"Daniel Dreichlinger"\n'
		printf 'vendor\t\t\t"Nocturne project"\n'
		printf 'licenses {\n%s\n}\n' "$licenses"
		printf 'copyrights {\n%s\n}\n' "$(quoted_lines "The photographers named in CREDITS.txt")"
		printf 'urls {\n\t"https://github.com/danielonet/haiku-nocturn-desktop"\n}\n'
		printf 'provides {\n\t%s = %s\n}\n' "$name" "$provides_version"
		if [ -n "$requires" ]; then
			printf 'requires {\n\thaiku\n%s\n}\n' "$requires"
		else
			printf 'requires {\n\thaiku\n}\n'
		fi
	} > "$stage/.PackageInfo"
}

# build_images_package NAME SOURCE CREDITS_NAME SUMMARY DESCRIPTION REQUIRES
# Copies SOURCE/images/<Group>/*.jpg into the group folders, CREDITS.txt next
# to them under CREDITS_NAME, and the license texts and lists into the
# package's documentation folder.
build_images_package() {
	local name="$1" source="$2" credits_name="$3" summary="$4" description="$5" requires="$6"
	local stage="$here/build/stage-$name"
	local dest="$stage/$artwork"
	local docs="$stage/documentation/packages/$name"
	local group count=0

	if [ ! -f "$source/images/CREDITS.txt" ]; then
		echo "build.sh: $source/images is not built. Run make_images.py first." >&2
		exit 1
	fi

	rm -rf "$stage"
	mkdir -p "$dest" "$docs" "$stage/data/licenses"
	for group in "$source"/images/*/; do
		group="$(basename "$group")"
		mkdir -p "$dest/$group"
		cp "$source/images/$group"/*.jpg "$dest/$group/"
		count=$((count + $(ls "$source/images/$group"/*.jpg | wc -l)))
	done
	cp "$source/images/CREDITS.txt" "$dest/$credits_name"
	cp "$source/images/CREDITS.txt" "$source/README.txt" "$source/images.tsv" "$docs/"
	cp "$source"/licenses/* "$stage/data/licenses/"

	local licenses
	licenses="$(license_names "$source/licenses" | while read -r l; do quoted_lines "$l"; done)"
	write_package_info "$stage" "$name" "$summary" "$description" "$requires" "$licenses"

	local out="$here/build/$name-$version-any.hpkg"
	rm -f "$out"
	package create -C "$stage" "$out"
	echo "Built $out ($count photos)"
}

build_images_package nocturne_screensaver_images "$here" "CREDITS.txt" \
	"Night sky, lighthouse and winter forest photos for the Nocturne screen saver" \
	"60 photos from Wikimedia Commons, 12 for each group of the Nocturne screen saver: night sky, lighthouses, winter forest, rain and forest. They are installed in data/artwork/screensaver/nocturne, one folder per group, and can be used as wallpapers too. Credits are in CREDITS.txt next to them." \
	""

build_images_package nocturne_screensaver_extras "$extras" "CREDITS extension pack.txt" \
	"Extension pack: 60 more photos for the Nocturne screen saver" \
	"20 more photos from Wikimedia Commons for each group of the Nocturne screen saver, so each group has 32. Nocturne Settings lets you turn single photos on or off. Credits are in 'CREDITS extension pack.txt' next to them." \
	"$(printf '\tnocturne_screensaver_images >= %s\n' "$provides_version")"

echo
echo "Install with:"
echo "  pkgman install $here/build/nocturne_screensaver_images-$version-any.hpkg"
echo "Extension pack (optional):"
echo "  pkgman install $here/build/nocturne_screensaver_extras-$version-any.hpkg"
