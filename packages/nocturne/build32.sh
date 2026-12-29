#!/bin/sh
# Builds the two 32-bit Nocturne packages on a 32-bit Haiku (x86_gcc2h, the "hybrid"). Run it
# there, from any folder:
#
#   sh packages/nocturne/build32.sh [VERSION-REVISION]      (default 0.5-41)
#
# 32-bit Haiku runs two kinds of programs. app_server and the other system programs are built
# with the old gcc 2.95, and what app_server loads (the window look, the control look, the screen
# saver) has to be built with it too. The programs of Nocturne need a modern C++ compiler: they
# are built with the secondary architecture's gcc 13 (`setarch x86`). So there are two packages:
#
#   nocturne-VERSION-x86_gcc2.hpkg       the core: window look, control look, screen saver, the
#                                        tools and scripts that turn them on, artwork
#   nocturne_x86-VERSION-x86_gcc2.hpkg        the programs: dock and top bar, launcher, Settings, ...
#
# The core works alone (the stock Deskbar stays). The programs need the core. Both packages are
# written to packages/nocturne/build. The 64-bit package is made by build.sh, which this script
# does not touch.
set -e

root=$(cd "$(dirname "$0")/../.." && pwd)
cd "$root"
version="${1:-0.5-41}"
arch=$(getarch)
if [ "$arch" != "x86_gcc2" ]; then
	echo "build32.sh runs on the 32-bit Haiku (getarch says $arch)" >&2
	exit 1
fi
out="$root/packages/nocturne/build"
mkdir -p "$out"

for tool in gcc make package pkgman git; do
	command -v "$tool" > /dev/null || { echo "missing: $tool (install the development packages)" >&2; exit 1; }
done
[ -f /boot/system/develop/headers/freetype2/ft2build.h ] || pkgman install -y freetype_devel

built=$(mktemp -d "${TMPDIR:-/tmp}/nocturne-built.XXXXXX")
staging=$(mktemp -d "${TMPDIR:-/tmp}/nocturne-package.XXXXXX")
staging_apps=$(mktemp -d "${TMPDIR:-/tmp}/nocturne-apps.XXXXXX")
trap 'rm -rf "$built" "$staging" "$staging_apps"' EXIT

log() { echo "== $*"; }

# app_server's headers, for the window look. They have to be the ones of the app_server that is
# running, so they come from Haiku's source as the build of the 64-bit package does it.
hs="${NOCTURNE_HAIKU_SRC:-$HOME/.cache/nocturne/haiku-src}"
if [ ! -f "$hs/src/servers/app/decorator/TabDecorator.h" ] \
		|| [ ! -f "$hs/headers/libs/agg/agg_trans_affine.h" ]; then
	log "Fetching app_server's headers (about 20 MB, sparse)"
	rm -rf "$hs"; mkdir -p "$hs"
	( cd "$hs" && git init -q && git remote add origin https://github.com/haiku/haiku \
		&& git config core.sparseCheckout true && git sparse-checkout init --cone \
		&& git sparse-checkout set headers/private src/servers/app headers/libs/agg \
		&& git fetch -q --depth 1 --filter=blob:none origin HEAD && git checkout -q FETCH_HEAD )
fi

# --- the core, with gcc 2.95 --------------------------------------------------------------
# The old gcc has no -iquote and no -lstdc++: "-I-" keeps app_server's folder (which has a
# Window.h of its own) out of the search for <Window.h>.
private=/boot/system/develop/headers/private
common="-O2 -fno-omit-frame-pointer -Wall -Wno-multichar -I$root/src/common \
	-I$private/interface -I$private/shared -I$private -I$private/bluetooth"

log "Core: the tools"
cd "$root/src/apply"
g++ $common -o "$built/nocturne_look" nocturne_look.cpp LookArguments.cpp \
	../common/NocturneSettings.cpp -lbe
g++ $common -o "$built/nocturne_apply" nocturne_apply.cpp ApplyArguments.cpp \
	../common/NocturnePalette.cpp ../common/NocturneSettings.cpp ../common/NocturneFonts.cpp \
	../common/NocturneWeather.cpp ../common/NocturneWeatherParse.cpp \
	../common/NocturneTerminal.cpp ../common/NocturneSystemIcons.cpp -lbe
g++ $common -I/boot/system/develop/headers/os -o "$built/nocturne_wallpaper" \
	nocturne_wallpaper.cpp WallpaperInfo.cpp -lbe
g++ $common -o "$built/nocturne_icons" nocturne_icons.cpp IconBackup.cpp IconLayout.cpp \
	PoseInfo.cpp -lbe
g++ $common -o "$built/nocturne_groups" nocturne_groups.cpp ../common/NocturneApps.cpp \
	../common/NocturneSettings.cpp ../common/NocturneSystemIcons.cpp -lbe -ltracker
g++ $common -o "$built/nocturne_sysicons" nocturne_sysicons.cpp ../common/NocturneSystemIcons.cpp \
	../common/NocturneFileIcons.cpp ../common/NocturneFileIconTable.cpp \
	../common/NocturneSettings.cpp -lbe

