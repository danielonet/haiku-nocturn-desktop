#!/bin/sh
# Runs when the package is installed. The first time (there are no Nocturne settings yet) it
# turns Nocturne on, so nobody has to find the button in Nocturne Settings. An update, or an
# install over an old one, restarts what runs so that the new programs are used; it keeps the
# settings, the stock look included.
# the package manager does not always set HOME, and the scripts it starts rely on it
HOME="${HOME:-/boot/home}"
export HOME
home="$HOME"
settings="$home/config/settings/Nocturne"
# Settings alone do not make an upgrade: nocturne_uninstall --keep-settings keeps them, but takes
# the start at login out of the boot script. Without that line this is a fresh install, with its
# wallpaper.
script=nocturne_activate
if [ -f "$settings/layout" ] \
	&& grep -q 'nocturne_start' "$home/config/settings/boot/UserBootscript" 2>/dev/null; then
	script=nocturne_upgrade
fi
[ -x "/boot/system/bin/$script" ] || exit 0
mkdir -p "$settings/logs"
# in the background: the package manager waits for this script, and this takes a while.
# The fonts are not required by the package, because not every Haiku release has them in its
# repositories; they are fetched when the repositories have them, and the Appearance page of
# Nocturne Settings offers them otherwise.
# The older install goes first, by the script that uninstalls it: what runs, the add-ons it loaded
# and an old copy under non-packaged. It does nothing when there is no older install.
# Full paths: the package manager starts this script with a PATH that has no sh or pkgman.
nohup /boot/system/bin/sh -c \
	"\"/boot/system/bin/nocturne_uninstall\" --old-install; \"/boot/system/bin/$script\"; \
	/boot/system/bin/pkgman install -y inter jetbrains_mono || true" \
	> "$settings/logs/$script.log" 2>&1 &
exit 0
