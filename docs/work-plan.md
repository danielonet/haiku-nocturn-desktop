# Nocturne work plan

Status key: `[v]` done and checked on the Haiku VM, `[x]` not complete (not started, partly built, or built but not tested). Details in [build-results.md](build-results.md).

Last updated December 12, 2026 (items 3 and 4 of the new round built and checked on the VM; the dock redesign below is also done).

## Overview

Nocturne is built as eight components stacked on Haiku features that already exist, and the look goes first because everything above it uses its colors. Today the design mockups (in a dark and a sepia palette), a live demo of the desktop, the two app bundle packages and the screen saver's photos (36 standard and a 60-photo extension pack) exist. No desktop code has been written yet.

The work splits into two kinds. The look, the screen saver, the launcher, the dock and the Nocturne Settings app are Nocturne's own add-ons and apps, so they can ship on their own schedule. The HaikuDepot and SoftwareUpdater redesigns change apps that live in Haiku's source tree, so they need agreement from Haiku developers. Two small upstream patches would help the add-ons as well: the screen saver's password prompt, and window zoom leaving room for the dock and top bar. Each has a fallback, so neither blocks a release.

Each component below has its goal, where it stands, tasks to tick off, when it counts as done, and what it needs first.

![Nocturne sits on what Haiku already has, and the look is built first](images/stack.png)

The packages sit on top because they install everything below. The apps on the left ship when they are ready; the ones on the right wait for Haiku's review.

## Component plans

The components are stacked in build order, from the base layer up.

### 1. Look: window decorator, control look and color set

**Goal.** Every stock Haiku app takes on the Nocturne look: square yellow active tab, flat controls, and a dark or sepia palette. The window decorator and control look are add-ons picked in Appearance, and the palette is picked in Nocturne Settings. It uses Haiku's add-on points only, so no Haiku code changes.

**Today.** Colors for both palettes, type sizes and component specs are written down in the [design spec](../design/index.html). Every mockup can be switched between dark and sepia. The default fonts, Inter and JetBrains Mono, come from HaikuDepot with `nocturne_desktop`. No add-on code exists yet.

- [v] Set up a Haiku x86_64 machine or VM with the build tools and the Haiku headers
- [v] Read the source of the existing flatstyle package as a starting point
- [x] Write the Nocturne decorator: 26px square tab, yellow active fill with dark text, 10px outlined close and zoom boxes, 1px frame in the tab color (built; tab height follows the font, not forced to 26px)
- [v] Write the Nocturne control look: flat fills, 1px hairlines, yellow focus and checked state, scrollbar thumb #3a3f4b on #1b1e24
- [v] Map each palette to Haiku's system colors as its own color set: dark, and sepia (warm paper, brown ink, a lighter amber for fills and a darker one for text). Appearance has no saved color sets, only one color at a time, so Nocturne Settings applies a palette with the public `set_ui_colors` call. Colors change at once in running apps
- [x] Fonts: Inter with JetBrains Mono by default. Offer IBM Plex Sans with IBM Plex Mono, and DejaVu Sans with DejaVu Sans Mono, and keep Haiku's own Noto Sans with Noto Sans Mono as the Haiku default. Each set fills Haiku's plain, bold and fixed fonts (4 sets built; IBM Plex and DejaVu untested)
- [v] Check which fonts HaikuDepot has. HaikuPorts packages all four sets (`inter` 4.0, `jetbrains_mono` 2.304, `ibm_plex` 5.1.3, `dejavu` 2.37), so Nocturne packages no fonts of its own. A standard Haiku install has only Noto (`noto`, `noto_sans_cjk_jp`): DejaVu is not installed by default
- [v] Install the default set with Nocturne: `nocturne_desktop` requires `inter` and `jetbrains_mono`, listed in [`fonts.txt`](../packages/nocturne_desktop/fonts.txt)
- [x] Check on Haiku that the plain, bold and fixed font menus list Inter, Inter SemiBold and JetBrains Mono once the packages are installed (not checked in the font menus) (not started)
- [x] Check Tracker, Deskbar, StyledEdit, Mail, every preference app and the stock apps for unreadable text or missing borders, in both palettes. The [stock apps table](../design/index.html) lists what the source suggests (not started)
- [v] Write a dark and a sepia Nocturne Terminal theme with the desktop mockup's colors, installed to `data/Terminal/Themes` (Terminal reads its themes from there, so no Terminal code change)
- [x] Send small dark-mode patches upstream: ActivityMonitor (fixed cream graph background, dark line colors), People (white photo well), SoundRecorder (light gray sliders) (ActivityMonitor, People and SoundRecorder written as local patches in `~/git/haiku-upstream`, built on the VM and checked on the dark look; not sent to Gerrit yet)
- [x] Package the add-ons and both color sets as `nocturne_theme` and add it to `nocturne_desktop`'s requires (not started)

**Done when** the Nocturne decorator and control look can be picked in Appearance, either palette can be picked in Nocturne Settings, Haiku can be switched back to the stock look, and the desktop matches [`desktop.html`](../design/screens/desktop.html) and [`apps.html`](../design/screens/apps.html) in both palettes with no app showing text too close in color to its background.

