#!/bin/sh
# Builds the Nocturne package, nocturne-VERSION-x86_64.hpkg, that installs the whole desktop
# look into /boot/system. Run it on Haiku (x86_64), from any folder:
#
#   sh packages/nocturne/build.sh [--test] [VERSION-REVISION]      (default 0.5-41)
#
# With --test every unit test runs first (scripts/ci/run-tests) and the build stops when one
# fails. The tests are never part of the package.
#
# The package is written to packages/nocturne/build. Open it, or run
# `pkgman install packages/nocturne/build/nocturne-VERSION-x86_64.hpkg`, then open Nocturne
# Settings: its welcome window turns Nocturne on. The package holds the same tree that
# install.sh puts in ~/config/non-packaged, so the programs find their files in either place.
set -e

root=$(cd "$(dirname "$0")/../.." && pwd)
cd "$root"
run_tests=0
if [ "$1" = "--test" ]; then
	run_tests=1
	shift
fi
version="${1:-0.5-41}"
if [ $run_tests -eq 1 ]; then
	sh scripts/ci/run-tests
fi
arch=$(getarch)
out="$root/packages/nocturne/build"
mkdir -p "$out"

built=$(mktemp -d "${TMPDIR:-/tmp}/nocturne-built.XXXXXX")
staging=$(mktemp -d "${TMPDIR:-/tmp}/nocturne-package.XXXXXX")
trap 'rm -rf "$built" "$staging"' EXIT

sh install.sh --build-only "$built"

mkdir -p "$staging/boot/post-install" "$staging/apps/Nocturne" "$staging/bin" "$staging/add-ons/decorators" \
	"$staging/add-ons/control_look" "$staging/add-ons/Screen Savers" \
	"$staging/data/Terminal/Themes" "$staging/data/Nocturne" "$staging/data/artwork/nocturne" \
	"$staging/data/artwork/screensaver/nocturne" "$staging/data/artwork/wallpaper/nocturne" \
	"$staging/data/deskbar/menu/Applications"

cp "$built/NocturneSettings" "$built/NocturneLauncher" "$built/NocturneDock" "$built/NocturneVitals" "$built/NocturneNetwork" "$built/NocturneUpdates" "$built/NocturneCalculator" "$built/NocturnePlayer" "$built/NocturneUninstall" "$built/NocturneDiskUsage" "$built/NocturneDepot" "$built/NocturneKeymap" "$built/NocturneFiles" "$built/NocturneFolderGuard" "$built/NocturneWatchdog" "$staging/apps/Nocturne/"
cp "$built/nocturne_apply" "$built/nocturne_look" "$built/nocturne_wallpaper" \
	"$built/nocturne_icons" "$built/nocturne_groups" "$built/nocturne_sysicons" scripts/nocturne_start scripts/nocturne_activate scripts/nocturne_upgrade scripts/nocturne_uninstall scripts/nocturne_purge scripts/nocturne_logs scripts/nocturne_desktop scripts/nocturne_tracker scripts/nocturne_extras "$staging/bin/"
cp "$built/NocturneDecorator" "$staging/add-ons/decorators/Nocturne"
cp "$built/NocturneControlLook" "$staging/add-ons/control_look/NocturneControlLook"
cp "$built/Nocturne" "$staging/add-ons/Screen Savers/Nocturne"
cp packages/nocturne_theme/terminal/* "$staging/data/Terminal/Themes/"
cp src/common/app-groups "$staging/data/Nocturne/"
mkdir -p "$staging/data/Nocturne/system-icons" "$staging/data/Nocturne/file-icons"
cp design/icons/system/*.hvif design/icons/folders/*.hvif "$staging/data/Nocturne/system-icons/"
cp design/icons/files/*.hvif design/icons/files/file-icons.tsv "$staging/data/Nocturne/file-icons/"
cp packages/nocturne_desktop/app-image.jpg design/assets/splash.png "$staging/data/artwork/nocturne/"
cp -R packages/nocturne_screensaver/images/. "$staging/data/artwork/screensaver/nocturne/"
cp packages/nocturne_desktop/wallpapers/*.jpg "$staging/data/artwork/wallpaper/nocturne/"
cp packages/nocturne_desktop/desktops/*.jpg "$staging/data/artwork/wallpaper/nocturne/"
cp packages/nocturne_desktop/desktops-renkuos/*.jpg "$staging/data/artwork/wallpaper/nocturne/"
ln -s ../../../../apps/Nocturne/NocturneSettings "$staging/data/deskbar/menu/Applications/Nocturne Settings"
ln -s ../../../../apps/Nocturne/NocturneNetwork "$staging/data/deskbar/menu/Applications/Nocturne Network"
ln -s ../../../../apps/Nocturne/NocturneUpdates "$staging/data/deskbar/menu/Applications/Nocturne Updates"
ln -s ../../../../apps/Nocturne/NocturneVitals "$staging/data/deskbar/menu/Applications/Nocturne Vitals"
ln -s ../../../../apps/Nocturne/NocturneCalculator "$staging/data/deskbar/menu/Applications/Nocturne Calculator"
ln -s ../../../../apps/Nocturne/NocturnePlayer "$staging/data/deskbar/menu/Applications/Nocturne Player"
ln -s ../../../../apps/Nocturne/NocturneDiskUsage "$staging/data/deskbar/menu/Applications/Nocturne Disk Usage"
ln -s ../../../../apps/Nocturne/NocturneDepot "$staging/data/deskbar/menu/Applications/Nocturne Depot"
ln -s ../../../../apps/Nocturne/NocturneKeymap "$staging/data/deskbar/menu/Applications/Nocturne Keymap"
ln -s ../../../../apps/Nocturne/NocturneFiles "$staging/data/deskbar/menu/Applications/Nocturne Files"
cp packages/nocturne/post-install.sh "$staging/boot/post-install/nocturne.sh"
chmod +x "$staging/bin/"* "$staging/apps/Nocturne/"* "$staging/boot/post-install/nocturne.sh"

cat > "$staging/.PackageInfo" <<INFO
name			nocturne
version			$version
architecture		$arch
summary			"A night look and layout for Haiku"
description		"Nocturne is a desktop look for Haiku: flat window tabs and controls, \
the Dark, Sepia and Dracula palettes, a launcher, a dock and top bar, a weather screen saver \
and one app, Nocturne Settings, for all of it. The first install turns Nocturne on by itself. \
Stock Haiku comes back from Nocturne Settings > Reset."
packager		"Daniel Dreichlinger"
vendor			"Nocturne"
copyrights {
	"2026 Nocturne contributors"
}
licenses {
	"MIT"
}
urls {
	"https://github.com/danielonet/haiku-nocturn-desktop"
}
provides {
	nocturne = $version
	app:NocturneSettings = $version
}
requires {
	haiku
}
post-install-scripts {
	"boot/post-install/nocturne.sh"
}
INFO

package="$out/nocturne-$version-$arch.hpkg"
rm -f "$package"
package create -C "$staging" "$package"
package list "$package" > /dev/null
# the release tarball has no scripts/ci
if [ -f scripts/ci/check-package ]; then
	sh scripts/ci/check-package "$package"
fi
echo "Built $package"
