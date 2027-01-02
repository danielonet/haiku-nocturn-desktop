# Nocturne build results

Autonomous build run started December 7, 2026. This file records what was built, what went wrong,
and every decision made without asking. Newest entries are at the bottom of each section.

Build machine: Haiku VM `haikur1beta4` (libvirt), reached with `ssh user@192.168.122.12`.
System inside: Haiku R1/beta6 hrev59866+79, x86_64, gcc 13.3, 2 CPUs, 2 GB RAM, 16 GB free.

## Decision log

| # | Decision | Why |
| --- | --- | --- |
| D1 | Source for the add-ons lives in `src/` in this repo and is copied to the VM with `rsync`/`scp` for builds | One source of truth in git; the VM is only a build machine |
| D3 | Haiku source is current master (Dec 7 2026), not the exact revision on the VM: tag `hrev59866` does not exist (VM is `hrev59866+79`) | No exact tag to check out; add-ons are compiled against master headers and loaded on the VM. If the ABI differs the add-on will fail to load, which is tested |
| D4 | Add-ons are installed with remove-then-copy, after switching away from them | Overwriting a loaded add-on crashed app_server |
| D5 | Decorator and control look are derived from Haiku's shipped `FlatDecorator` and `FlatControlLook`, not written from scratch | Both are MIT licensed, already color-driven, and keep every private API detail correct for this Haiku; Nocturne changes only what the design asks for |
| D2 | `git.haiku-os.org` returned HTTP 403 from the VM, so the Haiku source is fetched from another mirror | Needed for app_server headers (Decorator.h) that `haiku_devel` does not ship |

## Build log

### Setup
- VM toolchain was already complete: gcc 13.3, make, jam, git, `haiku_devel` with private headers. Network works.
- Fonts `inter` and `jetbrains_mono` installed on the VM with `pkgman install -y inter jetbrains_mono`.
- The Haiku source is needed for app_server headers (decorators). `git.haiku-os.org` gave 403 and `review.haiku-os.org` was far too slow
  (about 10 MB/minute). A sparse clone from GitHub also failed on the VM itself (`couldn't set refs/remotes/origin/HEAD`, a BFS/git quirk),
  so the sparse clone is made on the host and copied to the VM with tar. Only `src/servers/app`, `src/add-ons`, `headers/private`, `headers/libs` are copied.
- Haiku already ships `FlatDecorator` and `FlatControlLook` add-ons in `src/add-ons`. Nocturne's decorator and control look start from these.
- `nocturne_apply` (palette to `set_ui_colors`) builds and runs on the VM. Seen on the VM screen: windows turn dark with a yellow tab at once.

### 1. Look: decorator, control look, palettes (built and running on the VM)
- **Palettes** (`src/common/NocturnePalette.*`): dark and sepia color sets from the spec, mapped to 38 Haiku color roles and applied live with `set_ui_colors`.
  Seven accent colors. `nocturne_apply dark|sepia [accent]|stock` applies and saves. Verified on the VM screen: every running app changes at once, and app_server keeps the colors across a reboot.