**Needs first:** nothing. This is the base layer.

### 2. Screen saver: night sky, lighthouses and winter forest

**Goal.** A Nocturne screen saver shows full-screen images from three groups: night sky, lighthouses and winter forest. It is on by default with the night sky group, changes image on a timer, moves through the groups that are turned on, and fades from one image to the next. Small widgets around the clock show the moon, the music playing, the battery and more.

**Today.** It is drawn in [`screensaver.html`](../design/screens/screensaver.html), with its password prompt in [`screensaver-unlock.html`](../design/screens/screensaver-unlock.html), and its settings in [`settings-saver.html`](../design/screens/settings-saver.html) and [`settings-saver-widgets.html`](../design/screens/settings-saver-widgets.html). The photos are chosen: 12 per group from Wikimedia Commons, listed with their authors, licenses and sources in [`packages/nocturne_screensaver`](../packages/nocturne_screensaver), and the mockups show them with the widgets. The extension pack's 60 photos, 20 per group, are built in [`packages/nocturne_screensaver_extras`](../packages/nocturne_screensaver_extras), and [`build.sh`](../packages/nocturne_screensaver/build.sh) makes both image packages. It was checked with a stand-in for Haiku's `package` tool but has not run on Haiku. Haiku loads screen savers as add-ons picked in the ScreenSaver preferences, and its own Slide Show saver already shows images from a folder.

