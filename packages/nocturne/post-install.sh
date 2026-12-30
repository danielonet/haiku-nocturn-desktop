#!/bin/sh
# Runs when the package is installed. The first time (there are no Nocturne settings yet) it
# turns Nocturne on, so nobody has to find the button in Nocturne Settings. An update, or an
# install over an old one, restarts what runs so that the new programs are used; it keeps the
# settings, the stock look included.
# the package manager does not always set HOME, and the scripts it starts rely on it
HOME="${HOME:-/boot/home}"
export HOME
PATH="/boot/system/bin:$PATH"
export PATH
home="$HOME"
settings="$home/config/settings/Nocturne"
# The package can be installed for the system or for the home folder.
bin=/boot/system/bin
[ -x "$bin/nocturne_activate" ] || bin="$home/config/bin"
# A package for the system replaces an older one in the home folder, which would otherwise stay
# beside it with a second set of programs. A newer one is left alone.
if [ "$bin" = /boot/system/bin ]; then
	newest="$(cd /boot/system/packages && ls nocturne-[0-9]*.hpkg 2>/dev/null | sort -V | tail -1)"
	for package in "$home"/config/packages/nocturne-[0-9]*.hpkg; do
		[ -f "$package" ] && [ -n "$newest" ] || continue
		last="$(printf '%s\n%s\n' "${package##*/}" "$newest" | sort -V | tail -1)"
		[ "$last" = "$newest" ] && rm -f "$package"
	done
fi
# "look" is saved once the window look was set, to Nocturne or to stock. Without it Nocturne was
# never turned on, or that stopped halfway, so it is turned on now.
script=nocturne_activate
grep -q '^look=' "$settings/appearance" 2>/dev/null && script=nocturne_upgrade
mkdir -p "$settings/logs"
if [ ! -x "$bin/$script" ]; then
	echo "post-install: $script was not found in /boot/system/bin or $home/config/bin" \
		> "$settings/logs/$script.log"
	exit 0
fi
# in the background: the package manager waits for this script, and this takes a while.
# The fonts are not required by the package, because not every Haiku release has them in its
# repositories; they are fetched when the repositories have them, and the Appearance page of
# Nocturne Settings offers them otherwise.
# Full paths: the package manager starts this script with a PATH that has no sh or pkgman.
nohup /boot/system/bin/sh -c \
	"\"$bin/$script\"; /boot/system/bin/pkgman install -y inter jetbrains_mono || true" \
	> "$settings/logs/$script.log" 2>&1 &
exit 0