- **Decorator** (`src/decorator/NocturneDecorator.*`): derived from Haiku's `FlatDecorator`. Flat tab fill in the accent, no bevel or gradient, outlined close, zoom and minimize boxes on the left,
  window border drawn as a 1px frame (Haiku's 5px resize border is kept for hit-testing, painted in the window body color). Compiled against Haiku master headers and loads on the VM's hrev59866+79. Verified on screen.
- **Control look** (`src/controllook/NocturneControlLook.*`): derived from Haiku's `FlatControlLook`. Square corners (radius 0), single-color fills, focus frame in `B_CONTROL_HIGHLIGHT_COLOR`.
  Verified on screen in Appearance: flat buttons, flat popups, hairline borders.
- `nocturne_look nocturne|stock` switches decorator and control look (`BPrivate::set_decorator` takes a full path, `Default` for stock; `set_control_look` takes a path).
- Screenshots: `docs/build-screenshots/`.

**What went wrong**
- First install copied the new decorator over the file app_server had loaded. app_server crashed into the debugger prompt; I reset the VM (`virsh reset`).
  The install target now switches to `Default`, removes the file, copies, and switches back. (Decision D4.)
- `set_decorator("Nocturne")` returned "No such file or directory": it needs the full path. Fixed in `nocturne_look`.
- The decorator's border color first used `ui_color()` inside app_server, which returns app_server's own defaults (light gray), not the user's colors. It now reads `DesktopSettings::UIColor` (`fBodyColor`).

### 2. Nocturne Settings app
- `src/settings/NocturneSettings_app.cpp`: pages Appearance, Layout, Launcher, Screen saver, Apps, Reset. Dark/sepia, accent, font set (4 sets) apply live through the same code as `nocturne_apply`.
- The Layout switch stops/starts the Deskbar with `launch_roster stop/start x-vnd.Be-TSKB` (plain `quit` made it restart itself) and starts or quits the dock.
- Seen on the VM screen in sepia and dark (`docs/build-screenshots/settings-*.png`).
- Not done: Desktop and Widgets pages, Revert/Defaults buttons. The Apps page opens `pkgman` in Terminal. The controls were not click-tested in the GUI, only started and screenshotted.

### 3. Launcher
- `src/launcher/Launcher.cpp`: single instance (a second run sends `togl` to the first), `--hidden`, results grouped as apps / mail / people / files / actions via live `BQuery`, keys Up/Down/Enter/Tab/Esc. Screenshot `launcher.png`.
- Not done: filter chips, dim backdrop, footer hint text, "save as Tracker query". The keyboard shortcut is not bound automatically (user binds it in Shortcuts prefs). Apps are found only if they are ELF executables.

### 4. Dock and top bar
- `src/dock/Dock.cpp`: top bar window and floating centered dock with the start tile at its left end (click opens the launcher, right-click opens a menu), pinned apps, running apps from BRoster, Downloads and Trash. Screenshot `dock-topbar.png`.
- Not done: drag to open, pin UI, auto-hide, unread badge, per-window actions, live settings reload. Tray icons are static glyphs, so Deskbar replicants are gone with the Deskbar. A missing Downloads folder shows a letter tile. Zoomed windows cover the dock and bar (no hide-on-overlap).

### 5. Screen saver
- `src/screensaver/NocturneSaver.cpp`: crossfading photos, clock, moon, "away since", 12 original haiku, photo credit, progress bar, owner message, gradient darkening. Run through `saver_test`, not through the ScreenSaver preferences GUI.
- Not done: now playing, battery and updates widgets, password-prompt styling, custom photo folder, per-photo off list, sunrise/sunset.

### 6. Terminal themes and fonts
- `packages/nocturne_theme/terminal/Nocturne Dark` and `Nocturne Sepia` in Terminal's own theme format. Fonts: 4 sets in `NocturneFonts`, Inter and JetBrains Mono tested. IBM Plex and DejaVu sets were not tested (not installed on the VM). Tab height is not forced to 26 px; it follows the font.

### 7. Installer
- `scripts/install.sh` (`--prebuilt`, `--build-only`, `--keep-deskbar`, `--extras`, `--no-activate`), `uninstall.sh`, `scripts/nocturne_start` (logs to `~/config/settings/Nocturne/start.log`). Tested from a fresh copy (`~/nocturne-repo`) and after a `virsh reset`: look, dock and launcher come back at login.
- Decision D6: the installer defaults to the dock layout and stops the Deskbar. Use `--keep-deskbar` to keep it.
- Decision D7: all Nocturne apps got a signature through rdef resources, otherwise BRoster and the dock could not identify them.

### 8. Haiku packages (`.hpkg`)
- `packages/nocturne_screensaver/build.sh` failed first: `License 'CC-BY 2.0' isn't contained in package!`. Haiku wants the license texts in `data/licenses/<name>` inside the package, not under `documentation/packages`. Fixed; it now builds `nocturne_screensaver_images` (36 photos) and `nocturne_screensaver_extras` (60 photos).
- `packages/nocturne_desktop/build.sh` builds `nocturne_wallpapers`, `nocturne_desktop` and `nocturne_desktop_extras` on the VM.
- Not tested: `pkgman install` of these packages on the VM, and whether the packaged add-ons (decorator in `add-ons/decorators`) load. The installer script is the verified path. Decision D8: the installer script stays the primary route until the packages are install-tested.

### 9. Background and launcher fixes (after the first pass)
- `nocturne_wallpaper` (`src/apply`) sets the desktop background the way Backgrounds does (Tracker's `be:bgndimginfo` attribute on the Desktop folder, then `B_RESTORE_BACKGROUND_IMAGE` to Tracker). `install.sh` now sets the Milky Way wallpaper (`--no-wallpaper` skips it) and `uninstall.sh` restores Haiku's logo. Verified on the VM (`docs/build-screenshots/launcher-wallpaper.png`).
- Decision D9: the wallpaper is the Milky Way photo from `nocturne_wallpapers`, scaled to fill. Settings > Reset does not restore the old wallpaper yet.
- Launcher: duplicate file results fixed (packagefs lists every packaged file twice; results under `/boot/system/packages/` are skipped). Action tiles now show the app icon (Restart and Shut down use the boot volume's icon).
- Launcher: a one-letter search made the window hang for minutes on the VM (BFS queries with a leading wildcard run on the window thread). Searches now start at 2 characters. Even 2-letter searches can be slow. Now fixed (see below).

- Launcher search now runs on its own thread. No search for one character. Two characters wait 2 seconds (so a third letter can cancel it), three or more wait 0.1 s. A search for older text is dropped when the text changes, and only one search runs at a time. Checked on the VM: typing stays responsive; "op" took about 30 seconds to return results on this slow VM.
- A "Searching..." hint shows from the second character until the results arrive (in the empty list, or small at the top right when older results are still shown). The running query itself cannot be interrupted, it only stops at its next result.

### 10. Desktop icons and windows kept clear of the top bar and dock
- **The dock answers as the Deskbar.** Tracker (icon placement) and `BWindow::Zoom` ask the app with the signature `application/x-vnd.Be-TSKB` for the Deskbar frame and location. The dock app now uses that signature (decision D10), answers the location, expanded, always-on-top, auto-raise and auto-hide requests (top, not expanded), and its first window is the top bar, so "Frame of Window 0" is the bar. Zoomed windows now stop below the bar. Because the signature is the Deskbar's, the dock is started by path, not by signature, and `mimeset` is no longer run on it (that would have registered the dock as the Deskbar's app).
- **Window guard.** The dock looks at the window list every 0.4 s (`get_token_list`, `get_window_info`) and moves any titled window whose tab is under the top bar down below it, with the same scripting message as `hey <app> set Frame of Window <name>`. Checked on the VM: a Tracker window set to top 0 was moved to 59, with its tab right under the bar. Windows are also pulled down while being dragged up, and a window with a name shared by another window of the same app could move the wrong one.
- **Window guard, bottom edge.** The same guard now also keeps windows off the dock: a window whose lower edge is under the dock (and overlaps it sideways) is moved up so it ends above the dock's top, read from the window server so it also works when the dock is hidden. The top bar wins when a window is too tall for both. Windows of the bars themselves and other floating-all windows are skipped. Checked on the VM: StyledEdit set to top 700 ended at 390–690, set to top -20 ended with its tab at 59. Both bars use `B_FLOATING_ALL_WINDOW_FEEL` on all workspaces, so they stay above normal windows; another app's floating-all window could still sit over them.
- **Desktop icons in a vertical column.** Tracker only lays icons out in rows. `nocturne_icons` writes the positions itself (the `_trk/pinfo_le` and `_trk/xtpinfo_le` attributes, and `_trk/t_pinfo_le` for the Trash), starting below the top bar at the left, in columns of icons, skipping slots that touch the dock. Tracker keeps positions in memory and saves them on quit, so the tool stops Tracker (`launch_roster stop x-vnd.Be-TRAK`), writes, and starts it again; open Tracker windows close. `install.sh` runs it after the dock starts, and the dock's start menu has "Arrange desktop icons". Checked on the VM.
- **Found while doing this:** `.gitignore` ignored every file called `Makefile`, so none of the component Makefiles were in git and a fresh clone could not build. They are tracked now.
- Not done: icons are only arranged at install and from the menu, not when new icons appear (new files are placed by Tracker in rows again); the dock itself is not part of the Deskbar frame, so a zoomed window can still cover the dock.

### 11. Richer dock
- Items are pinned or dropped in, reordered, removed, and capped. Stored in `~/config/settings/Nocturne/dock` as `items=app:<signature>|path:<path>|...` (decision D11). The start tile is not in the list: it is always first and has no remove entry, so the dock is never empty. Default items: Tracker, WebPositive, Mail, Terminal, StyledEdit, MediaPlayer, Nocturne Settings, Downloads, Trash.
- The dock holds 15 tiles including the start tile. Adding a 15th item shows an alert ("Remove an item before adding another one"). Running apps that are not pinned appear after the pinned ones, with a pin entry in their menu.
- Add: drop files or apps on the dock (the insertion point follows the pointer), "Add item..." in the start menu (file panel), or `B_REFS_RECEIVED` (`DockApp::RefsReceived` forwards it to the view). Remove and unpin: right-click menu on a tile. Reorder: drag a tile.
- Look: the bar and the tiles have slightly rounded corners. Haiku windows are rectangular, so the bar corners copy the screen pixels behind the dock (`CaptureCorners`).
- Checked on the VM: adding 16 apps and folders through references stored 14 items, showed the full alert, and the dock grew to 15 rounded tiles (start tile first). Not checked: right-click menus, drag reorder, drop from Tracker and the file panel (the qemu mouse could not open menus).
- Known limits: the rounded corners go stale when the wallpaper changes (restart the dock); Downloads and apps without an icon show a letter tile.

### 12. Top bar: clock, network, workspaces
- **Clock:** 24-hour or 12-hour, optional date and seconds, stored in `~/config/settings/Nocturne/topbar` (`clock24`, `clockDate`, `clockSeconds`). Click the clock for a menu with today's date, those options and "Time preferences". The bar redraws only when the shown text changes.
- **Network:** reads the real state with `BNetworkRoster` and `BNetworkInterface` (links with `-lbnetapi`). Shows a plug for a cable, arcs lit by signal for Wi-Fi (network name and signal from `BNetworkDevice::GetNextAssociatedNetwork`), and a dimmed glyph with a slash when there is no link or address. Updates from the network notifications (`B_NETWORK_MONITOR`) and every 5 seconds as a backup. Click for a menu with the connection, the address and "Network preferences".
- **Workspaces:** the boxes follow the real workspace count and the current one (redrawn when either changes). Click switches, the mouse wheel over the bar steps through them, right-click opens "Add a workspace", "Remove a workspace" (1 to 32) and "Workspace preferences" (the Screen preflet). Each box has a "Workspace N" tool tip.
- Checked on the VM (cable only): the plug glyph shows as connected, and the 12-hour clock with date and seconds renders. Not checked: Wi-Fi (the VM has no wireless device), the menus, wheel switching and adding or removing a workspace (no working mouse input in the VM).
- **Battery:** read from the ACPI battery device (`/dev/power/acpi_battery/*`, `GET_BATTERY_INFO` and the extended info for the last full charge). The glyph is an outline filled to the charge, in the failure color at 15% or less, with a bolt when charging. It is left out on machines with no battery. Click shows the percentage and opens PowerStatus. Polled every 3 seconds.
- **Speaker:** the master gain and mute of the system mixer (found through `BParameterWeb`, kinds `B_MASTER_GAIN` and `B_MUTE`, links with `-lmedia`). The glyph shows no, one or two waves, or a cross when muted. Click opens a small panel with a slider, Mute and "Sound..." (the Media preferences), and the mouse wheel over the glyph changes the volume by 5 points. The panel closes when it loses focus.
- Checked on the VM: the speaker glyph reads the mixer. The battery glyph was checked with a faked 42% charging value, because the VM has no battery; the real ioctl path is untested. The volume panel, mute and wheel are untested (no mouse input).
- The dock crashed once right after the first start of this build (Haiku's crash dialog) and could not be reproduced under gdb in two later runs. Watch for it.

### 13. Top bar extras
- **Window list:** click the app name. The active app's windows are listed first, then each other app as a submenu with its windows (minimized ones say so). A choice brings the window to the front (`do_window_action`) and activates its app.
- **Now playing:** when MediaPlayer has a window titled with something other than "MediaPlayer" (it shows the file name), the bar shows the note and that name after the app name, if there is room. Click activates MediaPlayer. Limit: no play, pause or skip buttons, because MediaPlayer has no scripting or message interface I could rely on. It shows the open file's name, not the artist or track tag.
- **Keyboard layout:** the abbreviation of the current key map (BRA, US, GER...). The name is found by comparing `~/config/settings/Key_map` byte for byte with the files in the `Keymaps` folders, and rechecked when the file's modification time changes. Click lists all key maps and switches by copying the choice to `Key_map` and running `keymap -l` (what the Keymap preferences do).
- **Workspace tool tip:** hovering a workspace box lists the windows on it (first six).
- **CPU and memory meter:** two thin bars from `get_cpu_info` and `get_system_info`, sampled every 3 seconds. Click shows the percentages and memory in MB and opens ActivityMonitor.
- Not done from the idea list: moving a window to a workspace by dragging it onto a box (app_server windows cannot be dropped on a view), Do Not Disturb and a lock-screen button (no documented way to start the screen saver on demand or mute the notification server).
- Checked on the VM by screenshot: the meter, the key map ("BRA", matching the VM's Key_map), the workspace boxes and the other glyphs all draw and fit. Not checked: every menu, the tool tip text, the key map switch, now playing with a real playing file. The VM's screen goes black after a few minutes of idle (the Nocturne screen saver); a keypress brings it back, which looked like a crash twice.

### 14. Top bar: items on and off
- Seven items can be hidden: now playing, CPU and memory, workspaces, keyboard layout, network, volume and battery. Right-click an empty part of the bar, or any item except the workspace boxes (their right-click is the add and remove menu), for "Show in the bar" with a mark per item. The clock menu has the same list as a submenu. Choices are saved in `~/config/settings/Nocturne/topbar` as `showmeter`, `shownowPlaying`, `showkeyboard`, `showworkspaces`, `shownetwork`, `showvolume` and `showbattery` (default on). The other glyphs close up the gap.
- The leaf menu, app name and clock cannot be hidden.
- Checked on the VM by writing `showmeter=0`, `shownowPlaying=0` and `showkeyboard=0` and restarting the dock: those items were gone and the rest moved right. The menus that set them were not clicked (no mouse input in the VM). Hiding workspaces also removes their right-click menu; turn it back on from the bar menu.
- Not done: a page for these in Nocturne Settings.

### 15. Resize handle
- The window borders are thin, so the bottom-right corner was hard to grab. Windows with the document look (Tracker, StyledEdit) now get a solid 15px triangle there: yellow while the window has focus, muted gray otherwise (it was a faint dotted pattern). Windows with the titled, floating or modal look get a yellow wedge along the last 22px of the two bottom-right border bands, because those borders are 5px wide and the content starts right after them, so a full triangle would draw over the client area (the decorator cannot do that). The grab area itself did not change: Haiku's 22px corner region already sat there.
- Checked on the VM with a Tracker window (triangle, focused and unfocused) and Nocturne Settings (wedge). Not checked: actually dragging the corner. The demo and the specification page show the triangle.
- Possible follow-up: widen the bottom-right corner of titled windows through the layout so they can also get a full triangle (needs an app_server change).

### 16. Dock as the launcher
- The dock lists open windows, one tile per window with its app icon and the window title as the tool tip, after the pinned items. A pinned app that is running shows only its running line under its pinned tile (section 23). A running app with no window gets its own tile. A tile goes away when its window closes: the dock checks the window list twice a second, because Haiku sends no message when a window closes. Clicking a tile brings the window to the front; right-click has Show, Minimize or Restore, Quit, and Keep in the dock.
- Nocturne Settings is pinned first once (the `seeded` key in the dock settings), and can still be removed. The Start tile opens the launcher.
- The dock shows 14 tiles besides Start (fewer when a large dock would not fit the screen). With more, the mouse wheel scrolls the tiles one at a time and an accent arrow shows on the side that has more. A grip on the left is a handle: drag it to move the dock sideways, double click to center it again (`offset` key).
- Options, from the right-click menu of the dock or Nocturne Settings > Layout: size mini, tiny, small, medium or large (tiles of 22, 28, 36, 44 and 56 px, `size` key) and "hide when the mouse leaves" (`autohide` key). A hidden dock leaves a 4 px strip at the bottom edge; moving the mouse onto it slides the dock back. Nocturne Settings writes the same file, and the dock picks changes up within half a second.
- Checked on the VM by screenshot: the window tiles, the scroll arrow, large (fits a 1024 px screen), small, hiding and showing again after writing the keys by hand. Not checked, no mouse in the VM: the wheel, the handle drag, the menus and the Settings controls.
- Not done: the windows of one app are not grouped, a minimized window only shows a faded icon, and the demo and mockups still show the old dock.

### 17. Weather: top bar widget, screen saver and lock screen
- Source: Open-Meteo, chosen over the Haiku Weather app (MIT, uses Open-Meteo too) because that app cannot be queried. No account or key; the city is looked up with Open-Meteo's geocoding, the conditions with `current=temperature_2m,weather_code,is_day&timezone=auto` (so day and night follow the place's own time zone). `curl` ships with Haiku; nothing extra is installed. The shared code is `src/common/NocturneWeather.{h,cpp}`: city lookup, fetch, WMO code to clear, cloudy, fog, rain, snow or storm, and the scene choice. Two files in `~/config/settings/Nocturne`: `weather` (what the user chose) and `weather-now` (the last answer).
- Top bar: a sun, moon or cloud glyph with the temperature, left of the battery. It is fetched in a thread every 15 minutes (5 to 60 in Settings), and the bar reloads when either file changes. Its menu has Refresh now, Fahrenheit or Celsius, Weather settings (opens Nocturne Settings on its Weather page) and, when the Haiku Weather app is installed, Open the full forecast. It is also in "Show in the bar".
- Screen saver and lock screen (the saver is the lock screen, with the password option): two new groups, Rain and Forest (12 photos each, in `images.tsv`, credited like the others; `make_images.py` got `NOCTURNE_NEW_ONLY=1` to download only new rows). At each start the saver asks `WeatherScene()`; when it returns a group, only that group is shown, and if none of its photos is installed the ticked groups are used. Defaults: day and rain lighthouses, night and rain rain, day dry forest, night dry night sky, snow winter forest. An answer older than three hours is ignored.
- Nocturne Settings: a Weather page (use the weather, city and country, find button with the result line, temperature unit, update interval, update now, show in the top bar, change the saver with the weather, the six slots above as pop-up menus, "Always show" to force one group). The Screen saver page has the five groups in two columns. `NocturneSettings <page>` opens on a page.
- Checked on the VM: Lisbon found, 7 °C and clear shown in the bar; the saver showed Forest (day, clear), Rain (night, rain), Lighthouses (day, rain) and Night sky (night, clear) by editing `weather-now`; the Weather and Screen saver pages draw and show the live result. Not checked, no mouse: the controls themselves, the bar menu, the saver as the real lock screen, Fahrenheit, a city that is not found.
- Not done: wind, forecast and "feels like", automatic location, a weather line on the saver, the demo and mockups.

## Leftovers (for you)
1. Install-test the `.hpkg` files with `pkgman install` and confirm the packaged decorator and control look load.
2. Click-test every Settings control in the GUI; add Revert/Defaults, Desktop and Widgets pages.
3. Launcher: chips, dim backdrop, footer, Tracker-query saving, automatic shortcut binding.
4. Dock: auto-hide or hide-on-overlap, drag to open, pin UI, unread badge, settings watching.
5. Screen saver: widgets (now playing, battery, updates), password prompt, custom folder, off list, test via ScreenSaver prefs.
6. Fonts: test IBM Plex and DejaVu sets; force 26 px tab height.
7. Custom icons for the Nocturne apps (they have none).
8. D3: the add-ons are compiled against master headers; if a future Haiku release changes app_server ABI they must be rebuilt.
9. Test `install.sh --extras` (extras photos not copied to the VM yet).
10. Launcher: slow two-letter searches still take a long time on the VM.
11. Settings > Reset > Stock Haiku does not restore the wallpaper (`uninstall.sh` does).
12. Case labels in `switch` are not indented one level as Haiku's guidelines ask (`clang-format` flattened them).
13. Dock: click-test right-click menus, drag reorder, drag in from Tracker and the add panel with a real mouse.
14. Top bar: click-test the clock, network, battery and volume menus and the volume panel, and wheel switching; test Wi-Fi and the real battery on a laptop; the charging bolt is hard to read at this size; find the cause of the one crash seen at first start.
15. Top bar extras: click-test the window list, key map menu and meter menu; play a file in MediaPlayer to check now playing; click-test the "Show in the bar" menu and add a Nocturne Settings page for it.

## 18. Default pinned apps and app icons

- A fresh dock pins Nocturne Settings and Nocturne Launcher first, then Tracker, WebPositive, Mail, Terminal, StyledEdit, MediaPlayer, Downloads and Trash. The start button also opens the launcher, so the Launcher tile is a second way in. Docks that were seeded with Settings only get the Launcher added after it once (`seeded=2`); both stay removable.
- The Nocturne apps had no icon, so the dock showed Haiku's generic cubes. `design/tools/make_app_icons.py` draws one vector icon (HVIF) per app: Settings (three sliders), Launcher (magnifier) and Dock (the leaf), on a dark rounded tile in the palette's yellow and gray. It writes them into the `.rdef` files between marker comments and a preview to `design/icons/nocturne-apps.png`.
- Checked on the VM: a fresh dock shows both new icons on their tiles. The VM has several old copies of the apps on disk (`nocturne-repo`, the cache), and the roster picked one of them until the new build was copied over them; a real install has one copy. The icons are dark on the dark tile, so they read through their yellow shapes and the thin rim.

## 19. HaikuDepot builds unmodified

- `depot/` builds Haiku's own HaikuDepot (master at hrev59866+79, commit 6f4f427c) outside the Jam build: `depot/build.sh` sparse-clones the source on Haiku, generates the JSON models with HaikuDepot's Python scripts and runs `depot/Makefile`. It takes a few minutes on the VM and gives a 2.9 MB `HaikuDepot` that starts, loads and draws in the Nocturne look (checked by screenshot: menu bar, category menu, Featured and All packages tabs).
- Four things bit on the way: `src/servers/package` holds `Job.h`, `Package.h`, `ProblemWindow.cpp` and `ResultWindow.cpp`, so it must be an `-iquote` path, never `-I` (it would shadow the system `<Job.h>`), and its two window sources are compiled in; the source subfolders are also `-iquote` (`packagemodel/Language.h` shadowed `<Language.h>`); `ColumnTypes.cpp` is needed next to `ColumnListView.cpp`; `util/StringUtils.cpp` is listed after other lines in the Jamfile and is easy to miss.
- Not done: the Nocturne changes themselves, the maintainers' answer, a check of install and update flows in this build.

## 20. HaikuDepot: the Discover view

- `depot/nocturne/DiscoverPackagesView.{h,cpp}` is a new view with the same methods as HaikuDepot's `StackedFeaturedPackagesView`: the first featured package as a hero panel (large icon on a neutral tile, title, summary, publisher and date, rating) and the others as cards in a grid that adds columns as the window widens, under "More featured packages". It uses the system's colors (list background, panel background, control border and highlight), so it follows the palette. Arrow keys move the selection, a click selects the package and the info pane below shows it, as before.
- Two small patches in `depot/nocturne/`: `0001-discover.patch` makes `FeaturedPackagesView` use the new view (4 lines), `0002-open-on-discover.patch` opens the window on the Discover tab the first time the featured packages arrive. HaikuDepot starts on All packages when its first load has no featured data, which is also what happens with a stock build on a first run.
- Checked on the VM with real data (4,576 packages): the window opens on Featured with the hero (2048, four and a half stars) and the first row of cards. Not checked: scrolling to the lower cards, clicks, wide windows, card icons (they were still loading in the shots), keyboard moves.
- Next: the list area is short because HaikuDepot keeps the info pane under it; the mockup uses the whole window and shows details on a separate page. The hero is the first package by HaikuDepot's own prominence order, not a chosen one. The sidebar of categories and the Nocturne bundle entry, the second and third rows ("Recently updated"), the search field in the header and the Updates tab are not done.

## 21. HaikuDepot pinned by default

- The default dock is now Settings, Launcher, HaikuDepot, Tracker, WebPositive, Mail, Terminal, StyledEdit, MediaPlayer, Downloads, Trash. `seeded` in the dock settings is now a level (1 Settings, 2 Launcher, 3 HaikuDepot): a dock that is behind gets only the missing apps, placed after the ones it has, and a tile the user removed at an older level is not brought back. Checked on the VM with an old dock (HaikuDepot appeared after the Launcher) and with no settings file (the order above).
- It pins the stock signature `application/x-vnd.Haiku-HaikuDepot`, so the tile shows the Nocturne build of HaikuDepot once that replaces the system one.

## 22. Decorator: three buttons on the left

- The tab now has close, zoom and minimize on the left, in that order, then the title. Each is a 12px square outlined in 1px in the tab's text color, with a mark in it: a thin X for close, a 3px edge along the top for zoom and along the bottom for minimize; pressed, the square fills and the mark takes the tab color. The gap between the buttons is half of Haiku's spacing. This is variant A of `design/screens/window-buttons.html`, picked from eight. The button bitmaps are filled with the tab color, not left transparent. Minimize is Haiku's own window minimize, so the dock keeps the window as a faded tile and a click on the tile restores it.
- Haiku's `TabDecorator` puts zoom at the right end and lays the tab out in a private, non-virtual method (`_LayoutTabItems`), and it has no minimize button in `Decorator::RegionAt` or `TabDecorator::_DrawButtons`. So `NocturneDecorator` calls the base class and then moves the zoom button next to close and places the minimize rectangle (`_DoLayout`, `_DoTabLayout`, `_SetFocus`, `_SetTabLocation`, `_MoveTab`, `_ResizeBy`, and `_MoveBy` for the minimize rectangle, which Haiku does not know). It also overrides `RegionAt` and `_DrawButtons` for minimize, and `_GetButtonSizeAndOffset` adds room for the third button so a title that fits is not cut. This is fragile against changes in app_server's decorator code, and is the reason the layout is in one block ("Buttons on the left").
- Checked on the VM with StyledEdit: three buttons, full title, still right after the window is moved. Not checked (no mouse in the VM): clicking each button, the pressed look, a not-minimizable or not-zoomable window, stacked tabs, floating windows, tiny windows (the buttons can run past the tab).
- Earlier tries were dropped: red and green discs, boxes with a mild gray fill, and boxes with pale red, green and blue fills and an outline (the 8-variation page shows these).
- The mockups and the demo show the same three buttons; `design/index.html` has the spec.

## 23. Dock, windows and decorator fixes

- The close button is a centered 6px black square in a 12px outlined box with slightly rounded corners. Earlier X marks looked thin or off center; the options page is `design/screens/window-buttons-x.html`.
- The dock's window guard acts only when a window opens, so windows can be dragged to the bottom of the screen and the bottom-right resize handle works.
- The decorator adds the old and new resize wedge to the dirty region, so no residue pixels remain after a resize.
- A pinned app that is running shows only the running line under its pinned tile; it no longer adds a tile at the end. Minimized windows keep their faded tile.
- The dock app uses the Deskbar's signature, and Settings waits for the dock and the Deskbar to swap, so the layout switch brings the bars back. If `launch_roster start` leaves the Deskbar idle, Settings starts `/boot/system/Deskbar` by path.

## 24. Settings pages

- Apps: installs the optional fonts with `pkgman` inside the window, with a progress bar and a status line, and no terminal.
- Weather: tabs for Place, Top bar and Screen saver. The place picker (`PlacePicker.cpp`) lists countries with 16px flags, then states, then cities, and checks the place through a geocoding lookup. It reports when nothing is found. State and city lists come from a third-party service.
- Launcher: each row shows the app's icon next to its checkbox.
- Reset: two cards, Haiku (stock) and Nocturne, each with its icon.

## 25. Stock look is a full revert

- Stock restores the real stock colors (`GetSystemColor`, because `set_ui_colors(NULL)` does nothing), the stock decorator and control look, Noto fonts, the stock wallpaper, the Deskbar and its start menu, Tracker icon positions (`nocturne_icons --restore`) and the Terminal theme. It quits the launcher.
- Nocturne restores the palette, look, fonts, the Milky Way wallpaper (or a random Nocturne wallpaper if that image is missing), the dock layout, the launcher and the icons.
- Terminal follows the palette and the font set (`NocturneTerminal.cpp`); stock puts the user's own Terminal settings back.
- The installer quits Settings and the launcher before building, applies the Nocturne fonts, and mentions Terminal. The uninstaller reverts fonts and icons and starts the Deskbar if it is not running.
- Not reverted: the screen saver selection (the installer does not select it) and the Nocturne settings files. Open apps change when reopened.


## 26. The demo shows the bars and the management app

- `design/showcase/demo.html` now runs 177 seconds in 15 chapters. New: window buttons (hover, minimize with a faded dock tile, zoom under the top bar with the dock stepping aside), the dock's running line on pinned apps, the start button's right-click menu, the weather item in the top bar, and Nocturne Settings page by page: look (accent, font sets), layout (a live swap to the Deskbar and back), launcher (icons and checkboxes), weather (tabs, then country with flags, state, city, "Use this place", which changes the top bar), apps (an install with a progress bar) and reset (two cards).
- The close button is the 6px square with slightly rounded corners, like the decorator.
- `design/tools/record_demo.mjs` writes the demo as numbered PNG frames at any frame rate, using `?render` and the page's own clock, then an `ffmpeg` line makes the movie. In `?render` the caption shows as a subtitle over the desktop.
- The demo is a mockup: the stock look, the real installs and the weather lookup are not run, and the pages that were not extended (Desktop, Screen saver) keep their short rows.

## 27. The Nocturne app icon

- Nocturne Settings, the app people think of as Nocturne, has the lighthouse lantern icon (option 8 of `design/screenshots/app-icon-options.png`). It is redrawn as a vector icon from flat shapes by `design/tools/make_app_icons.py`, so it stays sharp at 16 to 128 px. The launcher and the dock keep their own icons.
- The pictures (`design/assets/app-icon/image-1.jpg` to `image-3.jpg`) are kept for the banner and the About box. The app image is not chosen yet. Not checked on the VM: the icon in the dock and in Tracker, after the next build.

## 28. The app image

- The app image is the Headland light picture (option C, `design/assets/app-icon/image-3.jpg`, kept as `packages/nocturne_desktop/app-image.jpg`). `install.sh` copies it to `data/artwork/nocturne/app-image.jpg` and `uninstall.sh` removes it.
- Nocturne Settings shows it as a banner at the top of the page list, filled and cropped to 190 by 104 px, with "Nocturne" on a dark strip. Without the file the banner is just the panel color.
- Not built or checked on Haiku yet: the VM refused the SSH key, so this was written without a compile. Build it first when the VM is reachable.

## 29. Package, Dracula palette, small dock

- **Dracula palette** (`kDracula`): Dracula's colors on a window body lighter than Dark's, a Terminal theme, a radio on the Appearance page and a column in design/index.html. Accents use Dracula's own colors.
- **Dock default size** is mini (22 px tiles) when no size is saved.
- **Package** `packages/nocturne/build.sh` builds `nocturne-VERSION-x86_64.hpkg`: the same tree install.sh puts in `~/config/non-packaged`, in `/boot/system` (apps/Nocturne, bin, add-ons, data/Terminal, data/artwork). `src/common/NocturnePaths.h` (`FindNocturneFile`) finds a file in the non-packaged folder first, then in `/boot/system`, so both installs work and a hand build overrides the package. `nocturne_start` does the same in shell.
- **Turning it on**: the package changes nothing on its own. The first time Nocturne Settings runs without a saved `look`, a welcome window shows `splash.png` and a Turn on Nocturne button that runs `scripts/nocturne_activate` (palette, fonts, look, wallpaper, login hook, dock). Tested on the VM: installed with pkgman, the packaged Settings showed the welcome, the button set `look=nocturne` and the login hook.
- **HaikuDepot screenshot box**: a local package cannot carry one. HaikuDepot loads screenshots from the HaikuDepot server by package name, for packages in a repository, so the splash lives in the welcome window.
- **Not done**: no update-while-active test (a package upgrade while app_server has the decorator loaded), no user_launch job, the 60-photo pack is not in the package.

## 30. Dock round: hiding, screenshot button, flat bar, transparency, livelier icons

- **Hide when covered** (`coverhide`, on by default): `WindowCovers()` lists the windows of other apps on the current workspace (the same list as the window list) and checks them against the rectangle the dock fills when shown. The dock slides away while one overlaps it, comes back when none does or when the mouse reaches the 4 px strip, and hides again when the mouse leaves. Checked on the VM by moving a StyledEdit window over the dock and away; the hover part reuses the old autohide code and was not clicked. A saved `autohide=on` still means "always hide".
- **Screenshot button**: a camera in the top bar. A click runs Haiku's Screenshot app, a right click offers `-a` (selection), `-d 1` (whole screen), `-w -d 3` (active window) and `-c -d 1` (clipboard). "Screenshot" is in the Show menu. The stock Screenshot window has unreadable labels in the Nocturne palette (needs an upstream patch).
- **Flat dock**: no tile behind each icon; icons are drawn at the tile size minus 4.
- **Transparency** (`transparency`, 0 to 80, default 25): the dock reads the screen behind it into `fBackdrop` in `CaptureCorners()` (the window is hidden for 100 ms while it does) and draws the bar with alpha over the copy. The Layout page has the slider.
- **Livelier icons** (`iconboost`, 0 to 100, default 50): `BoostBitmap()` raises saturation by up to 50% and brightness by up to 20% when an icon is loaded; the hovered icon is drawn from a brighter copy inside a halo; running apps get a faint accent glow. The hover halo was not clicked on the VM (no mouse).
- **Pointer** (research only): app_server's `CursorManager::SetCursorSet` exists but nothing calls it, and there is no message in `ServerProtocol.h`, so a system-wide arrow needs an app_server patch. Not done.
- **Package** `nocturne-0.4-4-x86_64.hpkg` was built and installed on the VM from this state. The GitHub release v0.4 still carries 0.4-1.
- **Not done**: the demo and mockups still show tiles and a solid bar; the Launcher icon still has its own dark square.


### Volume panel (design: `design/screens/volume-popover-options.html`, options A and B)
- `src/dock/VolumePopover.h` replaces the slider window under the top bar's speaker: a master slider with a mute button (click the speaker), OUTPUT (the sound outputs the media kit lists, a click makes one the default with `BMediaRoster::SetAudioOutput`), APPLICATIONS (one slider for each group of the mixer's parameter web that has a gain, a click on the name mutes it) and MICROPHONE (the gain of the audio input), then "Sound settings" (opens Media preferences). Sections with nothing to show are left out.
- Checked on the VM: the panel opens and shows the master slider and the link. The VM's mixer is not connected to a sound device (no master gain, no outputs, no input), so outputs, application levels and the microphone were only drawn and dragged in a test window with made-up values; none of them has touched real hardware.

## Updates widget and app (2026-12-14)

Top bar mark plus `NocturneUpdates` (cards). Details and what is left: `docs/plan-updates.md`.

## Amber, cream, new icons and a rounder window (2026-12-14)

From `design/inserpation/alternative-app-icon-set.jpg` and `totlebar-design.jpg`:

- The accent is Warm Amber `#e0a010` (it was BeOS yellow `#f5c542`) and white is Light Cream
  `#f5f5e9` (it was `#e6e8ec`) in the dark palette, the Terminal theme, the top bar, the screen
  saver, `design/index.html` and the mockups. The first accent preset is now called Amber (settings
  that still say Yellow read as the first preset). Dracula and sepia keep their own colors.
- All six app icons (Settings, Launcher, Dock, Vitals, Network, Updates) are redrawn as the new
  set: a navy rounded tile and a gold glyph with a gradient and a soft shadow.
  `design/tools/make_app_icons.py` now writes gradients into the HVIF and a preview page
  (`design/icons/nocturne-apps.html`).
- Decorator: the top corners of the tab are rounded by taking the corner pixels out of the window's
  footprint (`_GetFootprint`). The strip with the buttons is a darker amber, a separator and a
  rounded corner start the title part, so the title reads as a tab on the strip. Close is a cross in
  a box; zoom is a small square and minimize an underscore, without boxes.
- Control look: buttons and other controls use a 4px corner radius (it was 0).
- Not done: rounded bottom corners of the window and a title strip across the whole width, as in
  the mockup. The window content is a rectangle that the decorator cannot clip, so rounding the
  frame would leave square content inside. Segmented tab buttons, the toggle and the checkbox of
  the mockup are not redrawn.

## 35. App icons made in Icon-O-Matic

- The app icons are the gold glyphs of the alternative icon set with no tile, simplified so they
  hold at 16px: Dock is a bar with three dots, Vitals a bold pulse line without a frame, Updates
  has thicker arrows and Calculator a 2 by 3 key grid. The glyphs are drawn 10% larger on the grid.
- The SVG sources live in `design/icons/apps` (`design/tools/make_app_icon_svgs.py`). Each was
  opened in Icon-O-Matic on Haiku and exported as HVIF (`*.hvif` next to the SVG);
  `design/tools/make_app_icons.py` puts those bytes in the apps' `.rdef` files.
- Checked with Icon-O-Matic's PNG export at 16, 32 and 64px. Haiku's hand-made stock icons are
  still a little crisper at 16px, since there is no separate 16px layer.

## 36. Dock icons drawn at their own size

- The dock asked the icon for `tile - 4` pixels but drew it into a rectangle of `tile - 2 * (tile / 8)`,
  so every size but mini scaled the icon (24 to 22, 30 to 26, 36 to 30). That blurred and distorted
  vector and stock Haiku icons alike.
- Sizes are now set from the icon: 16, 24, 32 and 40 px icons with a 3 px inset, so tiles of 22,
  30, 38 and 46 px (`kTileInset` in `src/dock/Dock.cpp`). The icon is fetched at that size and
  drawn at a whole pixel with no scaling.

## 37. nocturne_purge

- `scripts/nocturne_purge` (in the package's `bin`, and runnable straight from the web) removes
  Nocturne from a PC where `nocturne_uninstall` or a package uninstall left things behind or a
  program is stuck. It needs none of Nocturne's own files.
- Order: stop every Nocturne program (dock first; a program that does not quit is killed), switch
  to the stock look with Nocturne's tools while they exist and by deleting app_server's
  `appearance`, `decorator_settings` and `fonts` (copies go to `~/nocturne-purge-backup-DATE`),
  restart the Deskbar and Tracker, then remove the start at login, every Nocturne package (also
  by deleting the .hpkg files), everything named Nocturne under non-packaged, the settings, the
  registered types and the caches, and list what is left.
- Options: `--yes`, `--dry-run`, `--with-fonts` (Inter and JetBrains Mono), `--with-source`.
- Tested on the VM: with the package installed and running it left a stock Haiku desktop at once,
  with no Nocturne process, package or file left.

## 38. Logging

- `src/common/NocturneLog.h` (header only) is the one log for the suite: every program writes
  `~/config/settings/Nocturne/logs/NAME.log` (NocturneDock, NocturneLauncher, NocturneSettings,
  NocturneVitals, NocturneNetwork, NocturneUpdates, NocturneCalculator, NocturnePlayer, and the tools
  nocturne_apply, _look, _wallpaper, _icons and _groups).
- It logs: started (with the Haiku revision), ready, closed, `Log::Error` calls, exceptions with
  a stack trace, and crashes (a signal, or an uncaught exception) with the stack at the fault. A
  log with "started" and no "closed" after it ended in a crash or a kill. After a crash the
  default action still runs, so Haiku's own crash dialog still shows.
- Small: a file over 96 KB moves to NAME.log.1 (replacing the older one), and a message that
  repeats within 10 seconds is written once with a count. Redraws and messages are not logged.
- `main()` of every program is wrapped in try/catch, and every window and application class
  takes the exceptions of its message loop with `NOCTURNE_GUARDED_DISPATCH` (the loop goes on
  after an exception). Places that already log failures: the dock re-setting a lost window look,
  the weather service, `pkgman` update checks, and the exit status of the tools.
- Stack traces need names, so the programs are built with `-fno-omit-frame-pointer -rdynamic`.
  An exception that is caught shows the stack of the catch site; only a crash shows the full
  stack, because the throw site is gone by then.
- `scripts/nocturne_logs` (in the package's `bin`): the last lines of every log, `--errors`,
  `--report` (one file with the logs, the system, the versions and the settings, without the
  weather place, to send with a bug report), `--clear`, `--folder`.

- `nocturne_purge` also sweeps the whole config folder and `/boot/system/non-packaged` for
  anything named Nocturne (old user add-ons, Deskbar links, old settings, old package files), and
  removes the folder of a downloaded old release from the home folder (an `install.sh` next to
  `uninstall.sh` or `prebuilt`, no `.git`). A git checkout needs `--with-source`; downloaded
  packages and archives are only listed. A part that is not there is skipped.

## 39. Nocturne Player: cover, gauges, tabs

- The player is rebuilt after idea 2 of the player concepts (see the Nocturne Player row in
  `design/index.html`): the cover and the song's details on the left, two needle gauges that move
  with the sound, and the tabs Songs, Albums and Artists with a search box on the right.
- Gauges: `PlayerEngine::_Fill` measures the root mean square of each channel of the buffer it
  plays. The window asks for it every 40 ms (`kMsgMeter`), and `VuMeterView` gives the needle a
  quick rise and a slow fall. 0 VU is -14 dB.
- Covers: `src/common/NocturneCovers.cpp`, run on a thread of its own per song. Order: the cache
  (`~/config/settings/Nocturne/covers`, one file per album, or per song without an album), a
  picture in the song's folder, then iTunes, Deezer and MusicBrainz with the Cover Art Archive.
  The services are asked through `curl`, as the weather is, and an answer's address passes only if
  it holds the characters of an ordinary address, because it goes into a command line. The album
  tag narrows the search, and a result of another artist is never taken. A song that was not found
  on the net is not asked again in the same session. The setting `covers` in
  `~/config/settings/Nocturne/player` and the cover's right-click menu switch the lookup off.
- Tested on the VM with two WAV files tagged "So What" (Miles Davis, Kind of Blue) and "Take Five"
  (Dave Brubeck, Time Out): both covers were found by title, the Time Out cover (not the one of a
  compilation) once the album was used, the needles moved on both channels, the Albums tab and the
  filter chip worked and the right-click menu opened.
- The VM had no audio codec (`hda: no active codec`), which crashed `media_addon_server` on the first
  sound. `<codec type='duplex'/>` was added to the ich6 sound device of the domain, and since then
  playback works.
- Not done: small covers in the song rows, embedded covers (ID3 pictures), shuffle and repeat.

## 40. Nocturne Calculator: compact LCD layout

- The calculator follows idea 1 of the calculator concepts (see the Nocturne Calculator row in
  `design/index.html`). `DisplayView` draws the LCD (expression, answer, badges) and takes the
  keyboard, so the expression is a string in the window and the text control is gone.
- Keys: 41 `KeyView`s in a grid of six columns. The concept had no operator keys (only ENTER), so a
  column of the four operators was added next to the digits, and the memory keys moved to a sixth
  column. Keys are raised with a lit top edge and a shadow.
- New: hyp (sinh, cosh, tanh, and the inverses with 2nd), Mode (degrees or radians), memory
  (MC, MR, M+, M-; M+ and M- take the expression's value, or the last answer when it is empty),
  C/AC, an Ans key, Cmd+C and Cmd+V.
- Removed: the history and names lists, and the 1/x, |x| (now 2nd on the bracket), EXP keys and
  the Deg and Rad keys (Mode). Typing `1/(` or `x = 4` still works.
- The old keypad view had a transparent background, which showed garbage between the keys; it now
  has the panel color.
- Tested on the VM by typing `sin(30)+2*3` (6.5 live), hyp, 2nd, ENTER, M+, C, MR and Mode.



## 41. Nocturne Updates: wide layout

The Updates window follows the wide design: header with the total tile and one ring per kind, tab pills with counts, search, sort (Priority, Name, Kind), "restart required only", a three column grid of cards with check boxes, and a bar at the bottom that installs only the ticked packages (`pkgman update -y <names>`). All cards start ticked; installed cards lose their box.

Decisions and leftovers:
- The design shows a download size ("1.2 GB"). pkgman gives no size before the update, so it is left out.
- "Automatically restart when finished" is off by default and not saved. When it is on and a package that needs a restart was installed, an alert asks once more, then runs `shutdown -r`.
- "Cancel / Postpone" closes the window (it is disabled while installing).
- The window frame is clamped to the screen (the VM screen is 1024 x 768).
- Checked on the VM with package 0.5-89 plus the new build of NocturneUpdates; the Update buttons were not pressed.


## 42. Nocturne Settings: header bar and page list

New header bar with the active profile, "Settings Saved" and a search box (matches page names and keywords), a page list with glyphs and an amber selection bar, and the Reset page in the concept's cards. The Nocturne picture above the list is gone (BannerView removed).

Leftovers:
- The concept shows a red outlined Remove button; the control look draws every button the same, so only the warning text is red.
- "Settings Saved" is a fixed label: nothing is ever pending.
- Checked on the VM (Reset and Appearance pages); the other pages were not opened after the change.


## 43. Top bar tray: concept 1

The right side of the top bar follows concept 1 of the tray designs: larger rounded workspace boxes with the number in the current one, a segmented battery, the layout in a pill, a keyboard icon (new, opens the Keymap preferences; "Keyboard settings" in the bar menu), and the items in the order updates, sound, keyboard, layout, network, Bluetooth, battery, screenshot, workspaces, CPU and memory, weather.

Leftovers: checked on the VM, which has no battery and no weather, so the battery segments and the weather position were not seen there.


## 44. Nocturne Settings: Appearance and Backgrounds as cards

Appearance has a Themes card with a row for each palette, and rows for the accent, the window style toggle and the font set; Apply to All applies the choices again for apps opened before, Defaults goes back to dark, amber, Nocturne look and the Nocturne fonts (it does not touch wallpapers or layout). Backgrounds shows a card for each desktop with a picture (scaled down to 480 pixels wide when loaded, so four screen-sized files do not stay in memory), a menu and a tag; "Browse custom backgrounds" sets the picture of the current desktop.

Leftovers:
- The buttons are on the left, as the Settings pages always do; the concept has them at the right.
- The accent row has no color dot in front of the name.
- The window is at most 640 high and 130 less than the screen, so the dock does not cover the bottom of a page on a 768 high screen.
- Checked on the VM: both pages, a click on the Dracula row and back to Dark. Apply to All, Defaults and Browse were not pressed.

## 45. Nocturne Settings: the other pages as cards

- Layout, Weather, Launcher, Screen saver and Apps use the cards of the Appearance page. The Weather page has no tabs any more: Place and Top bar side by side, the screen saver choices below.
- The Launcher page was misleading: its five switches are the kinds of search result, not what the launcher shows. It now has two cards, the folders with their application counts (read with `AppCatalog`, as the launcher does) and the search results. The folders are renamed and arranged in the launcher.
- Checked on the VM: the five pages draw without clipping at 1920x1080. No switch, menu or button was pressed, and a 768 high screen was not tried.

## 46. Top bar: battery on real machines

- A PC showed no battery. Two ways to lose a working one were removed: only the first ACPI battery device was tried, though a machine may list an empty slot first, and the one-time capacity read counted against the 100 ms limit. The limit now covers only the read that repeats every minute.
- When no battery can be read, the log now says so.
- Not checked: the VM has no battery. It builds, and whether it fixes the PC is open.

## 47. Uninstall icon and upgrades

- The package puts an "Uninstall Nocturne" icon on the desktop. It asks first, then runs `nocturne_uninstall` in a Terminal. A new icon is placed at the bottom left with `nocturne_icons --corner`, without restarting Tracker.
- Upgrading over an old version could leave the old one running: the post-install script stopped early, and a copy in `~/config/non-packaged` was used instead of the package. `nocturne_upgrade` now stops the programs, drops the loaded add-ons, removes that copy (not the settings) and starts Nocturne again.
- Not checked: whether either of these is what failed on the PC.

## 48. Disk Usage

- A new app, Nocturne Disk Usage, after variant 4 of the design: a list of disks, a ring chart, the largest folders beside it, and Rescan, Open in Tracker and Move to Trash under the disks. The mockup is `design/screens/diskusage.html`; the Blocks view in it is not built.
- A click on the ring or the list shows that folder or file in a panel under the list, with Information, Permissions and Attributes pages, in place of Tracker's Get info window. The panel only shows; changing permissions or attributes stays with Tracker. It can be folded away or closed, and File > Get info brings it back. A second click on a selected folder opens it, and the middle of the ring goes up.
- The window can be made small for small screens: the ring shrinks with it, the list gives up rows and the panel packs its own, down to about 690 x 390 on the VM. It opens no larger than the screen and keeps its size. A view without a minimum width of its own takes its current width as the minimum, which cut off the right column until both got one. Not checked: a real small screen, and the size being kept.
- It counts what is on the chosen disk. packagefs is mounted over parts of the boot volume, so only the folders that shine through it, which keep the boot volume's device number, are counted there.
- Trash asks first, with Cancel as the default, records the old place for Tracker's Restore, and is off for the disk itself, the system folders, the home folder and its settings, and the Trash.
- The icon follows concept 4 of the icon sheet (a drive with a raised ring), drawn by `make_heritage_icon_svgs.py` and exported as HVIF in Icon-O-Matic.
- Checked on the VM: reading the boot disk, going into a folder and up, a click on the ring and the list, the three pages of the panel, folding and closing it, Get info, Move to Trash. Not checked: a second disk or USB stick, Stop reading, Open in Tracker, the sepia and dracula palettes, installing the package.

## 49. Dock: the apps of each desktop

- The dock of each desktop lists the windows and apps that are open on that desktop. Switching desktop rebuilds it at once (the dock window is told when a desktop is activated), and moving a window to another desktop changes both docks at the next check. A pinned item that has windows only on other desktops shows as not running. An app that has no window at all has no desktop to be on, so it shows on every desktop.
- The right-click menu of a tile has Show or Open, Minimize or Restore, Close (the app is asked to quit; not offered for Tracker's windows) and Move to desktop, with one entry for each desktop and the current one greyed out. The whole app moves from a pinned tile (all its windows on this desktop), one window from the tile of a window. There is no call that moves a window of another app, so the dock asks the window to set its own Workspaces property, as the `hey` command does. Windows with the same title are not told apart.
- A double click closes a running app and does nothing to one that was not running: the first click was already opening it, and a second launch would start a second copy of an app that can run twice. Tracker and the launcher are never closed this way. Closing asks the app to quit, so it can still ask about unsaved work.
- Checked on the VM with four desktops: the menu, moving Nocturne Settings to desktop 2 and switching there, an app that is not pinned showing on its own desktop only, a double click closing Settings and opening it again. Not checked: more than one window of one app on different desktops, Tracker folder windows, a window that is on all desktops.

## 50. One class per file, and tests

- Every app that sat in one file (1,300 to 4,700 lines) is split into one `.h` and `.cpp` per class, with helper files by topic: Calculator, Disk Usage, Vitals, Updates, Network, Player, Launcher, Settings and Dock. The `main()` stays in `<App>.cpp`. Big classes keep their parts in more than one `.cpp` (`SettingsWindow`: pages, backgrounds, weather; `TopBarView`: menus, weather). FormatBytes, CardColor and MixColor are shared in `src/common`. The Makefiles list the sources.
- The text and number logic that needs no window moved into classes and functions of its own, so it can be checked without a display: `CalculatorEntry`, `Scanner`, the Vitals sampling and format functions, `CardOrder`, the Network text, config and services functions, `PlayerLibrary`, `LauncherSearch` and `LauncherActions`, `InstallOutput`, `WindowSignature` and friends, and `NocturneWeatherParse`.
- `make test` in an app folder (Haiku only, the headers do not exist elsewhere) builds and runs the tests with `src/common/NocturneTest.h`. 968 checks in all: Calculator 166 + 81, Disk Usage 44, Vitals 67, Updates 42, Network 112, Player 67, Launcher 44, Settings 46, Dock 24, common 275. The common tests write to a temporary folder: `Nocturne::SettingsFolder()` takes the folder from `NOCTURNE_SETTINGS_FOLDER` when it is set.
- Line coverage (gcov, on the VM) of the files that hold testable logic: Expression 98.7%, CalculatorEntry 97%, Scanner 94%, History 100%, VitalsFormat 92%, VitalsSampling 96%, ProcessRow 100%, CardOrder 100%, UpdatesLabels 100%, NetworkText 94%, NetworkConfig 88%, NetworkServices 62%, PlayerLibrary 98%, LauncherSearch 92%, LauncherActions 100%, InstallOutput 100%, NocturneWeatherParse 96%, NocturnePalette 86%, NocturneApps 72%, NocturneSettings 60%.
- Not covered, and not coverable without a display or the system: the windows, views and drawing code, the Media Kit engine, pkgman, the network downloads, the ACPI battery, and the code that changes Haiku's own settings (`ApplyPalette`, `EnableHaikuScreenSaver`, the Terminal look). Those files are the larger part of the lines, so the 80% holds for the logic files, not for the whole tree.
- Bugs the tests found, each fixed in its own commit: the calculator's +/- on a line with a minus or a bracket; Network's `MaskFromText("abc")` giving 0.0.0.0, interface blocks with the brace on the next line cut short, and `address {` read as an address; Player and Settings accepting a file called "mp3" or "jpg" (no dot) as audio or picture.
- Style: the 24 lines over 100 columns, the runs of blank lines and the compound literals were fixed (Haiku's `checkstyle.py` was run once before the split; its remaining hits are mostly false positives).
- Checked on the VM: each split app built, started and drew (screenshots), the dock and top bar from a copy with another signature next to the running one. Not checked: clicking through every window of every app after the split, and an install of the package.

## 51. Screen saver: new unlock dialog

- The dialog follows the new `design/screens/screensaver-unlock.html`: a frosted panel with an amber tab, the leaf, a glowing password field, an eye button that shows the password, "Caps Lock is on" (only while it is), the key map, the owner message, an amber Unlock button with a key, and a haiku under the panel. The owner message comes from the setting that was there already, and the haiku follows the "haiku" setting of the saver.
- `PasswordGlass.h` is now three parts in `src/screensaver`: `UnlockLayout` (where things go, no windows, tested by `make test`), `UnlockPainter` (the background and the icons) and `UnlockDialog` (takes the controls of Haiku's `PasswordWindow` and follows Caps Lock and the eye button).
- The blanker unloads the saver before it deletes the dialog, so no view of our own class may stay in it. Everything in the window is a stock view and the state is polled ten times a second.
- Both versions of Haiku's dialog are handled: the box of R1/beta4 and beta5, and the layout of the 2026 nightlies, whose own eye button is moved out of sight. A dialog without a "password" field and an "unlock" button keeps Haiku's look.
- The password is hidden again when the dialog closes or the field is emptied, which is what the blanker does after a wrong password.
- The background is the last frame the saver drew, no longer the bare photo, so the clock and the other widgets go on behind the larger window.
- `DrawLeaf` (to `NocturneDrawing`) and `Keymaps` moved from the dock to `src/common`, because the saver uses them too.
- Checked: the layout test (124 checks, run on Linux with Haiku's own `BRect` and `BPoint`), and a type check of the saver against the beta5 and nightly headers and of the dock against the nightly ones. Not checked: a build and a run on Haiku, so the look, the unlock with Return and by mouse, the eye button and Caps Lock need a try on the VM.

## 52. RenkuOS

- RenkuOS (nightly build00030, a community fork of Haiku) was installed on its own VM next to the Haiku one, built from its ISO, and Nocturne was built and run on it. `uname` still says "Haiku", so the system is told apart by the folder `/boot/system/data/renkuos` (its `build` file holds the build name).
- `src/common/NocturneSystem.h` holds that check (`RunningSystemFlavor()`, `RunningSystemName()`, `DescribeSystemAt()`). `NOCTURNE_SYSTEM_DATA_FOLDER` points it at a test folder. Programs log the system and build at start, and the texts that said "Haiku" for the stock look (Settings Appearance and Reset, Welcome, Uninstall) say "RenkuOS" there.
- `install.sh` takes the app_server headers from RenkuOS's own source (`idumych/Source`) on RenkuOS and from Haiku's on Haiku. RenkuOS's `Decorator.h` only adds a non-virtual `GetShape` and a `ShapeRect`, so a decorator built from either set loads; `Desktop.h` differs (the compositor), but Nocturne does not use it.
- Found on RenkuOS: unmodified `main` builds and all the unit tests pass (1,092 checks before the new ones). The decorator, control look, wallpaper, top bar, dock, themes, Settings, Updates, Network, Vitals, Calculator, Player, Disk Usage, the screen saver with its unlock dialog and the uninstall (stock look back) all worked. No RenkuOS-only code was needed for them, only the names above.
- Not tested: the RenkuOS images other than the nightly x86_64 one, Haiku-specific features RenkuOS may have changed that Nocturne does not touch, and an upgrade of RenkuOS itself while Nocturne is installed.

## 53. Dock: fisheye on hover

- The icon under the mouse grows by half its size (24 to 36, 32 to 46, 40 to 54 px: the tile stops 2 px short of the bar's edges), the next ones on each side by half of that and then a fifth, over about 50 ms. The choice was made from five mock-ups, `design/screens/dock-hover.html` (version C, the wave).
- The bar does not change its width, so the tiles under the mouse do not jump (no flicker): it has room at both ends, 2.4 times the growth in all (about 29 px at the 24 px size), which the row grows into. The bar keeps its height, its glass and its corners, so nothing about the transparency changed.
- The icons are vectors, so they are drawn again at the new size (`DockView::_IconAt`, kept per tile and size) and stay sharp; each tile remembers where its icon came from (`Tile::iconKind`, `iconRef`).
- Clicks and the tooltip use the places at rest, and the fisheye is centered on the nearest tile within the gap beside it, so a tile that grows does not take the mouse from its neighbour.
- Off for the Mini size (16 px icons) and when "Magnify icons under the mouse" in the dock's menu is off (`magnify=off` in the dock settings).
- `DockMagnifier` has the numbers and no window code: 22 checks of `make test` (the wave, the room at the ends, separators, tiles out of sight, the easing and the rebuild).
- Checked on the Haiku VM, running the built dock: Small, Medium and Large grow and the bar keeps its width; Mini does not change; the switch turns it off; the installed dock was put back. Not checked: Haiku's own mouse speed in a long run (the animation runs at 60 steps a second), the RenkuOS VM, a dock with more tiles than fit (scrolling) or with open windows, dragging tiles with the fisheye, and the options menu entry by clicking.

## 54. Wallpapers: dot grid removed, "renkuos" set

- The four leaf pictures for the desktops had a pegboard grid of small dots baked into their dark areas and along the borders (about 16 px apart, bigger in Drift), which showed as small squares at the screen edges. Relief, Drift and Sprout are cleaned; Veins has no grid and is byte for byte the same file.
- The method (`design/tools/make_renkuos_wallpapers.py`): find the artwork (outlines and veins as strong edges after a blur, colored glowing leaves), median-filter and blur everything else, put a little grain back, and rebuild the outermost rows from clean pixels because the filters leave the border alone. The edge threshold is set per picture (9, 12, 9): a higher one wipes out faint veins. Checked with a dot-finding map of every result and a zoom on the borders. Drift's faint background leaves are a little softer than before.
- The "(RenkuOS)" set in `packages/nocturne_desktop/desktops-renkuos` is the same four pictures with "renkuos" in the place of "haiku" (Noto Sans, matched in size, color and emboss to the old word) and the grey-black ground turned into a lighter dark blue (about #1a2745 in place of #141c25), with the colored leaves untouched. It installs to the same folder as the other wallpapers (`build.sh`, `install.sh`) and is listed in Backgrounds on both systems.
- Which set is the default depends on the system: RenkuOS gets the "(RenkuOS)" pictures, Haiku the plain ones. `DefaultDesktopWallpaper()` in `NocturneSystem.h` has the names (tested in `NocturneCommonTest`, 308 checks); `WallpaperChoices()` in `SettingsActions.cpp` uses it for Reset and Defaults and falls back to the plain pictures when an older install lacks the RenkuOS ones; `nocturne_activate` and `install.sh` look for the folder `/boot/system/data/renkuos` for the first install, with the same fallback. Checked: the shell logic on a temporary tree for Haiku, RenkuOS and RenkuOS without the RenkuOS files; `make test` in `src/common` and a build of Settings on the Haiku VM.
- Checked on both VMs with the package built from the branch: the first-install flow on RenkuOS gave the RenkuOS pictures, and Reset > Restore Nocturne Defaults gave the RenkuOS pictures on RenkuOS and the plain ones on Haiku. Not done: a choice for it in Nocturne Settings beyond Backgrounds, the first install on Haiku, and the lettering is a close font match, not the original lettering.
- The set first shipped (0.5.51) with the word "raiku", a misspelling of RenkuOS. It now says "renkuos" and is named "(RenkuOS)"; the folder is `desktops-renkuos`.

## 55. Window header: a bar across the window

- A second window look next to the tab, picked on the Appearance page (Window header: Tab, or Bar across the window; `header=bar` in the `appearance` settings file; the tab is the default). The mock-up is `design/screens/window-header.html`.
- The bar is 32 px high (scaled with the font size like Haiku's borders) and spans the window from its left border to its right one. It has a 1 px outline on all four sides: the accent while the window has the focus, the quiet frame color otherwise. The app's icon (16 px, 10 px from the left) is at the left, and the title follows it, aligned to the left (a centered title with stripes on both sides, as in the Ranku OS mock, was tried first and is in the history, commit ecfeaa3). Minimize, zoom and close are at the right end, 36 px wide each, a pixel of the bar's color between them and the outline (Haiku makes a button's bitmap one pixel smaller than its rectangle, which left the close block touching the top line and short of the other two; the header's buttons now fill their rectangles), close the only filled button (accent, with the tab's ink as its mark).
- Colors come from the palette and nothing is new: the bar is the inactive tab color (halfway to the window body when the window has no focus), the title is the panel text color (the inactive text color without focus). The decorator is not told which app a window belongs to: the first time it draws the icon it looks for the window that has this decorator in the desktop's window list and takes the team from it, then reads the icon straight from the attributes of the app's file (`AppIconCache`, because app_server must not ask the registrar or the mime database). It does not lock the desktop for that: the caller already holds the lock, and locking again deadlocked app_server once a writer was waiting. An app without an icon gets an outlined square.
- Applies to titled and document windows with one title. Stacked windows, floating windows, the vertical tab and modal windows keep their look.
- `NocturneDecorator` draws it (`_DrawHeaderBar()`, `_PlaceButtonsInBar()`, `_GetHeaderColors()`, `_DrawHeaderGlyph()`). The numbers (sizes, the button rectangles, the title's room, the least width) are in `src/common/NocturneHeader.h` and are checked by `make test` (31 new checks, 336 in all). The decorator reads `header` from the settings file when a window gets its decorator, so choosing in Settings reloads the decorator, as the look switch does.
- Pressed buttons get a lighter ground (close) or a ground a fifth of the way to the mark's color (minimize and zoom). There is no pointer-over state: app_server does not tell a decorator where the pointer is until a button is pressed.
- Resize corner: a resizable titled, modal or floating window starts a resize anywhere in a right triangle at its bottom right corner, with legs of 16 px (scaled with the font) and the right angle at the corner (`_InResizeTriangle()` in `RegionAt()`, for the tab and the bar alike). App_server only asks a decorator about pixels in its footprint, so the triangle is part of `_GetFootprint()` and is drawn as a filled wedge: the wedge is the target, and it takes those pixels from the window's content. (A first version with an invisible triangle of 28 px inside the window never got a click for that reason.) Document windows keep their own knob. Checked on the Haiku VM: a drag that starts inside the wedge, over the content, resizes the window.
- The wedge is the accent while the window has the focus (the tab's soft cream in the tab look) and a color a little lighter than the frame when it has not (it used to be a bright gray that stood out and was drawn over the frame line).

## 56. Depot: a package store app

- `src/depot/` is a new app, Nocturne Depot (`NocturneDepot`, signature `application/x-vnd.Nocturne-Depot`), a store for the packages of the Haiku depot. The layout is the upper right window of the concept sheet the design was taken from, and the mock-up is `design/screens/depot-store.html`: a sidebar (Featured, All packages, Installed, each with a count), a search box and a category menu on top, cards in as many columns as fit, and a strip under the cards for the picked package (icon, summary, version, size, category, stars).
- The data is the depot server's own list. `DepotLoader` (a thread) downloads `https://depot.haiku-os.org/__pkg/all-haikuports_x86_64-en.json.gz` and the icon archive `__pkgicon/all.tar.gz` with curl into `~/config/cache/Nocturne/Depot`, again after a day or when Refresh is pressed; a failed download leaves the older file in use. `PackageCatalog` reads the JSON as a stream of events (`BPrivate::BJson` with a listener): building a BMessage of the whole 8.7 MB took minutes, the stream takes 0.4 s for 6,476 packages. Packages that only exist as source are left out. `IconArchive` indexes the tar (the vector icons at `hicn/<package>/icon.hvif`) and makes bitmaps with `BIconUtils`. The installed packages come from `BPackageRoster`.
- `PackageFilter` decides what a section lists: Featured is the packages with a prominence under 1000 (165), most prominent first; All packages is the desktop applications and everything with a category (1,139) by title; Installed is what the roster says. Words in the search box look at every package (libraries too), every word has to be in the title, name or summary (capitals and accents ignored), and the title that starts with the first word comes first.
- Checked: `make test` in `src/depot` (50 checks) on the Haiku VM; the real list loads in 0.4 s, Featured holds 165, All packages 1,139, Installed 179, a search for "edit" finds 143 in 3 ms, the icon index takes 15 ms; the window opens at 1000 x 740 with real icons, stars and the detail strip. The window had a maximum width of 423 px at first because the toolbar's controls have a fixed maximum size and a vertical layout takes the smallest maximum; glue at the end of the row fixed it.
- The detail bar shows everything the list has about the picked package: name, summary and the description (up to six lines), then the package name, version, size, date of the version, category, type (native application, library or tool, development files, debug information) and whether it is installed, and the rating with how many ratings it comes from.
- Install works: the button runs `pkgman install -y <name>` in a thread (`DepotLoader::InstallPackage`, the name is checked to hold only letters, digits and `_-+.` because it goes into a shell command), the button says "Installingâ¦" meanwhile and "Installed" afterwards, and the status line says how it went (the last line of pkgman when it failed). The package is added to the installed set by hand, so what it pulled in shows only after the next refresh. Tried once on the VM with ArtPaint. Uninstall: for a package that is installed the button says "Uninstall", asks first (the alert names the package and warns that others may need it) and runs `pkgman uninstall -y` the same way; tried on the VM with ArtPaint. Not done: a progress bar, asking before it installs.
- The `depot/` folder (the experiment that built Haiku's own HaikuDepot with a Discover view, section 19) is removed; Nocturne Depot replaces it. It stays in the git history.
- App icons for Depot and Updates, colored and outlined like the HaikuIcons sheet: the shopping cart with goods for Depot, the hotsync arrows around a dark core for Updates. `design/tools/make_store_icon_svgs.py` writes the SVGs, they were opened in Icon-O-Matic and exported as HVIF, and `make_app_icons.py` put them in the `.rdef` files. They show in Tracker and in the dock. The other apps keep the gold glyphs; at 16 px the cart is thin.
- The mark at the left of the Depot and Updates headers is the app's own icon (the cart and the hotsync arrows), drawn from the vector icon at 56 px by `Nocturne::OwnIcon()` in `src/common/NocturneOwnIcon.cpp`, instead of the amber square with a drawn glyph.
- The details strip floats over the bottom of the cards and takes no room of its own (the strip is a child of the grid, which puts it at the bottom of what is seen after each scroll and resize; it cannot be a sibling of the scroll view, because app_server gives a click to the first of two overlapping siblings, so the grid took every click meant for the strip, buttons included; the grid keeps a strip's height of empty space under its last row and scrolls a picked card above the open strip). A click on a card, an arrow key that picks a card, or a click on the slim line opens it (156 px). Scrolling the cards with the wheel or the scroll bar folds it to one slim line (46 px: icon, name, summary, an arrow and the Install or Uninstall button), and the arrow at the top right of the open strip folds it by hand. It starts folded. Scrolling the view itself (a new search, a resize, keeping a picked card in view) does not fold it. The grid is drawn again after each scroll, because scrolling copies pixels and would copy the strip with them. The window has no automatic size limits (`B_AUTO_UPDATE_SIZE_LIMITS`): with them it was fitted to its contents again each time the strip changed height and grew. The limits are 900 by 520.
- The sidebar was replaced by a header in the style of Nocturne Updates (`HeaderView`, design B in `design/screens/depot-header.html`): the mark and name with the package count and the time of the last sync at the left, and seven tiles at the right in two groups. Browse (Featured, All packages, Installed) is the section, one at a time. Show (Applications, Libraries and tools, Development files, Debug information) are switches, the same as the Show menu, and a tile that is off still counts its packages. A ring shows the share: All packages and the kinds of all packages, Installed of All packages; Featured has none. The window is at least 900 px wide.
- A menu bar as in the old HaikuDepot. Tools: Refresh package list (the depot server's lists, which is what the first Refresh button did), Check for updates (starts Nocturne Updates, or Haiku's SoftwareUpdater when that is missing), Quit. Repositories: Manage repositories (starts Haiku's Repositories preferences), Refresh repositories (`pkgman refresh` in a thread; the lists are read again when it is done) and the names of the repositories that are set up. Show: Applications, Libraries and tools, Development files, Debug information and Native applications only, each a check mark; the counts in the header follow them. A name ending in `_devel` or `_doc` is development files, `_debuginfo` or `_source` is debug information, a desktop application or a package with a category is an application and the rest are libraries and tools (`KindOf()`); by default only applications are listed, as in the old app.
- Checked: `make test` (71 checks) on the Haiku VM; the menus open, the repositories menu lists Haiku and HaikuPorts, ticking Libraries and tools takes All packages from 1,084 to 4,385. Not checked: Refresh repositories and Check for updates by hand (`pkgman refresh` changes the system's repository cache), Manage repositories.
- Not done: installing and removing (the Install button is there and disabled), the app page with screenshots, an icon for the app (it shows Haiku's generic one), editing the repositories inside the app (the menu hands that to Haiku's own preferences), and typing into the search box was not tried by hand because the VM was in use by someone else at the time (the logic is covered by the tests).

## 57. Feather wallpaper for the Haiku desktops

- The four plain desktop pictures (`packages/nocturne_desktop/desktops`, Relief, Drift, Veins, Sprout) are now one picture, the feather wallpaper, under the four old names, so the defaults, scripts and tests did not change. The "(RenkuOS)" set is described below.
- The source is 1344 x 756 (16:9), in `design/assets/feathers`. `design/tools/make_feather_wallpaper.py` scales it to 2560 x 1440 at the same aspect ratio (nothing is stretched), in two Lanczos steps, with a light unsharp mask and a little grain against banding, and saves a JPEG at quality 92 without chroma subsampling. The picture is an upscale (1.9 times), so fine detail is not sharper than the source; the lettering and leaf edges were checked at 100% and are clean.
- The four plain pictures are four colorings of that one picture (a later change; the first version used the same file four times): Relief is the original dark blue, Drift a deep green (hue -42), Veins a violet (+62), Sprout a warm brown (turned to 32, saturation 58%). `make_feather_wallpaper.py` changes only pixels whose hue is near the ground blue (38 degrees toward green, 110 toward purple, with a soft edge; the wide purple side catches the glow around each leaf, which mixes leaf color and blue), so feathers, tree and word keep their colors. A first try with a narrow range left a faint blue fringe around leaves; zoomed at 100% after widening, none is visible. The RenkuOS set gets the same four colorings: `make_renkuos_feather_wallpaper.py` makes the blue RENKUOS picture first, then applies the same hue turns to it (the plain script's `recolor()`), so Relief (RenkuOS) is the old blue one. The warm brown shows a very faint teal rim on a few leaves at 100%. The banner sheet that came with the picture (three 5.4:1 strips) was left out because it cannot fill 16:9 without cropping or stretching.
- The "(RenkuOS)" set is the same picture with the word RENKUOS in place of HAIKU, and the grey-black ground turned into the lighter dark blue of the earlier RenkuOS pictures (`blue_ground()` from `make_renkuos_wallpapers.py`; the colored leaves keep their colors). `design/tools/make_renkuos_feather_wallpaper.py` rebuilds the band under the old word from the ground above and below it, with the same grain, and sets the new word in Noto Sans Display capitals, tracked wide like the original, in the old word's color, right aligned with it. RENKUOS has seven letters against five, so the capitals are smaller (68 px against 112) to keep the word clear of the orange leaf on its left; the lettering is a close font match, not the original. The four RenkuOS files are the same picture, like the plain ones. Checked on the full picture and at 100% around the word: no trace of the old letters.

## 58. Dock: scrolling at the ends instead of arrows

- The two arrows at the ends of the dock (shown when more than 14 tiles are there) are gone. When the pointer rests at the left end of the tiles that scroll (just after the separator that follows the start button) or at the right end of the dock, and more tiles are hidden on that side, the tiles step along by themselves. The first step comes after about 0.4 s, then one tile every 0.2 s, for as long as the pointer stays there, even without moving. The zone is 18 px wide (`kEdgeZone`). It stops when the pointer leaves it, when the last tile is in sight, or when the pointer leaves the dock. The mouse wheel works as before. The start button and the handle never scroll.
- The same zone works while an item is dragged over it, so a tile can be dropped at a place that is hidden at first.
- `DockView::_EdgeAt()` says which end the pointer is at, `_WatchEdge()` (called from `MouseMoved()`) starts a `BMessageRunner`, and `_EdgeTick()` reads the pointer again on each tick and steps with `_ScrollBy()`. The numbers are in `DockDefs.h`.
- Checked on the Haiku VM with 14 tiles in sight and more hidden: the pointer at the right end scrolled to the last tile and stopped, the pointer at the left end scrolled back to the first one and stopped, no arrow is drawn. Not checked: the drag over the zone, auto-hide while scrolling, RenkuOS, a small or medium dock.

## 59. Nocturne Keymap

- A new app, `src/keymap`, for the keyboard and its key maps, opened by the keyboard icon in the top bar (`TopBarView::_OpenKeymap()`; Haiku's Keymap preferences when Nocturne Keymap is not there). Signature `application/x-vnd.Nocturne-Keymap`, installed with the other apps and listed in the Deskbar's Applications menu.
- The window has the system key maps (`/boot/system/data/Keymaps`) and the user's (`~/config/settings/Keymap`) in two lists, the picture of the keyboard, a menu to pick a dead key, the switch of the Command and Control keys, a text box to try the map in, and Defaults (US-International) and Revert (the key map that was in use when the app started). File has Open and Save As, Layout has ANSI and ISO. Picking a key map in a list uses it at once, by the two steps the top bar's menu takes: copy it to `~/config/settings/Key_map` and `keymap -l`.
- The picture (`KeyboardView`) draws the keys of `KeyboardLayout` (key codes and sizes, 104 keys ANSI, 105 ISO, tested) with what `BKeymap::GetChars()` gives for the modifiers that are down now, polled every 50 ms with `get_key_info()`; pressed keys and active modifiers are filled with the accent. Dead keys are in the accent color and the "Select dead keys" menu shows the key that follows one. The keypad shows its digits, because the map gives it cursor keys while Num Lock is off. The colors are the system colors (panel, text, control highlight), so the keys are light on a light panel (Sepia) and dark on the dark ones, and it follows a palette change while it is open (`B_COLORS_UPDATED`).
- The Command/Control switch edits the bytes of the key map (`KeymapBytes`): the left and right Command key codes swap with the Control ones in the header of `struct key_map`, which the file stores big endian. The same call turns it back; the button says which way it goes. Tested on bytes.
- A bug found while testing: selecting a map re-selected it in the list, the list reported that, and the window loaded the map again, without end (Dvorak and Brazilian took turns until the app was quit). The lists are quiet while the program sets them now.
- Checked on the Haiku VM (hand build): dark and Sepia look, picking Dvorak (the keys changed and Key_map is Dvorak's bytes), Revert (Key_map is byte for byte the original), the Command/Control switch (the four codes swapped, the button changed) and back with Revert. Not checked: the keyboard icon in the top bar (the dock was not swapped), Open and Save As, the dead key menu, the ISO layout, RenkuOS, a key map with dead keys while one is pressed.
- Not done: editing the characters of a key (Haiku's Keymap does), Font menu. The icon is the one of Haiku's Keymap preferences, until a gold glyph is made for it in Icon-O-Matic like the other apps'.

## 60. Nocturne Files: a file manager after Tracker concept 1

- A new app, `src/files`, signature `application/x-vnd.Nocturne-Files`. The sheet (three Tracker concepts) was given with the wish to replace Haiku's Tracker; concept 1 (the classic spatial Tracker, evolved) was the one asked for. Chosen with the user: a new app, not a fork of Tracker (a broken Tracker takes the desktop with it, and Tracker has no hooks for a side bar or a trail). Tracker keeps the desktop, its icons and the Trash.
- Pieces: `PlacesView` (disks without the packagefs volumes `system` and `config`, bookmarks), `PathBarView` (back, forward, up, the trail, icon and list buttons, search field), `FolderView` (icons or list, selection, keys, type-ahead, drag out, drop in, context menu), `StatusBarView`, `NameDialog`, `FilesWindow`. Logic without a window is in `FilesLogic` (paths, names, date, status line) and `FolderListing` (reading and sorting), with 38 checks in `FilesTest` (`make test`).
- Colors come from the palette roles, so Sepia and Dracula follow. Icons come from `BNodeInfo::GetTrackerIcon`, so whatever icon set is installed shows.
- The folder is watched with a node monitor and read again 250 ms after the last change, so a copy of many files reads once. A removed folder shows its parent. Mounted and unmounted volumes rebuild the side bar.
- Move to Trash puts the item in the Trash of its own disk, numbers a name already there, and writes `_trk/original_path`, as Disk Usage does. Drag and drop moves on the same disk only; another disk answers that copying is not done here yet, a name that is taken and a folder into itself are refused with a message.
- Checked on the Haiku VM (hand build): dark, Sepia and Dracula look; icon and list view; double click into a folder, the trail, the side bar highlight, Back; New Folder through the menu and the name dialog (made, selected, counted); Move to Trash through the menu (gone from the view, in `/boot/trash`, `_trk/original_path` right). Not checked: rename, drag and drop, the context menu (the qemu mouse could not open menus before), opening a file, bookmarks, the search field, keyboard shortcuts through the injected keys (the menu items work), a second window, other volumes.
- Not done: copy and paste, copying between disks, Get Info, the "Columns" view of the sheet, concepts 2 and 3, the Tracker icon set.
- The desktop after a first install: `scripts/nocturne_desktop apply` (called by `nocturne_activate` and `install.sh`) moves Haiku's own shortcuts (Home, HaikuDepot, BeBook, Quick Tour, User Guide, only when they still point where Haiku put them) to `~/config/settings/Nocturne/desktop-backup` and makes Nocturne Files, Nocturne Depot, Nocturne Player and Uninstall Nocturne. `restore` (called by `nocturne_uninstall`, and inline in `nocturne_purge`, which needs nothing installed) removes ours and puts the stock ones back. Shortcuts the person made are left alone. Tried in a scratch home folder on the VM: moved five, kept "My own", restored five. An upgrade does not touch the desktop (only the old rule that restores a missing Uninstall icon), so someone who deleted an icon does not get it back.
- The icon set (a later step of the same change). `design/tools/hvif_writer.py` writes HVIF itself (styles with solid colors and linear gradients, closed paths of lines and cubic curves, shapes; coordinates on the 64 grid, one byte for whole numbers from -32 to 95 and two bytes with 1/102 steps otherwise, float24 for the gradient matrix), plus SVG and a PIL renderer for a preview sheet, because ImageMagick draws these gradients black. The bytes read back with `make_icons.parse_hvif`. `make_file_icons.py` draws 11 icons after the first concept: folder (amber, with a sheet in it), page with a folded corner in six kinds (plain, text, code, picture, sound, film), document with a red label, archive box, blue package box, gear for programs. Each has a soft ground shadow and a thin dark rim. The preview sheet is `design/icons/files/preview.png`, checked at 96, 48, 32 and 16 px.
- `src/common/NocturneFileIcons.cpp` (`ApplyFileIcons`, `RestoreFileIcons`) is called by `nocturne_sysicons` and so by every place that already applied or restored the system icons (activate, install.sh, uninstall, purge, the Settings window). It reads `data/Nocturne/file-icons/file-icons.tsv` (39 file types: the folder, the supertypes text, image, audio and video, source and mail and archive and office types, packages, programs, and the generic type), and calls `BMimeType::SetIcon` for each, which writes the user's database `~/config/settings/mime_db`; Haiku's database in the system package is not touched. Tracker and the other programs are told by the system and update.
- The user's database is `~/config/settings/mime_db` (first guessed `beos_mime`, wrong: found by looking for the file after the first test). An icon the person had set for a type is saved to `~/config/settings/Nocturne/file-icons-backup` before it is replaced, and comes back with `--restore`; tried with a custom icon on `application/x-xar`: 742 bytes, then ours (1268), then 742 again. Without a saved icon, restore deletes the attribute and Haiku's own icon shows again (checked on the folder type).
- The same call makes Nocturne Files the preferred application of the folder type, so `BRoster::Launch` on a folder opens a Files window; the old one (Tracker) is saved in `file-icons-handler` and set again by `--restore`. Tracker's own double click on a folder (desktop, Tracker windows) does not ask the type and still opens Tracker windows; the `open` command also goes to Tracker for folders. Checked with a small program that launches a folder ref: a Files window opened.
- Checked on the Haiku VM (hand build): the icon view and the list show the new folder, page, text, picture, archive and package icons; the side bar too. The desktop's Tracker kept its old icons for items that were already shown (its icon cache) until it restarts. A shell script shows a gear if it is typed as a program; `.cpp` made in a shell is `text/plain` by Haiku's own rules, so it gets the text page, not the code page. Not done: icons for the other 150 types (programs and servers keep theirs), icons for the special folders Haiku marks with attributes (config, Desktop), the icon of Nocturne Files itself (it uses a generic one).

## 61. New icons for Files, Network and Dock

- Three pictures from the design owner: a cream page in an amber folder on a dark plate (Nocturne
  Files), a router with a blue globe (Nocturne Network) and a dark tray with a window, a folder and
  a leaf (Nocturne Dock). The pictures are raster art, so `design/tools/make_new_app_icons.py`
  redraws them as vector shapes on the 64 grid, with gradients for the volume, and writes
  `files`, `network` and `dock` as HVIF and SVG in `design/icons/apps` (with
  `new-icons-preview.png`, the three at 256, 64, 32 and 16 px). `make_app_icons.py` puts the
  bytes in the three `.rdef` files; `files` is new in its list.
- These were not exported through Icon-O-Matic's window: the script writes the same HVIF
  format itself, as for the file icons. A hand-made export from the SVGs would look the same.
- Checked: the bytes parse; the Files icon shows in the dock tile on the Haiku VM. The Network
  and Dock icons were checked only in the preview sheet and as the program's list icon; at 16 px
  the three are small blurs, as the pictures would be.

## 62. A preview panel in Files

- A panel on the right of a Files window (`PreviewView`, 300 px) shows the one picture that is
  selected (`ImagePreviewView`: the picture as large as fits, never blown up, with name, size in
  pixels and on disk; pictures over 48 MiB are not decoded) or holds a small player for the one
  sound that is selected (`AudioPreviewView`). It works in every folder, for any file whose type is
  image/* or audio/*, not only in Pictures and Music. The panel is hidden for everything else, and
  the window grows by its width when it appears (when the screen has room) and shrinks back.
- The player is Nocturne Player's own `PlayerEngine`, `VuMeterView`, `SliderView` and
  `TransportButton`, built into Files from `src/player` (`-lmedia -ltranslation`). It does not start
  by itself: the sound is loaded and the play button starts it. The volume is kept in the settings
  of Files; the sound stops when another file is selected or the window closes.
- `PlayerEngine::Load` now answers `B_DEVICE_NOT_FOUND` when the sound decodes but there is no
  sound output; the panel says "No sound output found".
- Checked on the Haiku VM: the panel for a picture (and the window growing), and the player's
  layout with the gauges, bar, play button and volume. Not checked: playing, the needles, the
  bar and the times while playing, and the end of a sound. The VM has no working sound output (the
  HDA device does not open: "Failed to open /dev/audio/hmulti/hda/0"), so BSoundPlayer fails there
  for every program, Nocturne Player included. The RenkuOS VM was off.

## Handbook search in the launcher, Files "Applications", extras

- **Handbook** is a sixth group of the launcher's results (`kHandbook`, key `handbook`). `HandbookIndex` reads every page of `/boot/system/documentation/userguide/<language>` once (82 pages in English, about 780 KB) the first time a search runs, in the search thread; `HandbookDocument` turns a page into blocks (headings, paragraphs, list items, code, with bold, code and link runs) and keeps only the content, not the banner, language menu or next/previous links. A page matches when every typed word is in it; a word in the title counts 100, each use in the text 1 (up to ten); the best five show, with about 120 letters around the first word. Opening a hit shows it in `HandbookWindow` (inside the launcher process, so nothing new to package): a read-only `BTextView` on the card color, Haiku's own text and link colors, the searched words in the accent color, links followed in the same window (only pages under the guide folder; web addresses go to the browser) with Back and Forward.
- Checked on the Haiku VM: `make test` in `src/launcher` (81 checks), a search for "workspaces" (five hits with snippets), opening a hit, following a link, Back and Forward. Not checked: other languages, the Handbook switch in Nocturne Settings, a very short search word, tables (they are flattened into lines), pictures (left out).
- **Files** shows an "Applications" place under Desktop, always: the launcher's grouped folders when they exist, the system applications folder before that. Checked on the Haiku VM; the fallback to the system folder was not.
- **`nocturne_extras [claude] [firefox] [inkwell]`** installs the Claude command line tool (with Node.js and npm: `nodejs24`, `npm`), Firefox and Inkwell (the `-<arch>.hpkg` asset of the latest `danielonet/Inkwell` release, downloaded with curl and installed with `pkgman install -y <file>`), all three without a name, skipping each one already installed, and records what it installed in `~/config/settings/Nocturne/extras`. `nocturne_uninstall` asks, once for each, whether to remove those (`--remove-extras` and `--keep-extras` answer for it; with no Terminal and no option they stay). The Claude tool is pinned to 2.1.112: later versions need a native binary that does not exist for Haiku ("claude native binary not installed"), 2.1.112 is the last plain JavaScript one and prints its version on the Haiku VM; signing in and a real session were not tried. Installing Firefox on the Haiku VM upgraded its `gcc` and a few libraries (a dependency of the Firefox package); the removal does not undo that.
- **Optional apps in Nocturne Settings > Apps.** The row "Optional apps" says how many of Claude CLI, Firefox and Inkwell are installed; "Install..." opens a list (`OptionalAppsWindow`) with a check box for each one that is missing, and Install runs `nocturne_extras` with the chosen names through the same job and progress bar as the other rows (`InstallJob` now takes a shell command instead of package names). Only names from the list (`OptionalAppsCommand`) reach the shell. Checked on the Haiku VM: the list, the state count, an install run and the progress to "Done."; that run used the installed (older) `nocturne_extras`, which ignores names, so it installed all three; the new script was checked separately (`inkwell`, `claude`, an unknown name, the release lookup and download of the Inkwell package). The Inkwell package itself was not installed: the VM has its own 0.12.0 and was left alone. The LibreOffice row keeps its own button and is now named "LibreOffice".
- **Depot: Details while installing.** Depot's details strip has a Details button, on while a package is installed or removed. It opens a window (`InstallDetailsWindow`) with the step pkgman is at, a progress bar, the lines pkgman prints and the files of the package in lists that scroll. `InstallProgress` reads the output: the only real percentage is the download of each package (the bar shares its stretch between the packages of the plan); checking the lists, applying and cleaning up jump to fixed points. The files come from `package list -p` on the package file, after an install and before a removal. The window can be opened in the middle of a job and gets everything so far. Checked on the Haiku VM with Audacious (a dozen packages, 181 files in the list); a removal ends in under a second, so its window was not seen, only its path in the code. `DepotTest` has 95 checks, 0 failures.
- **Vitals > File systems: applications and clean up.** Clicking a device row shows the packages of that volume under the table (`AppsPanel`): name, version and size on disk, biggest first (`ScanPackages` reads `<root>/system/packages` and `<root>/home/config/packages` in a thread). "Uninstall" (boot volume only) asks `echo n | pkgman uninstall 'name'` what it would remove, shows that in an alert, refuses when it includes `haiku-` or `haiku_loader-`, and on Uninstall runs `pkgman uninstall -y`; the list is read again after. "Clean up..." (`PlanCleanup`) offers to remove the old package states under `system/packages/administrative` except the newest three, and to empty `<root>/trash`, with the sizes; only paths from that plan are removed (`RemoveTree` does not follow links). Checked on the Haiku VM: `make test` (83 checks), the list (200 packages), the clean up alert (159 old states, 5.6 GiB, 7 trash items; cancelled, nothing removed), the uninstall alert and a real uninstall of `noto_emoji` (200 to 199 packages, then installed again). Not checked: removing old states or emptying the trash from the dialog (only `RemoveTree` in a unit test), other volumes, RenkuOS.
- **Icons in the colors of the palettes sheet.** `design/tools/recolor_icons.py` moved every icon in `design/icons` (apps, system, files, folders and the restyled Haiku and third-party ones) to three palettes: folders and file icons (gold `#E2A638`, amber `#C47B28`, cream `#F0D598`, leaf green `#7FA655`, slate blue `#426992`), Nocturne apps (`#E8AB30`, `#3A7FB0`, `#D9534F`, `#689F38`, off-white `#E2E4DC`, charcoal `#2B313A`) and system (`#E5A93B`, slate `#343E4B`, steel `#5B6D82`, `#3B7FB2`, `#6CA642`, paper `#F2F4F7`). Each color goes to the palette color of the nearest hue, shifted by its old lightness; grays follow the group's dark, slate and light ramp. The SVG text and the HVIF style section are rewritten, the shapes are untouched, so this is a recolor, not the redraw of the sheet's 2.5D look. `make_app_icons.py` was run again for the `.rdef` files. `make_icon_palette.py` renders one picture per group to `design/icons/palette/`. The script is meant to run once: a second run would map the new colors again.

## Findings of a manual test on an old build

- **Dock: a starting app.** `be_roster->Launch()` does not return before the app has registered, so a big app held the dock and the clicks made meanwhile started more copies of apps that allow several. The launch now runs in a thread (`LaunchApp`), the tile blinks (`LaunchTracker::Visibility()`, 0.9 s period) until the app shows a window or 20 s have passed (`kLaunchTimeout`), and no other app is started meanwhile. `LaunchTracker` is tested. Checked on the Haiku VM: compiled and the unit tests only; the blink was not watched with a slow app.
- **Top bar: the wallpaper of the desktop.** After a switch of desktops the transparent bar kept the old picture for about three seconds, and for as long as the pointer was on it. It keeps a copy for each desktop it has seen and shows it when the desktop is activated (`TopBarWindow::WorkspaceActivated`), and retries after 0.5 s when the pointer is on the bar. Checked on the Haiku VM with four wallpapers: back on a desktop it has seen the bar shows its picture within 0.6 s; the first visit to a desktop still takes about a second.
- **Settings > Apps: "Installing - more details".** The button of the row being installed opens the Depot's Details window (`InstallDetailsWindow`, now without the list of files when Settings opens it) with the step, the bar and what pkgman prints. `kMsgDetailsState` moved to `InstallDetailsWindow.h`. Compiled and the unit tests only: an install was not run with the window open.
- **Unlock dialog: smaller.** 560 by 300 instead of 704 by 384, the label above a field of the whole panel width, and the field scrolls to the end when the eye is clicked (`ScrollToSelection()`); a 41-character password stays in the box hidden and shown. `design/screens/screensaver-unlock.html` has the new sizes. Checked on the Haiku VM with a real lock and password.
- **Small screens.** `FitWindowToScreen()` (`NocturneScreenFit.h`) is called by every app window: the frame is no larger than the part of the screen between the bars and the smallest size is lowered to what the screen has. A layout that needs more than the screen is cut, not scrolled. Checked: the arithmetic (`FitWindowFrame()`), not a window on a small screen.
- **Not done.** Items 1 (title bars of new windows) needs the windows and what was seen; there were no items 2 and 5 in the list.

## Top bar: printers

A printer glyph in the top bar opens a panel like the Network and Bluetooth ones ("Printers" in "Show in the bar"). It lists the printers that are set up (a click makes one the default, "Remove" shows under the pointer) and the printers that were found (a click sets one up and makes it the default). The glyph gets an amber dot while something prints and a red one when a document has failed.

- **Directly connected printers** come from the print_server's "USB Port" and "Parallel Port" transports. **Network printers** are found with multicast DNS (`PrinterAnswers` reads and writes the packets, `PrinterJob` sends them into each network), because Haiku has no such search: `_pdl-datastream._tcp` is used through "HP JetDirect", `_ipp._tcp` through "IPP". Printers a CUPS server announces the old way come from the "IPP" transport itself.
- **Driver.** A network printer tells its formats, so PCL 6, PostScript and PCL 5 printers get their driver without a question. For USB printers, and for a printer with none of these formats, the panel lists the installed drivers. The driver can then open a window of its own.
- **Default printer.** The print_server registers a new printer a moment after it has created it, and `SelectPrinter()` forgets the default when it is asked before that. `AddPrinter()` waits until the server knows the printer.
- The print_server is only asked on a thread of its own (`PrinterJob`); the top bar reads the printer folders.

Leftovers:
- Written without a Haiku machine: type-checked against Haiku's headers, and the logic tests of `PrinterTest` run with Haiku's own `BString`. Not run: the panel itself, `TestReadPrinters`, the window test, the print_server and any real printer. `scripts/verify app dock` is still to do.
- The address of a network printer is its IP address, because Haiku cannot look up `.local` names. When the router gives the printer another one, remove it and add it again.
- Printers that only take AirPrint or IPP Everywhere formats, or only encrypted IPP (`_ipps`), have no driver or transport in Haiku. LPR-only printers and printers that do not announce themselves are added in "Printer settings".

## Window tab: icon and title left, buttons apart at the right

- The tab look is new, after a picture of the wanted desktop: a gold tab with the app's icon and the title at the top left, a gold frame of 5 px around the whole window, and minimize, zoom and close at the top right above the frame. It replaces the tab of sections 2 and 22 (the darker strip with the buttons at the left). The header bar (section 55) is still the other choice in Settings and looks as before.
- The buttons are solid boxes, not see-through marks. A decorator gives app_server a region of pixels, and only those can be drawn and clicked. Blending with the wallpaper is not possible, and a mark without a box could only be clicked on its own few pixels. The desktop shows between and around the boxes because that area is not in the region, so a click there goes to what is behind the window.
- Minimize is a button again. A double click on the tab still minimizes.
- The numbers and the layout (box places, tab width, sharing the room between stacked tabs) are in `src/common/NocturneTab.h`, checked by `TestWindowTab()` in `NocturneCommonTest`. Haiku lays tabs out in methods that cannot be overridden, so `_FitTabs()` and `_PlaceButtonsApart()` do it again after each of its steps. A tab slid along the window stops before the boxes.
- Stacked windows share one set of boxes for the front window. It holds every button that any window of the stack has, with a faint mark where the front one lacks it, because app_server does not ask for the region again when another window comes to the front. To close a window behind, bring it to the front first.
- Floating windows keep their buttons inside the tab. Windows without the focus are gray, in the picture they are gold too: with every frame in gold the active window could not be told.
- Checked without Haiku: the decorator and Haiku's own `Decorator.cpp` and `TabDecorator.cpp` were compiled on Linux against a stand-in for the drawing engine. After thousands of random resizes, title changes, tab slides, focus changes, stackings and flag changes, what was drawn piece by piece was compared with a full redraw. The new look matches, except for a stray row of pixels when a window is narrower than the icons of its stacked tabs. All boxes answer in their middle, also for stacks. That run found three faults, now fixed: old corner pixels after a tab moved, a knob that left part of its square empty at larger fonts, and old button pictures after a window with a header bar joined a stack.
- Found and left alone: with a font of 15 px or more the header bar and floating windows leave one row of their wider border undrawn. The old tab look had this too.
- Not done: nothing of this has run on Haiku. `scripts/verify full` is needed, with a look at clicks on the boxes, a drag of a tab onto another window, a resize at the right edge and the icons of stacked tabs.

## Vitals is now Nocturne Vitals

- The program is `NocturneVitals` and its window, its entry in the Applications menu and its log say Nocturne Vitals, like the other apps. The signature stays `application/x-vnd.Nocturne-Vitals`, so a dock pin keeps working, and the source files keep their names, as in Keymap.
- An update over an older version: `nocturne_uninstall --old-install` stops a running `Vitals`, deletes its log and renames its line in the launcher folders the user sorted (`app-groups`). The launcher replaces its own shortcut when it finds the old program gone.

## Resize handle: two lines instead of the wedge

- The bottom right corner shows two gray diagonal lines on the window's body, after a picture of the wanted desktop, in place of the solid wedge in the frame's color. It is the same for document, titled, modal and floating windows, in the tab and the header bar look, with and without focus. The sizes are in `MakeResizeGrip()` (`src/common/NocturneHeader.h`).
- The area that starts a resize is larger: a triangle with legs of 24 px from the window's corner instead of 16. Its part inside the content (legs of 14 px) is in the decorator's footprint, as the wedge was, so it covers what an app draws there. It has the panel color, so it shows as a small triangle where an app has another color in that corner.
- Checked on a second Haiku VM (beta 6): the update from 0.5-578 with the old Vitals running (see the section above: its log went, its line in `app-groups` and the launcher shortcut have the new name), the handle on a document and a titled window with and without focus, and a resize of both by dragging the lines, larger and smaller, without traces. Not checked: the header bar look, modal and floating windows, larger fonts, the sepia palette, the 32-bit build and `scripts/verify`.