- [v] Collect 12 to 20 images per group whose license allows sharing and changes (CC0, CC BY, CC BY-SA or the Unsplash License). Keep each credit the way `nocturne_wallpapers` does: in the file name, the EXIF data and `CREDITS.txt`
- [x] Reuse the Milky Way and space images from `nocturne_wallpapers` in the night sky group where they fit (not started)
- [v] Scale and compress them for 1920×1080 and larger screens, keeping the image package to a reasonable download
- [v] Write the screen saver add-on: one folder per group, images loaded through the Translation Kit
- [v] Change image every 30 seconds by default, with a crossfade drawn inside the saver's own view
- [x] Turn the screen saver on by default with the night sky group only. Lighthouses and winter forest stay installed and can be turned on in Nocturne Settings (saver built; not tested through the ScreenSaver preferences)
- [x] Settings in the ScreenSaver preferences panel: which groups are on, time per image, transition and order, widgets (not started)
- [x] Widgets, each one on or off, around the clock and in the corners. On by default: clock and date, moon phase with the next sunrise or sunset (worked out on the machine from the date and the time zone's city), now playing from MediaPlayer, battery (only on machines with one), haiku of the day (a short poem from a list shipped with the saver), updates ready, away since (when the saver started, such as "Away since 23:36"), group name and photo credit. An owner message, such as "If found, please call…", shows once someone writes one. Off by default: weather (needs a network service), unread mail count, notification count and system load (built: clock, moon, haiku, away since, credit, owner message; missing: now playing, battery, updates, sunrise/sunset)
- [v] Check what MediaPlayer's scripting tells about the playing track: Title, Author, Album, Duration and IsPlaying, enough for the now playing widget
- [x] Work out how the updates widget counts updates. SoftwareUpdater's check does it with the Package Kit's private `BPackageManager` (not started)
- [x] Notification count: Haiku's notification server keeps no history, and the "count messages" scripting property it lists has no handler, so the widget has nothing to count. Propose a notification history upstream, or drop the widget. It is off by default (not started) (local patch makes `count messages` answer with the notifications on screen, checked with `hey`; a history is still a proposal to make upstream)
- [x] With a password on, widgets show counts only, never mail senders, subjects or notification text (not started)
- [x] At the password prompt, show a Caps Lock warning, the keymap in use and the owner message. Haiku's `screen_blanker` draws that prompt (`src/bin/screen_blanker/PasswordWindow.cpp`), so the Caps Lock warning and keymap are a small patch to send upstream. Until it merges, the saver shows the owner message only (written as a local patch with the keymap name and the Caps Lock line, checked on the VM; the owner message stays in the Nocturne saver, since screen_blanker has no such setting; not sent yet)
- [v] Check where Haiku keeps the name of the active keymap: in the `keymap:name` attribute of `~/config/settings/Key_map`, which the Keymap preferences write
- [x] Let people add a folder of their own photos as a fourth group (not started)
- [x] Keep CPU use low: decode the next image ahead of time and redraw only during the fade (not started)
- [v] Build the extension pack `nocturne_screensaver_extras`: 20 more photos per group (60 in all, about 30 MB), so each group has 32. It installs into the same group folders as the standard photos and requires `nocturne_screensaver_images`
- [v] Write `build.sh` for the two image packages, `nocturne_screensaver_images` and `nocturne_screensaver_extras`. Both install to `data/artwork/screensaver/nocturne`, one folder per group
- [x] Package the add-on as `nocturne_screensaver` (add-on is installed by install.sh; no hpkg) (not started)
- [x] Nocturne Settings: show whether the extension pack is installed, install or remove it from the Screen saver page, and turn single photos on or off, as drawn in [`settings-saver-photos.html`](../design/screens/settings-saver-photos.html). The saver keeps a list of the photos turned off (not started)

**Done when** the saver runs in the preferences preview and full screen, rotates through the groups that are on, and every image has a recorded source and license.

**Needs first:** nothing. The look sets the colors of the clock and the settings panel.

### 3. Launcher: query-powered search overlay

**Goal.** A keyboard shortcut opens a 720px search box near the top of the screen. Results update as you type, grouped into apps, mail, people, files and actions, and Enter opens the selected one.

**Today.** The layout is drawn in [`launcher.html`](../design/screens/launcher.html). It is a new app, and the BFS live queries and BRoster calls it needs are already in Haiku.

- [x] Choose how the shortcut opens it: a key binding in the Shortcuts preferences, or an input_server filter (works when bound by hand; not bound automatically)
- [x] Build the window: 720px wide, 120px from the top, 4px yellow bar, filter chips, grouped result list (built; no filter chips)
- [v] Find apps by name with BRoster and the app MIME types
- [x] Show each app with its own icon on a neutral tile, and a letter tile for apps without an icon, using the same tile code as the dock. Files and actions keep their Tracker icon
- [v] Run live BQuery searches for mail (MAIL attributes), people (META attributes) and files by name
- [v] Add a short list of built-in actions, such as opening a preference app, restarting and shutting down
- [x] Show the BFS query expression in the footer, so people can copy it into a Tracker query (not drawn) (not started)
- [v] Keyboard control: arrow keys move, Enter opens, Tab switches group, Esc closes
- [v] Decide on the dimmed backdrop: a darkened screenshot behind the box, or no dim
- [v] Take colors from the system colors, so the launcher also fits the stock look

- [ ] Show the installed applications in named folders when the box is empty, narrow the folders while typing, keep the shortcuts in one removable folder (plan: [plan-launcher-apps.md](plan-launcher-apps.md); not started)

**Done when** typing a few letters finds an app, a mail, a person and a file. Results change while a matching file is created or deleted, and the launcher works under both Nocturne and the stock look.

**Needs first:** nothing to start. The look decides its final colors.

### 4. Dock, start button and top bar: layout that replaces the Deskbar

**Goal.** The default layout: a 30px top bar and a dock centered 14px above the bottom edge, with a start button at the left end of the dock. People who like the Deskbar keep it as an option, and anyone can switch back.

**Today.** The layout is drawn in [`dock.html`](../design/screens/dock.html). It is a new app. Borderless floating windows and BRoster's launch and quit notices make the dock and top bar possible without core changes, but zoomed windows cover them (see the zoom task below).

- [v] Dock window: borderless, floating above all windows, on every workspace, centered at the bottom
- [v] Tiles: no tile behind each icon (changed December 12): the icon sits straight on one flat bar at the tile size minus 4 (32 px on the small dock), with a 10px gap. Only the hovered icon is lit. Read the icon from the app's file with BAppFileInfo, as Deskbar does. Pinned favorites come from links in a settings folder, running apps from BRoster
- [v] Start button: the first tile, a yellow leaf on the same neutral tile, followed by a divider. A click opens the launcher. A right-click opens a `BPopUpMenu` with the entries of the Deskbar leaf menu (applications, recent items, Preferences, Mount, restart, shut down), read from the same settings and BRoster data. The leaf in the top bar opens the same menu
- [v] Letter tile for apps without an icon: the first letter of the app's name on the same tile, in place of Haiku's generic app icon
- [v] Running marker: 3px line under each running app, yellow under the active one
- [x] Divider, then folders and Trash. Drag files onto tiles to open them with that app (Downloads and Trash only; no drag to open)
- [v] Top bar: leaf menu, active app name, workspaces, clock
- [x] Status icons: find a way to show the Deskbar's tray icons in the top bar, or keep the Deskbar running in a corner (static glyphs only; Deskbar replicants gone)
- [v] A switch in the app to turn the layout on and off, bringing the Deskbar back when it is off
- [x] Zoomed windows: `BWindow::Zoom` leaves room only for the Deskbar (`src/kits/interface/Window.cpp`), and Haiku has no public way to reserve an edge of the screen. A zoomed window's tab goes under the top bar and its bottom under the dock. Propose a small upstream patch so zoom also leaves room for other reserved areas. Until it merges, the dock hides when a window overlaps it (zoomed windows still cover the dock and bar) (not started)
- [v] Try registering the top bar under the Deskbar's app signature, so it answers the Deskbar's frame and location requests and zoomed windows stay below it. This covers the top edge only (the dock app uses the Deskbar signature, so `BWindow::Zoom` uses the top bar frame; checked on the VM)
- [v] Window list and per-window actions: use the private calls in `WindowInfo.h` (`get_token_list`, `get_window_info`, `do_window_action`), as the Deskbar does. Running apps alone come from BRoster's public calls. Build against the private headers in `haiku_devel` and test again on each Haiku release (the dock reads windows through `get_token_list` and `get_window_info`; checked on the VM)
- [v] Leave the global menu bar out: it needs app_server and Interface Kit work, so it stays an idea in the mockup

**Done when** the dock and top bar can be turned on and off without logging out. Running apps and tray icons stay correct across launches, quits and workspace changes. A zoomed window leaves the top bar and dock visible.

**Needs first:** the look for colors. Shares app-finding code with the launcher. Zoomed windows need the upstream zoom patch, with the hiding dock as the fallback.

### 5. Nocturne Settings: one app for every part of the desktop

**Goal.** One preference app controls every part of Nocturne, and changes apply right away. The one exception is the control look: a new one reaches only apps started after the change. A single button returns Haiku to its stock look.

**Today.** It is drawn in [`settings.html`](../design/screens/settings.html) (Appearance page, with the choice of Nocturne Dark, Nocturne Sepia or stock Haiku, and of four font sets), [`settings-saver.html`](../design/screens/settings-saver.html) (Screen saver page, with the night sky group on, the widgets and the extension pack installed), [`settings-saver-photos.html`](../design/screens/settings-saver-photos.html) (the photos in one group, each on or off) and [`settings-saver-widgets.html`](../design/screens/settings-saver-widgets.html) (what each widget shows and where). It is a new app. Each Nocturne component would read its own settings file and watch it with Haiku's node monitor, so a change applies without restarting anything.

| Page | What people can change |
| --- | --- |
| Appearance | Nocturne Dark, Nocturne Sepia or the stock look, accent color (yellow by default), a font set (Inter with JetBrains Mono by default, IBM Plex, DejaVu, or Haiku's Noto fonts), then the plain, bold and fixed fonts and their sizes |
| Desktop | Wallpaper from `nocturne_wallpapers`, the screen saver's image groups or any picture, desktop icons on or off |
| Layout | Dock and top bar (default) or the Deskbar, dock size, auto-hide, pinned apps, clock format |
| Launcher | Shortcut key, which result groups show, the query footer |
| Screen saver | On or off (on by default, with night sky), groups on or off, time per image, transition and order, widgets (on or off, place and options, owner message), start delay, password, preview, the extension pack (install or remove) and single photos in each group |
| Apps | Starter and optional apps, installed or removed |
| Reset | Back to Nocturne defaults, or back to stock Haiku |

- [v] Define one settings file per component under `~/config/settings/Nocturne`, with defaults that match the design spec
- [x] Make the look, screen saver, launcher and dock watch their files and apply changes live (not done; Settings writes files, running parts do not watch them) (not started)
- [x] Build the window: page list on the left, the selected page on the right, Revert and Defaults at the bottom (window built; no Revert or Defaults)
- [v] Appearance page: pick Nocturne Dark, Nocturne Sepia or the stock look, set the accent color, pick a font set. Dark and Sepia use the same decorator and control look and swap only the color set. A font set fills in the plain, bold and fixed fonts, and each can still be changed; Haiku default restores Noto Sans and Noto Sans Mono
- [x] Picking IBM Plex or DejaVu installs `ibm_plex` or `dejavu` from HaikuDepot first and shows the download's progress. If the install fails, the current fonts stay. The Package Kit's install class is private API, so check whether Settings should use it, as HaikuDepot does, or run `pkgman install` (not started)
- [v] Check which Appearance settings need private Haiku calls. Three do: the window decorator (`set_decorator` in `DecoratorPrivate.h`), the control look (`set_control_look` in `InterfacePrivate.h`) and the system fonts (`_set_system_font_`, which is in no header, so Appearance declares it itself). Colors use the public `set_ui_colors`. Haiku's `haiku_devel` package includes the private headers, so Settings calls them directly. If one breaks in a later Haiku, Settings opens Appearance instead
- [x] After a switch between Nocturne and the stock look, offer to restart Tracker and Deskbar so they pick up the new control look. Appearance itself says a control look change has "No effect on running applications", so other apps change when reopened. A switch between Dark and Sepia changes only colors, so it applies at once (not started)
- [x] Desktop page: set the wallpaper the same way the Backgrounds preferences does (not started)
- [x] Screen saver page: edit the Nocturne saver's options and widgets, keeping the start delay and password in step with the ScreenSaver preferences (page exists; not click-tested)
- [x] Widgets page: turn each widget on or off, drag it to one of five places (the four corners and bottom center, up to four widgets each), and set its options, such as the clock format, the owner message text (up to 80 characters) and the Caps Lock and keymap warning, as drawn in [`settings-saver-widgets.html`](../design/screens/settings-saver-widgets.html) (not started)
- [v] Apps page: install and remove the optional apps through the Package Kit (built with `pkgman` in a progress window, not the Package Kit; checked on the VM)
- [v] Start with the Appearance page, and add each component's page as that component ships

**Done when** every setting in the mockup can be changed from the app and applies without logging out (a new control look reaches other running apps when they are reopened), and Reset brings back stock Haiku.

**Needs first:** the components it controls. It can start with the look and grow one page at a time.

### 6. HaikuDepot redesign: Discover view and app page

**Goal.** HaikuDepot opens on a Discover view with a featured app, a category sidebar and rows of app cards. The app page shows a large icon, a screenshot strip, what's new and a ratings breakdown.

**Today.** Both screens are drawn in [`depot-home.html`](../design/screens/depot-home.html) and [`depot-app.html`](../design/screens/depot-app.html). All the data they show is already served by the depot server, so most of the work is new layout.

- [x] Ask HaikuDepot's maintainers on the forum or mailing list whether they want this upstream, and agree on scope before writing code (not started)
- [v] Build HaikuDepot from the Haiku source tree and find where its views are laid out
- [v] Discover view: featured hero and category rows over the existing featured list and categories (built; see build-results section 20)
- [x] Icons on tiles: 32px icons on 48px tiles in cards, an 80px icon on a 104px tile on the app page, from the icons HaikuDepot already caches (not started)
- [x] App page: screenshot strip, ratings histogram, what's new box (not started)
- [x] Updates tab: use the same Package Kit solver as SoftwareUpdater, or open SoftwareUpdater (not started)
- [x] Nocturne bundle in the sidebar: read `nocturne_desktop`'s requires and show those apps with their install state. Generalize it as "bundles" if it goes upstream (not started)
- [x] Send the changes for review through Haiku's code review in small, separate patches (not started)

**Done when** the changes are merged into Haiku, or ship as a Nocturne build of HaikuDepot if upstream says no.

**Needs first:** the maintainers' answer. The code can start once scope is agreed.

### 7. SoftwareUpdater redesign: icons, changelogs, choosing updates

**Goal.** Updates are grouped into system and apps, each row shows the app's real icon, the version change, size and changelog, and people pick which updates to install.

**Today.** The screen is drawn in [`updater.html`](../design/screens/updater.html). Every piece builds on something Haiku already has: the depot server's changelogs, pkgman's updates of named packages, and the restart flag the updater already reads.

- [x] Raise it in the same conversation as HaikuDepot, since both touch package UI (not started)
- [x] Real app icons on 44px tiles: take the icon from HaikuDepot's cache or the installed app's file. Fall back to the generic package icon for packages that are not apps, such as Haiku itself (not started)
- [x] Changelog: fetch it from the depot server with the same call HaikuDepot makes, and show the package summary when offline (not started)
- [x] Checkboxes: pass the selected package names to the existing update job (not started)
- [x] Groups: system updates that need a restart, then apps. Mark apps that are running, found through BRoster (not started)
- [x] Send each change for review as its own patch, so one can merge without the others (not started)

**Done when** a system update and an app update show in their own groups with icons and changelogs, and installing only the app update leaves the system update waiting.

**Needs first:** the same maintainer answer as HaikuDepot. Shares the icon and changelog code with it.

### 7b. Updates widget in the top bar

A mark in the top bar when Haiku has updates, a click opens SoftwareUpdater. Plan: [`plan-updates.md`](plan-updates.md) (researched, not built).

### 8. App bundle packages: build, test and publish

**Goal.** One install gets the whole Nocturne desktop: the look, the screen saver, the launcher, the dock, Nocturne Settings, the starter apps and the wallpapers. Optional apps come in a separate package.

**Today.** Version 0.3-1 of `nocturne_desktop` (Firefox, plus the Inter and JetBrains Mono fonts), `nocturne_wallpapers` (12 dark wallpapers: space images and Pepper&Carrot art) and `nocturne_desktop_extras` (LibreOffice) is in [`packages/nocturne_desktop`](../packages/nocturne_desktop). The screen saver's photos have their own script, [`packages/nocturne_screensaver/build.sh`](../packages/nocturne_screensaver/build.sh), for `nocturne_screensaver_images` and the optional `nocturne_screensaver_extras`. `nocturne_desktop` requires `nocturne_wallpapers`. The build script was checked with a stand-in for Haiku's `package` tool but has not run on Haiku.

- [x] Run `build.sh` on Haiku x86_64 and install the packages with pkgman (built on the VM; pkgman install not tested)
- [x] Run the screen saver's `build.sh` on Haiku, install both image packages, and check that removing the extension pack leaves the standard photos in place (images and extras packages built; install not tested)
- [x] Check that the wallpapers show up in Backgrounds under Image > Other… > wallpaper > nocturne, and that each one fills a 16:9 and a 16:10 screen when set to "Scale to fit"
- [x] Check that pkgman pulls in Firefox, LibreOffice, Inter and JetBrains Mono, and that removing a Nocturne package leaves them installed (not started)
- [x] Install on a fresh Haiku to make sure nothing depends on a developer setup (not started)
- [x] Add `nocturne_theme`, the screen saver, the launcher, the dock and Nocturne Settings to `nocturne_desktop`'s requires as each one ships (not started)
- [x] Choose where to publish: a recipe in HaikuPorts, or a Nocturne repository that people add with `pkgman add-repo` (not started)
- [x] Publish 1.0 and write install steps in the README (not started)

**Done when** a fresh Haiku install gets the full Nocturne desktop from HaikuDepot or a single pkgman command.

**Needs first:** nothing for testing. Each shipped component adds a line to the requires list.

### 9. Next round: wallpapers, system monitor, screenshots, dock hiding, cursor, package image

Six requests from December 12. Nothing here is started. The inspiration pictures are in [`design/inserpation`](../design/inserpation): Ubuntu 22.04's low-poly jellyfish wallpaper, its dock, and its screenshot tool.

**Dock redesign from this round (done, checked on the VM).** Beyond the six requests, the dock itself changed:
- [v] Flat bar: no tile behind each icon, icons at 32 px on the small dock (design: [`dock-flat.html`](../design/screens/dock-flat.html))
- [v] Transparency: the bar is drawn over a copy of the desktop taken behind it, with a Dock transparency slider (0 to 80 percent, 25 by default). app_server has no alpha between windows, so the copy is taken when the dock is placed, moved or resized and goes stale if the wallpaper changes
- [v] Livelier icons (option C of [`dock-effects.html`](../design/screens/dock-effects.html)): more color and light at load time, a halo on the hovered icon, and an accent glow under running apps, with an Icon brightness slider (50 by default)
- [x] Redraw the Launcher icon without the dark square built into it, and update the demo and mockups to the flat dock (not started)


**1. Wallpapers: a list of quiet lighthouse pictures, one for all desktops or one for each**

**Goal.** Nocturne Settings gets a Wallpaper page. The pictures have little detail: a geometric, low-poly lighthouse in the middle, in the spirit of Ubuntu's jellyfish. The default gives each workspace its own picture, a slight variation of the same lighthouse, and one switch applies a single picture to every workspace.

**Today.** The 12 space and art wallpapers in `nocturne_wallpapers` are picked at install. `nocturne_wallpaper` sets one picture for the desktop. The crescent lighthouse icon and the splash are the first pieces of the lighthouse look.

- [x] Draw the set: a geometric lighthouse (low-poly facets, night colors from the palettes) as one scene with about 8 variations: moon, beam direction, shooting stars, color shift. Output 2560×1600 JPEG or PNG, plus a Sepia and a Dracula tint of each. No photo, so no license text is needed
- [x] Package them as `nocturne_wallpapers` (or a second package) with a list file, like the photos
- [x] Wallpaper page in Nocturne Settings: a grid of thumbnails, a choice of "same picture on all workspaces" or "a different one on each", and a placement choice (fit, fill, tile)
- [x] Per-workspace pictures: find how Haiku stores a workspace's background (the Desktop folder's `be:bgndimginfo` attribute holds one entry per workspace) and write all of them from `nocturne_wallpaper`. Check on a switch of workspace on the VM
- [x] Default on a fresh install: workspace 1 to 4 each get a different lighthouse variation
- [x] Palette switch: changing Dark, Sepia or Dracula swaps to the matching tint

**Done when** the page lists the pictures, a click sets one or all workspaces, a switch of workspace shows the right picture, and a fresh install starts with four different lighthouses.

**Needs first:** the lighthouse drawing script (extends `make_lighthouse_icons.py`).

**2. System monitor: a nicer app for the CPU bar**

**Goal.** Clicking the CPU meter in the top bar opens a good-looking monitor, like Ubuntu's System Monitor, not Haiku's ActivityMonitor.

**Today.** The meter opens ActivityMonitor, which looks old and ignores the palette (it is one of the three stock apps that need a patch, see the risks table).

- [x] Look for an existing nicer monitor on HaikuPorts or HaikuDepot (`pkgman search`): try each one and judge it on looks, palette support and speed. Note the result here
- [x] If there is none that fits, build a small Nocturne monitor: CPU per core, memory, network, and a process list with Kill, in Nocturne's colors and flat controls. It reuses the CPU and memory code of the dock's meter
- [x] Make it the default of the CPU bar: the click and the meter's menu open it, with ActivityMonitor still in the menu
- [x] Add it to the package and the Apps page

**Done when** a click on the CPU meter opens the new monitor in the current palette, and it shows live numbers for every core.

**Needs first:** nothing. The upstream ActivityMonitor patch stays as a separate item.

**3. Screen capture in the top bar**

**Goal.** A capture button in the top bar, as Ubuntu has one, that starts a screenshot.

**Today.** Haiku has the Screenshot app in `/boot/system/apps/Screenshot`, signature `application/x-vnd.haiku-screenshot`. It captures the screen, a window or a selection, can delay, and saves to a folder or the clipboard (the Print Screen key starts it). It needs no install. The dock pins HaikuDepot already; this round adds Screenshot to its default list.

- [v] Top bar button: a camera glyph that launches Screenshot, with a right-click menu for Whole screen, A window, A selection and Delay. Check the app's command-line options and message codes first, so the menu skips its own window when it can (a click opens Screenshot, a right click offers a selection, the whole screen, the active window in 3 seconds and the clipboard; the options are Screenshot's `-a`, `-d`, `-w`, `-c`)
- [v] Look: match the Ubuntu tool in `design/inserpation/screenshot-tool.png`: selection, screen, window and a shutter button. Haiku's own window is used until a small Nocturne capture window is worth building (the stock Screenshot window is used for now; its labels are unreadable in the Nocturne palette, so it needs the same kind of small patch as ActivityMonitor)
- [x] Add Screenshot to the dock's default items (level 4 of the seeding), and Iceweasel to the install (package requires and `install.sh`)
- [x] Show it in the demo and the design mockups

