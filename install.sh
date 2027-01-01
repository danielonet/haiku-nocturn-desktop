#!/bin/sh
# Nocturne installer. Run it on Haiku or RenkuOS (x86_64) from the repository folder:
#
#   ./install.sh                  build everything and install it for this user
#   ./install.sh --keep-deskbar   same, but keep the Deskbar (no dock at login)
#   ./install.sh --prebuilt DIR   install binaries already built into DIR (from ./install.sh --build-only DIR)
#   ./install.sh --build-only DIR build into DIR, install nothing
#   ./install.sh --extras         also install the 60-photo screen saver extension pack, and run
#                                 nocturne_extras (Node.js, the Claude command line tool, Firefox)
#   ./install.sh --no-activate    install, but do not switch the desktop to Nocturne yet
#   ./install.sh --no-wallpaper   do not change the desktop background
#
# In the release download (nocturne-<version>-x86_64.tar.gz) the binaries are already built
# in ./prebuilt, so ./install.sh needs no compiler.
#
# It installs, for the current user only, into ~/config/non-packaged: the window
# decorator, the control look, the screen saver, the apps (Nocturne Settings,
# Launcher, Dock) and tools, plus Terminal themes, wallpapers and screen saver
# photos. It installs the Inter and JetBrains Mono fonts with pkgman.
# Nothing under /boot/system is touched. ./uninstall.sh reverses all of it.
set -e

here="$(cd "$(dirname "$0")" && pwd)"
conf="$HOME/config"
np="$conf/non-packaged"
log() { printf '\n== %s\n' "$*"; }

prebuilt=""; build_only=""; keep_deskbar=0; extras=0; activate=1; wallpaper=1
while [ $# -gt 0 ]; do
	case "$1" in
		--prebuilt) prebuilt="$2"; shift ;;
		--build-only) build_only="$2"; shift ;;
		--keep-deskbar) keep_deskbar=1 ;;
		--extras) extras=1 ;;
		--no-activate) activate=0 ;;
		--no-wallpaper) wallpaper=0 ;;
		-h|--help) sed -n '2,16p' "$0"; exit 0 ;;
		*) echo "unknown option: $1" >&2; exit 1 ;;
	esac
	shift
done

# the release download carries the binaries in a prebuilt folder next to this script
[ -z "$prebuilt" ] && [ -z "$build_only" ] && [ -d "$here/prebuilt" ] && prebuilt="$here/prebuilt"

[ "$(uname -s)" = "Haiku" ] || { echo "Nocturne installs on Haiku and RenkuOS only." >&2; exit 1; }
[ "$(uname -m)" = "x86_64" ] || echo "warning: only x86_64 has been tested" >&2