log "Core: the window look"
cd "$root/src/decorator"
g++ -O2 -fPIC -shared -Wno-multichar -I"$root/src/common" -I. -I"$hs/src/servers/app" -I- \
	-I"$hs/headers/private" -idirafter "$hs/src/servers/app" \
	-idirafter "$hs/src/servers/app/decorator" -idirafter "$hs/src/servers/app/drawing" \
	-idirafter "$hs/src/servers/app/drawing/Painter" -idirafter "$hs/src/servers/app/font" \
	-idirafter "$hs/src/servers/app/stackandtile" -I"$hs/headers/private/app" \
	-I"$hs/headers/private/shared" -I"$hs/headers/private/interface" \
	-I"$hs/headers/private/graphics" -I"$hs/headers/libs/agg" \
	-I/boot/system/develop/headers/freetype2 -I$private/app -I$private/shared \
	-o "$built/NocturneDecorator" NocturneDecorator.cpp AppIconCache.cpp \
	/boot/system/servers/app_server -lbe

log "Core: the control look"
cd "$root/src/controllook"
g++ -O2 -fPIC -shared -Wno-multichar -I$private/interface -I$private/shared \
	-o "$built/NocturneControlLook" NocturneControlLook.cpp -lbe

log "Core: the screen saver"
cd "$root/src/screensaver"
g++ $common -fPIC -shared -o "$built/Nocturne" NocturneSaver.cpp UnlockDialog.cpp \
	UnlockLayout.cpp UnlockPainter.cpp ../common/Keymaps.cpp ../common/NocturneDrawing.cpp \
	../common/NocturneSettings.cpp ../common/NocturneWeather.cpp \
	../common/NocturneWeatherParse.cpp -lbe -lscreensaver -ltranslation

# --- the programs, with the secondary architecture's gcc 13 -------------------------------
cd "$root"
apps="settings launcher dock vitals network updates calculator player diskusage depot keymap files folderguard watchdog uninstall"
for app in $apps; do
	log "Programs: $app"
	( cd "$root/src/$app" && ROOT="$root" DEVLIB=/boot/system/develop/lib/x86 setarch x86 make -s )
done
cd "$root"
app_files="src/settings/NocturneSettings src/launcher/NocturneLauncher src/dock/NocturneDock \
src/vitals/Vitals src/network/NocturneNetwork src/updates/NocturneUpdates \
src/calculator/NocturneCalculator src/player/NocturnePlayer src/uninstall/NocturneUninstall \
src/diskusage/NocturneDiskUsage src/depot/NocturneDepot src/keymap/NocturneKeymap \
src/files/NocturneFiles src/folderguard/NocturneFolderGuard src/watchdog/NocturneWatchdog"

# --- the core package ---------------------------------------------------------------------
log "Packages"
mkdir -p "$staging/boot/post-install" "$staging/bin" "$staging/add-ons/decorators" \
	"$staging/add-ons/control_look" "$staging/add-ons/Screen Savers" \
	"$staging/data/Terminal/Themes" "$staging/data/Nocturne" "$staging/data/artwork/nocturne" \
	"$staging/data/artwork/screensaver/nocturne" "$staging/data/artwork/wallpaper/nocturne"

cp "$built/nocturne_apply" "$built/nocturne_look" "$built/nocturne_wallpaper" \
	"$built/nocturne_icons" "$built/nocturne_groups" "$built/nocturne_sysicons" \
	scripts/nocturne_start scripts/nocturne_activate scripts/nocturne_upgrade \
	scripts/nocturne_uninstall scripts/nocturne_purge scripts/nocturne_logs \
	scripts/nocturne_desktop scripts/nocturne_tracker scripts/nocturne_extras "$staging/bin/"
