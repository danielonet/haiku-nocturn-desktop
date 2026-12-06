#!/bin/bash
# Builds the nocturne_desktop package (.hpkg) on Haiku.
#
# The package holds no programs. Its "requires" list comes from apps.txt,
# so installing it makes pkgman fetch those apps from HaikuDepot.
#
#   ./build.sh                 build for this machine's architecture
#   ./build.sh 0.2-1           build a different version-revision
#
# Then install it with:
#   pkgman install build/nocturne_desktop-<version>-<arch>.hpkg

set -euo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
version="${1:-0.1-1}"
provides_version="${version%-*}"

if ! command -v package >/dev/null 2>&1; then
	echo "build.sh: the 'package' tool was not found. Run this on Haiku." >&2
	exit 1
fi

arch="$(getarch 2>/dev/null || uname -m)"
case "$arch" in
	x86_64) ;;
	*)
		echo "build.sh: Firefox for Haiku is only built for x86_64 (this is $arch)." >&2
		exit 1
		;;
esac

# Turn apps.txt into indented requires lines, skipping comments and blanks.
requires="$(sed -e 's/#.*//' -e 's/^[[:space:]]*//' -e 's/[[:space:]]*$//' \
	"$here/apps.txt" | awk 'NF { print "\t" $0 }')"
if [ -z "$requires" ]; then
	echo "build.sh: apps.txt lists no apps." >&2
	exit 1
fi

build="$here/build"
stage="$build/stage"
rm -rf "$stage"
mkdir -p "$stage/documentation/packages/nocturne_desktop"
cp "$here/README.txt" "$stage/documentation/packages/nocturne_desktop/README.txt"
cp "$here/apps.txt" "$stage/documentation/packages/nocturne_desktop/apps.txt"

# Fill in the template. awk handles the multi-line requires block.
REQUIRES="$requires" awk \
	-v version="$version" -v arch="$arch" -v pv="$provides_version" '
	{
		gsub(/@VERSION@/, version)
		gsub(/@ARCH@/, arch)
		gsub(/@PROVIDES_VERSION@/, pv)
		if ($0 == "@REQUIRES@") { print ENVIRON["REQUIRES"]; next }
		print
	}' "$here/PackageInfo.in" > "$stage/.PackageInfo"

out="$build/nocturne_desktop-$version-$arch.hpkg"
rm -f "$out"
package create -C "$stage" "$out"

echo "Built $out"
echo "Install with: pkgman install $out"