# ------------------------------------------------------------------ build
build_dir="${build_only:-${prebuilt:-$here/build}}"
if [ -z "$prebuilt" ]; then
	log "Checking the build tools"
	for tool in g++ make git; do
		command -v $tool >/dev/null || { echo "missing $tool: pkgman install gcc make git" >&2; exit 1; }
	done
	[ -d /boot/system/develop/headers/private/interface ] || pkgman install -y haiku_devel
	[ -f /boot/system/develop/headers/freetype2/ft2build.h ] || pkgman install -y freetype_devel

	mkdir -p "$build_dir"
	# The decorator needs app_server's headers, which haiku_devel does not ship. RenkuOS, a fork
	# of Haiku, has an app_server of its own, so there they come from its source; its folder in
	# the system's data folder is what tells the two apart.
	if [ -d /boot/system/data/renkuos ]; then
		flavor=RenkuOS; remote=https://github.com/idumych/Source; cache=renkuos-src
	else
		flavor=Haiku; remote=https://github.com/haiku/haiku; cache=haiku-src
	fi
	hs="${NOCTURNE_HAIKU_SRC:-$HOME/.cache/nocturne/$cache}"
	# the AGG headers too: a copy that has the decorator headers but not these does not build
	if [ ! -f "$hs/src/servers/app/decorator/TabDecorator.h" ] \
			|| [ ! -f "$hs/headers/libs/agg/agg_trans_affine.h" ]; then
		log "Fetching $flavor's app_server headers (about 20 MB, sparse)"
		rm -rf "$hs"; mkdir -p "$hs"
		( cd "$hs" && git init -q && git remote add origin "$remote" \
			&& git config core.sparseCheckout true && git sparse-checkout init --cone \
			&& git sparse-checkout set headers/private src/servers/app headers/libs/agg \
			&& git fetch -q --depth 1 --filter=blob:none origin HEAD && git checkout -q FETCH_HEAD )
	fi

	# an app that is running while its file is rebuilt and replaced can crash
	hey application/x-vnd.Nocturne-Settings quit >/dev/null 2>&1 || true
	hey application/x-vnd.Nocturne-Launcher quit >/dev/null 2>&1 || true

	log "Building"
	R="$here"
	( cd "$R/src/apply" && ROOT="$R" make -s )
	( cd "$R/src/decorator" && ROOT="$R" HS="$hs" make -s NocturneDecorator )
	( cd "$R/src/controllook" && ROOT="$R" make -s )
	( cd "$R/src/screensaver" && ROOT="$R" make -s )
	( cd "$R/src/settings" && ROOT="$R" make -s )
	( cd "$R/src/launcher" && ROOT="$R" make -s )
	( cd "$R/src/dock" && ROOT="$R" make -s )
	( cd "$R/src/vitals" && ROOT="$R" make -s )
	( cd "$R/src/network" && ROOT="$R" make -s )
	( cd "$R/src/updates" && ROOT="$R" make -s )
	( cd "$R/src/calculator" && ROOT="$R" make -s )
	( cd "$R/src/player" && ROOT="$R" make -s )
	( cd "$R/src/diskusage" && ROOT="$R" make -s )
	( cd "$R/src/depot" && ROOT="$R" make -s )
	( cd "$R/src/keymap" && ROOT="$R" make -s )
	( cd "$R/src/files" && ROOT="$R" make -s )
	( cd "$R/src/folderguard" && ROOT="$R" make -s )
	( cd "$R/src/watchdog" && ROOT="$R" make -s )
	( cd "$R/src/uninstall" && ROOT="$R" make -s )
	cp "$R/src/apply/nocturne_apply" "$R/src/apply/nocturne_look" "$R/src/apply/nocturne_wallpaper" "$R/src/apply/nocturne_icons" "$R/src/apply/nocturne_groups" "$R/src/apply/nocturne_sysicons" \
		"$R/src/decorator/NocturneDecorator" \
		"$R/src/controllook/NocturneControlLook" "$R/src/screensaver/Nocturne" \
		"$R/src/settings/NocturneSettings" "$R/src/launcher/NocturneLauncher" \
		"$R/src/dock/NocturneDock" "$R/src/vitals/NocturneVitals" "$R/src/network/NocturneNetwork" "$R/src/updates/NocturneUpdates" "$R/src/calculator/NocturneCalculator" "$R/src/player/NocturnePlayer" "$R/src/uninstall/NocturneUninstall" "$R/src/diskusage/NocturneDiskUsage" "$R/src/depot/NocturneDepot" "$R/src/keymap/NocturneKeymap" "$R/src/files/NocturneFiles" "$R/src/folderguard/NocturneFolderGuard" "$R/src/watchdog/NocturneWatchdog" "$build_dir/"
fi
[ -n "$build_only" ] && { echo "Built into $build_dir"; exit 0; }

# ---------------------------------------------------------------- install
log "Installing the tools and apps"
mkdir -p "$np/bin" "$np/apps/Nocturne" "$np/add-ons/decorators" "$np/add-ons/control_look" \
	"$np/add-ons/Screen Savers"
