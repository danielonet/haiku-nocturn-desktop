#!/bin/sh
# Removes Nocturne completely and returns Haiku to its stock look (see scripts/nocturne_uninstall).
# Run it from the folder you installed from, or use the nocturne_uninstall tool directly.
here="$(cd "$(dirname "$0")" && pwd)"
if [ -x "$here/scripts/nocturne_uninstall" ]; then
	exec sh "$here/scripts/nocturne_uninstall" "$@"
fi
exec nocturne_uninstall "$@"