**Done when** a click on the top bar button takes a screenshot and shows it in the Screenshot app, and the button follows the palette.

**Needs first:** nothing.

**4. Dock: hide when a window covers it, show on hover**

**Goal.** The bottom dock slides away when an app window is over it, and comes back when the mouse touches the bottom edge, or when no window covers it any more.

**Today.** The dock has a manual "hide when the mouse leaves" option, and a 4 px strip to bring it back. The demo already has the covered-window behavior (`dockAway()`). The real dock does not.

- [v] Detect covering windows with `get_token_list` and `get_window_info` (already used for the window list): a visible, non-minimized window of another app whose frame overlaps the dock's rectangle on the current workspace (checked on the VM)
- [v] Hide with the same slide as autohide, and show again when no window covers the dock (a window closed, moved or minimized, or a workspace change) (checked on the VM)
- [x] Show on hover: moving the mouse to the bottom 4 px strip brings it back while a window is over it, and it hides again when the mouse leaves
- [v] Make it the default and add a setting: Always show, Hide when a window covers it (default), Always hide (`coverhide`, on by default; the Layout page and the dock's right-click menu have the check, so the three-way choice became two checks)
- [x] Check zoomed windows, full-screen windows and the Deskbar layout (no effect there)

**Done when** a maximized window hides the dock, the bottom edge brings it back, and closing the window shows it without a mouse move.

**Needs first:** nothing.

**5. Mouse pointer: an arrow instead of the hand**

**Goal.** The default pointer is an arrow, as in Windows and Ubuntu, not Haiku's hand.

**Today.** Haiku's default cursor is the hand. app_server loads cursors through its cursor manager, and apps can set their own with `BCursor` or `BView::SetViewCursor`. Whether a system-wide cursor set can be changed from user settings is not checked yet.

- [v] Find where Haiku keeps the default cursor (the `B_CURSOR_ID_SYSTEM_DEFAULT` bitmap in app_server, or a cursor set setting) and whether a user can override it without patching app_server. Haiku's Mouse preferences have no pointer theme, so look at the Cursors in app_server's `CursorManager` and at HaikuPorts for a cursor theme package Result: app_server has a cursor manager that can load a whole cursor set (`CursorManager::SetCursorSet`, set files like the ones in Haiku's `data/artwork/cursors`), but nothing calls it: there is no user setting, no message in `ServerProtocol.h` and no file it reads. The hand is built in. Apps can set a pointer only for their own windows (`BView::SetViewCursor`, `BApplication::SetCursor`). So a system-wide arrow needs a small app_server patch (read a cursor set from `~/config/settings/system/app_server` at start); it cannot be done from Nocturne alone on today's Haiku
- [x] Draw a flat arrow (white with a dark outline, plus a dark version for light backgrounds) in Nocturne style, in the same cursor format as Haiku's (a 16×16 and a 32×32 bitmap, with a hot spot)
- [x] Apply it from Nocturne Settings (Appearance), and back to the hand on Stock Haiku. If a system-wide change needs an app_server patch, send it upstream and ship the pointer as an optional add-on until it merges
- [x] Check the text, resize, busy and drag pointers still look right next to the new arrow

**Done when** the pointer is an arrow on the desktop and in Haiku's own apps, and Reset returns the hand.

**Needs first:** the research task. If it fails, the fallback is a Nocturne pointer only inside Nocturne's own apps.

**6. HaikuDepot shows no image for the Nocturne package**

**Goal.** Opening `nocturne-0.4-1-x86_64.hpkg` in HaikuDepot shows a picture in the screenshot box, as Ubuntu's software center does.

**Today (checked on the VM).** The box says "No screenshot available", for Inkwell as well. HaikuDepot does not read screenshots from a package file. It downloads them from the HaikuDepot server by package name, for packages that sit in a repository and have screenshots uploaded there. A local package cannot carry one. The welcome window in Nocturne Settings shows the splash after install, as a stand-in.

- [x] Read the HaikuDepot code that fills the box (`PackageScreenshotRepository`, `ScreenshotCoordinate`) and the server's screenshot upload (haikudepotserver web interface) to find what a package needs
- [x] Publish Nocturne in a repository HaikuDepot reads: a HaikuPorts recipe for `nocturne` (the source is on GitHub), or a repository of our own that people add to HaikuDepot. Then upload the splash and two or three screenshots on the package's page in the HaikuDepot server
- [x] Add screenshots of the real desktop (Settings, dock, launcher, screen saver) to `design/screenshots` for the upload, 1280×720 or smaller
- [x] If publishing is not wanted yet: add an option in HaikuDepot's own code (a small upstream patch) to read a `.png` stored in the package's `documentation` folder for local packages, and send it as a proposal

**Done when** the package page in HaikuDepot shows the Nocturne splash and screenshots, or the proposal is sent upstream.

**Needs first:** a decision on where Nocturne is published (HaikuPorts recipe or own repository).

## Milestones and order of work

The forum feedback comes first, because it settles the design and opens the conversation with HaikuDepot's maintainers. After that, each layer ships as its own update to `nocturne_desktop`.

The [live demo](../design/showcase/demo.html) is made for the forum post. For about a minute a scripted pointer works the desktop, and the top bar (clock, workspaces, network, volume, window list), the dock (drag, add, remove and the 15 item limit), start button, windows, launcher, Nocturne Settings and screen saver react to its clicks and keys, including the switch from dark to sepia. The demo opens with the top bar and dock; the Deskbar stays available in Settings. Readers can take over with their own mouse. To share it in the post, it needs a public host or a screen recording.

![Forum feedback settles the design, then each layer ships on its own](images/roadmap.png)

The HaikuDepot and SoftwareUpdater work runs alongside the Nocturne apps and can merge at any point. No dates are set yet.

The December 12 round (component 9) goes in this order: the dock hiding (4) and the screenshot button (3) first, because they are small and need nothing; then the wallpapers (1), which need drawing; then the pointer research (5), the system monitor survey (2) and the package image (6), which each start with a look at what Haiku allows.

## Risks and open questions

The largest risk is the HaikuDepot and SoftwareUpdater work, because it depends on other people's agreement. Everything else has a fallback that keeps Nocturne usable.

| Risk or open question | Affects | Fallback |
| --- | --- | --- |
| HaikuDepot and SoftwareUpdater maintainers may not want the redesign upstream | 6, 7 | Upstream only the small additions (icons, changelogs, choosing updates), and ship the layouts as Nocturne builds |
| app_server has no compositing, so no alpha between windows | 3, 4 | Every surface stays square and opaque. The launcher uses a darkened screenshot as backdrop, or no dim |
| Deskbar tray icons live inside the Deskbar | 4 | Keep the Deskbar running in a corner next to the top bar |
| Global menu bar needs app_server and Interface Kit work | 4 | Left out of this plan. It stays an idea in the mockup |
| A zoomed window covers the dock and top bar, because zoom leaves room only for the Deskbar | 4 | Send a zoom patch upstream. Until it merges, the dock hides when a window overlaps it, and people who mind can keep the Deskbar layout |
| Some apps set their own colors and ignore the system colors. A source check found three stock apps that need small patches: ActivityMonitor, People and SoundRecorder | 1 | Send the patches upstream as dark-mode fixes. Until they merge, those apps show light patches in a dark window but stay usable |
| Some apps set their own colors, so a fix for the dark palette can still fail in sepia | 1 | Check each app in both palettes. Both palettes fill the same system color roles, so most fixes work for both |
| Screen saver photos must be free to share in a package | 2 | Only photos under CC0, CC BY, CC BY-SA or the public domain, each with its source recorded. A photo whose license turns out to be wrong is removed from `images.tsv` |
| Screen saver images make a large download | 2, 8 | The 36 photos are about 18 MB at up to 1920×1200 and get their own package, `nocturne_screensaver_images`, like `nocturne_wallpapers`. The 60 extra photos go in the optional `nocturne_screensaver_extras`, about 30 MB |
| The notification server keeps no history, so the notification count widget has nothing to count | 2 | The widget is off by default. Propose a notification history upstream, or drop the widget |
| Screen saver widgets could show private text on a locked screen | 2 | With a password on, widgets show counts only. Mail and notifications are off by default. The owner message is the only free text, and only the person who writes it decides what it says |
| A font package could leave HaikuDepot or fail to install | 1, 5 | All four sets are HaikuPorts packages today. If one goes missing, package it with its Open Font License. Settings keeps the current fonts when an install fails, and the Haiku default set (Noto) is always installed |
| Switching the decorator, control look and fonts, and the dock's window list, use private Haiku calls that can change between releases | 4, 5 | Build against the private headers in `haiku_devel` and test again on each Haiku release. If a look call breaks, Nocturne Settings opens Appearance instead |
| A new control look has no effect on apps already running | 1, 5 | A switch between Dark and Sepia changes only colors, which apply at once. A switch between Nocturne and the stock look restarts Tracker and Deskbar, and other apps change when reopened |
| Firefox and LibreOffice are only built for x86_64 | 8 | The look, screen saver, launcher and dock can still be built for 32-bit, without the app bundle |
| The community may prefer Nocturne as an add-on, not a new default | All | Nocturne stays optional and never replaces the stock look |