cp "$build_dir/nocturne_apply" "$build_dir/nocturne_look" "$build_dir/nocturne_wallpaper" "$build_dir/nocturne_icons" "$build_dir/nocturne_groups" "$build_dir/nocturne_sysicons" \
	"$here/scripts/nocturne_start" "$here/scripts/nocturne_uninstall" \
	"$here/scripts/nocturne_purge" "$here/scripts/nocturne_logs" "$here/scripts/nocturne_desktop" "$here/scripts/nocturne_tracker" "$here/scripts/nocturne_extras" "$np/bin/"
chmod +x "$np/bin/nocturne_start" "$np/bin/nocturne_uninstall" "$np/bin/nocturne_purge" \
	"$np/bin/nocturne_logs" "$np/bin/nocturne_desktop" "$np/bin/nocturne_tracker" "$np/bin/nocturne_extras"
# the older name of NocturneVitals
rm -f "$np/apps/Nocturne/Vitals"
for app in NocturneSettings NocturneLauncher NocturneDock NocturneVitals NocturneNetwork NocturneUpdates NocturneCalculator NocturnePlayer NocturneUninstall NocturneDiskUsage NocturneDepot NocturneKeymap NocturneFiles NocturneFolderGuard NocturneWatchdog; do
	rm -f "$np/apps/Nocturne/$app"; cp "$build_dir/$app" "$np/apps/Nocturne/$app"
done
# a copy that went through tar has lost its attributes (icon, signature); the dock must not
# be mimeset, it shares the Deskbar's signature
for app in NocturneSettings NocturneLauncher NocturneVitals NocturneNetwork NocturneUpdates NocturneCalculator NocturnePlayer NocturneUninstall NocturneDiskUsage NocturneDepot NocturneKeymap NocturneFiles NocturneFolderGuard NocturneWatchdog; do
	mimeset -f "$np/apps/Nocturne/$app" >/dev/null 2>&1 || true
done

log "Installing the decorator, control look and screen saver"
# Never overwrite an add-on app_server has loaded: switch away first, replace, switch back.
was_nocturne=0
if [ -f "$conf/settings/Nocturne/appearance" ] && grep -q '^look=nocturne' "$conf/settings/Nocturne/appearance"; then
	was_nocturne=1
	"$np/bin/nocturne_look" decorator Default >/dev/null 2>&1 || true
fi
rm -f "$np/add-ons/decorators/Nocturne";  cp "$build_dir/NocturneDecorator" "$np/add-ons/decorators/Nocturne"
rm -f "$np/add-ons/control_look/NocturneControlLook"; cp "$build_dir/NocturneControlLook" "$np/add-ons/control_look/NocturneControlLook"
rm -f "$np/add-ons/Screen Savers/Nocturne"; cp "$build_dir/Nocturne" "$np/add-ons/Screen Savers/Nocturne"
[ "$was_nocturne" = 1 ] && "$np/bin/nocturne_look" decorator Nocturne >/dev/null 2>&1 || true

log "Installing Terminal themes"
mkdir -p "$np/data/Terminal/Themes"
cp "$here/packages/nocturne_theme/terminal/"* "$np/data/Terminal/Themes/"
mkdir -p "$np/data/Nocturne"
cp "$here/src/common/app-groups" "$np/data/Nocturne/"
mkdir -p "$np/data/Nocturne/system-icons" "$np/data/Nocturne/file-icons"
cp "$here/design/icons/system/"*.hvif "$here/design/icons/folders/"*.hvif "$np/data/Nocturne/system-icons/"
cp "$here/design/icons/files/"*.hvif "$here/design/icons/files/file-icons.tsv" "$np/data/Nocturne/file-icons/"

log "Installing screen saver photos"
sd="$np/data/artwork/screensaver/nocturne"
mkdir -p "$sd"
cp -R "$here/packages/nocturne_screensaver/images/." "$sd/"
[ "$extras" = 1 ] && cp -R "$here/packages/nocturne_screensaver_extras/images/." "$sd/"
[ "$extras" = 1 ] && "$np/bin/nocturne_extras"

