#!/bin/bash
# Builds the Nocturne packages (.hpkg) on Haiku.
#
#   nocturne_wallpapers      the wallpapers in wallpapers/ (architecture "any")
#   nocturne_desktop         requires nocturne_wallpapers, the apps in apps.txt and
#                            the fonts in fonts.txt (installed with Nocturne)
#   nocturne_desktop_extras  requires nocturne_desktop plus the apps in extras.txt
#                            (optional, installed only on request)
#
#   ./build.sh                 build all three
#   ./build.sh 0.3-1           build a different version-revision
#
# Then install with:
#   pkgman install build/nocturne_wallpapers-<version>-any.hpkg \
#                  build/nocturne_desktop-<version>-<arch>.hpkg
#   pkgman install build/nocturne_desktop_extras-<version>-<arch>.hpkg   (optional)

set -euo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
version="${1:-0.3-1}"
provides_version="${version%-*}"

if ! command -v package >/dev/null 2>&1; then
	echo "build.sh: the 'package' tool was not found. Run this on Haiku." >&2
	exit 1
fi

arch="$(getarch 2>/dev/null || uname -m)"
case "$arch" in
	x86_64) ;;
	*)
		echo "build.sh: Firefox and LibreOffice for Haiku are only built for x86_64 (this is $arch)." >&2
		exit 1
		;;
esac

# Print a list file as indented requires lines, skipping comments and blanks.
list_requires() {
	sed -e 's/#.*//' -e 's/^[[:space:]]*//' -e 's/[[:space:]]*$//' "$1" \
		| awk 'NF { print "\t" $0 }'
}

# Print each argument as an indented, quoted line for a licenses or copyrights block.
quoted_lines() {
	local line
	for line in "$@"; do
		printf '\t"%s"\n' "$line"
	done
}

# write_package_info STAGE NAME ARCH SUMMARY DESCRIPTION REQUIRES LICENSES COPYRIGHTS
# Fills in PackageInfo.in. The values are inserted as plain text, so characters
# such as '&' in a summary come through unchanged.
write_package_info() {
	local stage="$1"
	NAME="$2" ARCH="$3" SUMMARY="$4" DESCRIPTION="$5" REQUIRES="$6" \
	LICENSES="$7" COPYRIGHTS="$8" VERSION="$version" PROVIDES_VERSION="$provides_version" \
	awk '
		function subst(s, token, value,    i) {
			while ((i = index(s, token)) > 0)
				s = substr(s, 1, i - 1) value substr(s, i + length(token))
			return s
		}
		{
			if ($0 == "@REQUIRES@") { if (ENVIRON["REQUIRES"] != "") print ENVIRON["REQUIRES"]; next }
			if ($0 == "@LICENSES@") { print ENVIRON["LICENSES"]; next }
			if ($0 == "@COPYRIGHTS@") { print ENVIRON["COPYRIGHTS"]; next }
			n = split("NAME VERSION ARCH PROVIDES_VERSION SUMMARY DESCRIPTION", keys, " ")
			for (k = 1; k <= n; k++)
				$0 = subst($0, "@" keys[k] "@", ENVIRON[keys[k]])
			print
		}' "$here/PackageInfo.in" > "$stage/.PackageInfo"
}

# create_package STAGE NAME ARCH
create_package() {
	local stage="$1" name="$2" pkg_arch="$3"
	local out="$here/build/$name-$version-$pkg_arch.hpkg"
	rm -f "$out"
	package create -C "$stage" "$out"
	echo "Built $out"
}

# build_app_package NAME SUMMARY DESCRIPTION REQUIRES LISTFILE...
# A package with no files of its own: it lists apps and fonts as requirements.
# Each list file is copied into the package's documentation folder.
build_app_package() {
	local name="$1" summary="$2" description="$3" requires="$4" list
	shift 4
	local stage="$here/build/stage-$name"
	local docs="$stage/documentation/packages/$name"

	if [ -z "$requires" ]; then
		echo "build.sh: $(basename "$1") lists no apps." >&2
		exit 1
	fi

	rm -rf "$stage"
	mkdir -p "$docs"
	cp "$here/README.txt" "$docs/README.txt"
	for list in "$@"; do
		cp "$list" "$docs/$(basename "$list")"
	done

	write_package_info "$stage" "$name" "$arch" "$summary" "$description" "$requires" \
		"$(quoted_lines "MIT")" "$(quoted_lines "2026 Daniel Dreichlinger")"
	create_package "$stage" "$name" "$arch"
}

# build_wallpapers_package
# Installs wallpapers/ to data/artwork/wallpaper/nocturne, the folder the
# Backgrounds preferences open first when choosing an image ("Other…").
build_wallpapers_package() {
	local name=nocturne_wallpapers
	local stage="$here/build/stage-$name"
	local walls="$stage/data/artwork/wallpaper/nocturne"
	local docs="$stage/documentation/packages/$name"

	if ! ls "$here"/wallpapers/*.jpg >/dev/null 2>&1; then
		echo "build.sh: wallpapers/ holds no images. Run make_wallpapers.py first." >&2
		exit 1
	fi

	rm -rf "$stage"
	mkdir -p "$walls" "$docs" "$stage/data/licenses"
	cp "$here"/wallpapers/*.jpg "$here/wallpapers/CREDITS.txt" "$walls/"
	cp "$here"/licenses/* "$stage/data/licenses/"
	cp "$here/wallpapers/CREDITS.txt" "$here/README.txt" "$here/wallpapers.tsv" "$docs/"

	write_package_info "$stage" "$name" any \
		"Dark space and Pepper&Carrot wallpapers for the Nocturne desktop" \
		"Twelve dark wallpapers: space images from ESA/Hubble, ESA/Webb and Unsplash, and Pepper&Carrot art by David Revoy. In Backgrounds, choose Image, then Other..., then open wallpaper and nocturne. Credits are in CREDITS.txt next to the images." \
		"" \
		"$(quoted_lines "CC-BY 4.0" "Unsplash License")" \
		"$(quoted_lines "David Revoy (Pepper&Carrot artwork)" \
			"NASA, ESA, CSA, STScI and the teams credited in CREDITS.txt" \
			"Brett Ritchie (photo, via Unsplash)")"
	create_package "$stage" "$name" any
}

build_wallpapers_package

build_app_package nocturne_desktop \
	"Nocturne desktop for Haiku: the look and its starter apps" \
	"Installs the apps, fonts and wallpapers that come with the Nocturne desktop. The lists are kept in apps.txt and fonts.txt in the project repository." \
	"$(printf '\tnocturne_wallpapers >= %s\n' "$provides_version"; list_requires "$here/apps.txt"; list_requires "$here/fonts.txt")" \
	"$here/apps.txt" "$here/fonts.txt"

build_app_package nocturne_desktop_extras \
	"Optional apps for the Nocturne desktop" \
	"Installs optional apps for the Nocturne desktop, such as LibreOffice. The list of apps is kept in extras.txt in the project repository." \
	"$(printf '\tnocturne_desktop >= %s\n' "$provides_version"; list_requires "$here/extras.txt")" \
	"$here/extras.txt"

echo
echo "Install with:"
echo "  pkgman install $here/build/nocturne_wallpapers-$version-any.hpkg $here/build/nocturne_desktop-$version-$arch.hpkg"
echo "Optional apps:"
echo "  pkgman install $here/build/nocturne_desktop_extras-$version-$arch.hpkg"
