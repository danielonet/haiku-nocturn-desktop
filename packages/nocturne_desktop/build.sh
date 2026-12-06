#!/bin/bash
# Builds the Nocturne app packages (.hpkg) on Haiku.
#
# Two packages, neither holding programs of its own:
#   nocturne_desktop         requires the apps in apps.txt (installed with Nocturne)
#   nocturne_desktop_extras  requires nocturne_desktop plus the apps in extras.txt
#                            (optional, installed only on request)
#
#   ./build.sh                 build both for this machine's architecture
#   ./build.sh 0.2-1           build a different version-revision
#
# Then install with:
#   pkgman install build/nocturne_desktop-<version>-<arch>.hpkg
#   pkgman install build/nocturne_desktop_extras-<version>-<arch>.hpkg   (optional)

set -euo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
version="${1:-0.2-1}"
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

# build_package NAME SUMMARY DESCRIPTION REQUIRES LISTFILE
build_package() {
	local name="$1" summary="$2" description="$3" requires="$4" list="$5"
	local stage="$here/build/stage-$name"
	local docs="$stage/documentation/packages/$name"

	if [ -z "$requires" ]; then
		echo "build.sh: $(basename "$list") lists no apps." >&2
		exit 1
	fi

	rm -rf "$stage"
	mkdir -p "$docs"
	cp "$here/README.txt" "$docs/README.txt"
	cp "$list" "$docs/$(basename "$list")"

	# Fill in the template. awk handles the multi-line requires block.
	REQUIRES="$requires" awk -v name="$name" -v version="$version" \
		-v arch="$arch" -v pv="$provides_version" \
		-v summary="$summary" -v description="$description" '
		{
			gsub(/@NAME@/, name)
			gsub(/@VERSION@/, version)
			gsub(/@ARCH@/, arch)
			gsub(/@PROVIDES_VERSION@/, pv)
			gsub(/@SUMMARY@/, summary)
			gsub(/@DESCRIPTION@/, description)
			if ($0 == "@REQUIRES@") { print ENVIRON["REQUIRES"]; next }
			print
		}' "$here/PackageInfo.in" > "$stage/.PackageInfo"

	local out="$here/build/$name-$version-$arch.hpkg"
	rm -f "$out"
	package create -C "$stage" "$out"
	echo "Built $out"
}

build_package nocturne_desktop \
	"Nocturne desktop for Haiku: the look and its starter apps" \
	"Installs the apps that come with the Nocturne desktop. The list of apps is kept in apps.txt in the project repository." \
	"$(list_requires "$here/apps.txt")" \
	"$here/apps.txt"

build_package nocturne_desktop_extras \
	"Optional apps for the Nocturne desktop" \
	"Installs optional apps for the Nocturne desktop, such as LibreOffice. The list of apps is kept in extras.txt in the project repository." \
	"$(printf '\tnocturne_desktop >= %s\n' "$provides_version"; list_requires "$here/extras.txt")" \
	"$here/extras.txt"

echo
echo "Install with:"
echo "  pkgman install $here/build/nocturne_desktop-$version-$arch.hpkg"
echo "Optional apps:"
echo "  pkgman install $here/build/nocturne_desktop_extras-$version-$arch.hpkg"
