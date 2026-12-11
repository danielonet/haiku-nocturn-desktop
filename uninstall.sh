#!/bin/sh
# Removes everything install.sh put in ~/config and returns Haiku to its stock look.
np="$HOME/config/non-packaged"
"$np/bin/nocturne_apply" stock 2>/dev/null
"$np/bin/nocturne_apply" fonts 3 2>/dev/null
"$np/bin/nocturne_look" stock 2>/dev/null
"$np/bin/nocturne_wallpaper" stock 2>/dev/null
"$np/bin/nocturne_icons" --restore 2>/dev/null
hey application/x-vnd.Be-TSKB quit 2>/dev/null
hey application/x-vnd.Nocturne-Launcher quit 2>/dev/null
hey application/x-vnd.Nocturne-Settings quit 2>/dev/null
launch_roster start x-vnd.Be-TSKB 2>/dev/null
sleep 2
# the service can stay idle after "stop": then the Deskbar is started like an application
ps | grep -q '[/]Deskbar' || /boot/system/Deskbar >/dev/null 2>&1 &
sleep 1
rm -f "$np/add-ons/decorators/Nocturne" "$np/add-ons/control_look/NocturneControlLook" \
	"$np/add-ons/Screen Savers/Nocturne"
rm -rf "$np/apps/Nocturne" "$np/data/artwork/screensaver/nocturne" "$np/data/artwork/wallpaper/nocturne" "$np/data/artwork/nocturne"
rm -f "$np/bin/nocturne_apply" "$np/bin/nocturne_look" "$np/bin/nocturne_wallpaper" "$np/bin/nocturne_icons" "$np/bin/nocturne_start"
rm -f "$np/data/Terminal/Themes/Nocturne Dark" "$np/data/Terminal/Themes/Nocturne Sepia"
ub="$HOME/config/settings/boot/UserBootscript"
if [ -f "$ub" ]; then
	sed '/# >>> nocturne/,/# <<< nocturne/d' "$ub" > "$ub.new" && mv "$ub.new" "$ub"
fi
echo "Nocturne removed. Settings are kept in ~/config/settings/Nocturne (delete that folder to drop them)."