cp "$built/NocturneDecorator" "$staging/add-ons/decorators/Nocturne"
cp "$built/NocturneControlLook" "$staging/add-ons/control_look/NocturneControlLook"
cp "$built/Nocturne" "$staging/add-ons/Screen Savers/Nocturne"
cp packages/nocturne_theme/terminal/* "$staging/data/Terminal/Themes/"
cp src/common/app-groups "$staging/data/Nocturne/"
mkdir -p "$staging/data/Nocturne/system-icons" "$staging/data/Nocturne/file-icons"
cp design/icons/system/*.hvif design/icons/folders/*.hvif "$staging/data/Nocturne/system-icons/"
cp design/icons/files/*.hvif design/icons/files/file-icons.tsv "$staging/data/Nocturne/file-icons/"
cp packages/nocturne_desktop/app-image.jpg design/assets/splash.png \
	"$staging/data/artwork/nocturne/"
cp -R packages/nocturne_screensaver/images/. "$staging/data/artwork/screensaver/nocturne/"
cp packages/nocturne_desktop/wallpapers/*.jpg "$staging/data/artwork/wallpaper/nocturne/"
cp packages/nocturne_desktop/desktops/*.jpg "$staging/data/artwork/wallpaper/nocturne/"
cp packages/nocturne_desktop/desktops-renkuos/*.jpg "$staging/data/artwork/wallpaper/nocturne/"
cp packages/nocturne/post-install.sh "$staging/boot/post-install/nocturne.sh"
chmod +x "$staging/bin/"* "$staging/boot/post-install/nocturne.sh"

cat > "$staging/.PackageInfo" <<INFO
name			nocturne
version			$version
architecture		x86_gcc2
summary			"A night look for 32-bit Haiku: window look, controls, palettes, screen saver"
description		"The core of Nocturne for 32-bit Haiku (the gcc 2 hybrid): flat window tabs and \
controls, the Dark, Sepia and Dracula palettes and the weather screen saver. The stock Deskbar \
stays. The dock and top bar, the launcher and Nocturne Settings are in the package \
nocturne_x86."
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
}
requires {
	haiku
}
post-install-scripts {
	"boot/post-install/nocturne.sh"
}
INFO

# --- the programs package -----------------------------------------------------------------
mkdir -p "$staging_apps/apps/Nocturne" "$staging_apps/data/deskbar/menu/Applications"
for file in $app_files; do
	cp "$file" "$staging_apps/apps/Nocturne/"
done
chmod +x "$staging_apps/apps/Nocturne/"*
mkdir -p "$staging_apps/boot/post-install"
cp packages/nocturne/post-install-programs.sh "$staging_apps/boot/post-install/nocturne_x86.sh"
chmod +x "$staging_apps/boot/post-install/nocturne_x86.sh"
menu="$staging_apps/data/deskbar/menu/Applications"
ln -s ../../../../apps/Nocturne/NocturneSettings "$menu/Nocturne Settings"
ln -s ../../../../apps/Nocturne/NocturneNetwork "$menu/Nocturne Network"
ln -s ../../../../apps/Nocturne/NocturneUpdates "$menu/Nocturne Updates"
ln -s ../../../../apps/Nocturne/Vitals "$menu/Vitals"
ln -s ../../../../apps/Nocturne/NocturneCalculator "$menu/Nocturne Calculator"
ln -s ../../../../apps/Nocturne/NocturnePlayer "$menu/Nocturne Player"
ln -s ../../../../apps/Nocturne/NocturneDiskUsage "$menu/Nocturne Disk Usage"
ln -s ../../../../apps/Nocturne/NocturneDepot "$menu/Nocturne Depot"
ln -s ../../../../apps/Nocturne/NocturneKeymap "$menu/Nocturne Keymap"
ln -s ../../../../apps/Nocturne/NocturneFiles "$menu/Nocturne Files"

cat > "$staging_apps/.PackageInfo" <<INFO
name			nocturne_x86
version			$version
architecture		x86_gcc2
summary			"The programs of Nocturne for 32-bit Haiku"
description		"The dock and top bar, the launcher, Nocturne Settings and the other programs of \
Nocturne, built for the secondary 32-bit architecture of Haiku. They need the package nocturne \
(the core) of the same version."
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
	nocturne_x86 = $version
	app:NocturneSettings = $version
}
requires {
	haiku_x86
	nocturne == $version
}
post-install-scripts {
	"boot/post-install/nocturne_x86.sh"
}
INFO

core="$out/nocturne-$version-x86_gcc2.hpkg"
programs="$out/nocturne_x86-$version-x86_gcc2.hpkg"
rm -f "$core" "$programs"
package create -C "$staging" "$core"
package create -C "$staging_apps" "$programs"

# what must be in each package, and nothing that belongs to the tests or the build
check() {
	listing=$(package list -p "$1") || exit 1
	shift
	failed=0
	for required in "$@"; do
		if ! printf '%s\n' "$listing" | grep -q -F -x -e "$required"; then
			echo "missing from the package: $required"
			failed=1
		fi
	done
	unwanted=$(printf '%s\n' "$listing" \
		| grep -E -i '(Test$|Test\.|\.cpp$|\.h$|\.o$|\.rsrc$|\.rdef$|/build/|\.log$|\.git)' || true)
	if [ -n "$unwanted" ]; then
		echo "files that do not belong in the package:"
		printf '%s\n' "$unwanted"
		failed=1
	fi
	[ $failed -eq 0 ] || { echo "Package check failed." >&2; exit 1; }
}
check "$core" add-ons/decorators/Nocturne add-ons/control_look/NocturneControlLook \
	"add-ons/Screen Savers/Nocturne" bin/nocturne_apply bin/nocturne_look bin/nocturne_start \
	boot/post-install/nocturne.sh
check "$programs" apps/Nocturne/NocturneSettings apps/Nocturne/NocturneDock \
	apps/Nocturne/NocturneLauncher apps/Nocturne/Vitals apps/Nocturne/NocturneFiles \
	boot/post-install/nocturne_x86.sh

echo "Built $core"
echo "Built $programs"
