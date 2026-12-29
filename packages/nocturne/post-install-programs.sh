#!/bin/sh
# Runs when the programs package of the 32-bit build is installed. The core package alone has no
# dock and keeps the stock Deskbar, and it marks the layout file "core-only". Now that the dock
# is here, the marked layout becomes the dock layout. A layout the person chose (no mark) stays.
# the package manager does not always set HOME
HOME="${HOME:-/boot/home}"
export HOME
layout="$HOME/config/settings/Nocturne/layout"
[ -f "$layout" ] || exit 0
/boot/system/bin/grep -q '^# core-only' "$layout" || exit 0
printf '# Nocturne settings. Edit with Nocturne Settings.\nmode=dock\n' > "$layout"
# in the background: the package manager waits for this script. Full paths: its PATH is short.
nohup /boot/system/bin/sh -c '/boot/system/bin/nocturne_start' > /dev/null 2>&1 &
exit 0
