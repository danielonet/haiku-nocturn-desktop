#!/bin/sh
# Runs when the package is installed. The first time (there are no Nocturne settings yet) it
# turns Nocturne on, so nobody has to find the button in Nocturne Settings. An update, or an
# install after the person went back to stock Haiku, finds the settings and changes nothing.
# the package manager does not always set HOME, and the scripts it starts rely on it
HOME="${HOME:-/boot/home}"
export HOME
home="$HOME"
settings="$home/config/settings/Nocturne"
[ -f "$settings/layout" ] && exit 0
[ -x /boot/system/bin/nocturne_activate ] || exit 0
mkdir -p "$settings/logs"
# in the background: the package manager waits for this script, and turning on takes a while
nohup /boot/system/bin/nocturne_activate > "$settings/logs/activate.log" 2>&1 &
exit 0