log "Installing wallpapers"
mkdir -p "$np/data/artwork/nocturne"
cp "$here/packages/nocturne_desktop/app-image.jpg" "$here/design/assets/splash.png" "$np/data/artwork/nocturne/"
mkdir -p "$np/data/artwork/wallpaper/nocturne"
cp "$here/packages/nocturne_desktop/wallpapers/"*.jpg "$np/data/artwork/wallpaper/nocturne/" 2>/dev/null || true
cp "$here/packages/nocturne_desktop/desktops/"*.jpg "$np/data/artwork/wallpaper/nocturne/" 2>/dev/null || true
cp "$here/packages/nocturne_desktop/desktops-renkuos/"*.jpg "$np/data/artwork/wallpaper/nocturne/" 2>/dev/null || true

log "Installing fonts (Inter, JetBrains Mono)"
pkgman install -y inter jetbrains_mono || echo "fonts not installed; the Appearance page will offer them later"

"$np/bin/nocturne_desktop" apply "$np/apps/Nocturne"

log "Starting Nocturne at login"
ub="$conf/settings/boot/UserBootscript"
mkdir -p "$conf/settings/boot"
touch "$ub"
if ! grep -q '# >>> nocturne' "$ub"; then
	{ echo; echo '# >>> nocturne (installed by Nocturne install.sh)'
	  echo '"$HOME/config/non-packaged/bin/nocturne_start" &'
	  echo '# <<< nocturne'; } >> "$ub"
fi
mkdir -p "$conf/settings/Nocturne"
if [ "$keep_deskbar" = 1 ]; then
	printf '# Nocturne settings. Edit with Nocturne Settings.\nmode=deskbar\n' > "$conf/settings/Nocturne/layout"
elif [ ! -f "$conf/settings/Nocturne/layout" ]; then
	printf '# Nocturne settings. Edit with Nocturne Settings.\nmode=dock\n' > "$conf/settings/Nocturne/layout"
fi

# ----------------------------------------------------------------- switch
if [ "$activate" = 1 ]; then
	log "Switching the desktop to Nocturne (dark)"
	"$np/bin/nocturne_apply" dark
	"$np/bin/nocturne_apply" fonts 0 || true
	"$np/bin/nocturne_look" nocturne || log "The Nocturne look could not be set completely"
	if [ "$wallpaper" = 1 ]; then
		dir="$np/data/artwork/wallpaper/nocturne"
		# RenkuOS starts with the "(RenkuOS)" pictures, Haiku with the plain ones
		suffix=""
		[ -d /boot/system/data/renkuos ] && suffix=" (RenkuOS)"
		[ -f "$dir/Nocturne Desktop 1 - Relief$suffix.jpg" ] || suffix=""
		"$np/bin/nocturne_wallpaper" "$dir/Nocturne Desktop 1 - Relief$suffix.jpg" \
			"$dir/Nocturne Desktop 2 - Drift$suffix.jpg" \
			"$dir/Nocturne Desktop 3 - Veins$suffix.jpg" \
			"$dir/Nocturne Desktop 4 - Sprout$suffix.jpg" || true
	fi
	"$np/bin/nocturne_start"
	# the icons go clear of the top bar and the dock, so the dock has to be running
	sleep 3
	"$np/bin/nocturne_icons" || true
	"$np/bin/nocturne_sysicons" || true
fi

cat <<DONE

Nocturne is installed.
  Settings:  $np/apps/Nocturne/NocturneSettings
  Launcher:  run $np/apps/Nocturne/NocturneLauncher (bind it to Alt+Space in Shortcuts)
  Screen saver: pick "Nocturne" in the ScreenSaver preferences
  Terminal: follows the palette and the font set (new Terminal windows); the themes "Nocturne Dark" and "Nocturne Sepia" are also in Terminal > Settings
  Back to stock Haiku: ./uninstall.sh   (or Nocturne Settings > Reset > Stock Haiku)
DONE
