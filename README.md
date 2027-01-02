# haiku-nocturn-desktop
reconceptualizing Haiku desktop design and usability 

## Install

![Nocturne](design/assets/splash.png)

### Systems

Nocturne runs on Haiku (R1/beta6 and the nightlies) and on [RenkuOS](https://github.com/idumych/Source), a fork of Haiku, both x86_64. It is the same package and the same installer on both. The few places that differ ask the system which one it is (a folder called `renkuos` in `/boot/system/data` marks RenkuOS): the build fetches the source of app_server from the right project, the windows say "stock RenkuOS" instead of "stock Haiku", and the logs name the system and its build. Both are tested: `make test` in the app folders, and the package installed, turned on and removed again on each. RenkuOS has an older C++ library (libstdc++ 6.0.32) than Haiku (6.0.34), and a program built on Haiku can ask for a version RenkuOS lacks (release 0.5-123's dock did and did not start there). A package built on RenkuOS runs on both, so the release has one `.hpkg` for both systems and it is built on RenkuOS (`scripts/ci/check-package --portable` fails a package that is not).

### As a package (like any Haiku app)

Download `nocturne-0.5-576-x86_64.hpkg` (Haiku and RenkuOS, 64-bit) or `nocturne-0.5-576-x86_gcc2.hpkg` (32-bit Haiku, see [docs/32-bit.md](docs/32-bit.md)) from the [latest release](https://github.com/danielonet/haiku-nocturn-desktop/releases/latest) and open it. HaikuDepot shows the package and installs it into `/boot/system` (it also fetches the Inter and JetBrains Mono fonts). Then open **Nocturne Settings** from the Deskbar's Applications menu. Its welcome window shows the Nocturne splash and a **Turn on Nocturne** button, which switches the desktop to the dark palette, the window look, the dock and top bar, and starts Nocturne at login.

The first install turns Nocturne on by itself (a post-install script of the package runs `nocturne_activate`, which also switches on Haiku's screen saver when it is off); an update or a reinstall keeps your settings and your choice of look, restarts the dock, the launcher and the window look so that the new version is used, and removes a copy that `install.sh` or `get-nocturne.sh` left in `~/config/non-packaged`, because that copy would be used instead of the package. Open **Nocturne Settings** from the Deskbar's Applications menu to change anything, or to turn Nocturne on again. To go back to stock Haiku, use Nocturne Settings > Reset > Stock Haiku. To remove Nocturne completely, open the **Uninstall Nocturne** icon on the desktop (it asks first), use Nocturne Settings > Reset > Remove Nocturne (or run `nocturne_uninstall`): it restores the stock look, deletes every Nocturne file in your home folder, old installs included, and uninstalls the package. Every Nocturne program writes a short log to one folder, `~/config/settings/Nocturne/logs` (one file per program: start, close, errors, and a stack trace for every exception or crash; each file is kept under about 200 KB). If something goes wrong, run `nocturne_logs --report` in a Terminal: it writes one file, `~/Desktop/nocturne-report-DATE.txt`, with the logs, the system and the settings (the weather place is left out) to send along with the bug report. `nocturne_logs --errors` shows only the errors, and `nocturne_logs --clear` deletes the logs. If Nocturne is stuck, or something stayed behind after uninstalling it (the launcher or dock hangs, the window look or the start at login is still there), open a Terminal and run `nocturne_purge --yes`. It kills every Nocturne program, switches the window look, colors, fonts and wallpaper back to stock, brings the Deskbar back, removes the package, every Nocturne file, the settings and the start at login, and lists anything still named Nocturne (your old settings are kept in `~/nocturne-purge-backup-DATE`). `--dry-run` only shows what it would do. It needs nothing installed, so it also works after the package is gone: `curl -fsSL https://raw.githubusercontent.com/danielonet/haiku-nocturn-desktop/main/scripts/nocturne_purge | sh -s -- --yes`. Reboot afterwards. HaikuDepot's screenshot box stays empty for a package opened from a file: screenshots are served by the HaikuDepot server for packages in a repository, so the splash is shown by Nocturne's own welcome window instead. The package leaves out the 60-photo extension pack; use the release download or `install.sh --extras` for it. `nocturne_extras` installs programs that go well with Nocturne: the Claude command line tool (with Node.js and npm), Firefox and the Inkwell text editor (the package of the newest release on its GitHub page). Name the ones you want (`nocturne_extras claude inkwell`), or give none for all three; each one that is already installed is skipped. Nocturne Settings > Apps > Optional apps > Install... shows the list and installs the ones you tick. The Claude tool is version 2.1.112, the last one that is plain JavaScript: later versions need a program built for the system, and there is none for Haiku. `install.sh --extras` runs it too. What it installs is written to `~/config/settings/Nocturne/extras`, and the uninstall (`nocturne_uninstall`, the desktop icon, Nocturne Settings > Reset) asks in the Terminal, once for each (Node.js, Claude, Firefox, Inkwell), whether to remove those too; programs you had installed yourself are never touched.

**Nocturne Disk Usage** shows what takes up room on a disk as a ring chart, with the largest folders beside it. A click shows a folder's or file's size, dates, permissions and attributes, and you can move it to the Trash after being asked.

**Nocturne Depot** is a store for the packages of the Haiku depot: a header like the one of Nocturne Updates, with tiles (a ring, a number and a label) for Featured, All packages and Installed, and switches for applications, libraries and tools, development files and debug information, a search box, a category menu and cards with icons and ratings, and a bar with all that is known of the picked package. Menus start Haiku's repository settings and the updates, and choose which kinds of package are listed. It can browse and search; installing comes next.

**Nocturne Keymap** shows the keyboard with what each key gives in the key map in use, with the keys lighting up as you press them. Pick one of the key maps of the system or your own, open or save a key map file, show what the dead keys make, and switch the Command and Control keys for the Windows/Linux habit. It is dark on the dark palettes and light on Sepia, and it is what the keyboard icon in the top bar opens. Editing the characters of single keys is not in it yet; Haiku's own Keymap preferences still does that.

**Nocturne Files** is the file manager of the Nocturne look, after the Tracker concept in the design sheet. The left side lists the disks and bookmarks (Home, Desktop, the usual folders of your home folder, the Trash, and any folder you add with File > Add to Bookmarks), the bar above the files shows the folder as a trail of names that you can click, with back, forward and up buttons, the choice between icons and a list with Name, Size, Modified and Type columns (click a heading to sort), and a search field that filters the names. The status line shows the number of items, the selection and the free space. It opens folders and files, makes new folders, renames, moves to the Trash (Tracker's Restore works on it), moves items by drag and drop on the same disk, and updates the folder when another program changes it. When a picture is the only thing selected, a panel on the right shows it (with its name, its size in pixels and on disk); when a sound is selected, the panel holds a small Nocturne Player with the two analog VU gauges, a bar to move through the sound, the play button and the volume. The sound is loaded and waits for the play button. Tracker still runs, because it draws the desktop icons and the Trash, but it never shows a folder: at login `nocturne_start` turns on Tracker's setting for the full path in the title bar (`nocturne_tracker on`, which restarts Tracker the first time and keeps your old value), and **Nocturne Folder Guard**, a small program without a window, closes every Tracker folder window within a third of a second and shows the folder in Nocturne Files instead. Uninstall and the purge script turn the setting back (`nocturne_tracker off`). A new install puts **Nocturne Files**, **Nocturne Depot**, **Nocturne Player** and **Uninstall Nocturne** on the desktop in place of Haiku's own shortcuts (Home, HaikuDepot, BeBook, Quick Tour, User Guide); those are moved to `~/config/settings/Nocturne/desktop-backup` and come back when Nocturne is uninstalled or purged. The files and folders get a new icon set in the same style (amber folders, cream pages for text, code, pictures, sound, film and documents, boxes for archives and packages, a gear for programs). `nocturne_sysicons` writes them to your own file type database (`~/config/settings/mime_db`), so Tracker, the file panels and Nocturne Files all show them, and it makes Nocturne Files the program that opens folders when a program asks the system to. `nocturne_sysicons --restore` (and Reset, Uninstall and the purge script) puts Haiku's icons and Tracker back, and an icon you had chosen yourself for one of these types comes back too. Tracker caches its icons, so the desktop icons change at the next login. Not every file type has a new icon yet: about 40 of Haiku's 190 types do, and the icons of programs stay as they are.

Build it yourself on Haiku with `sh packages/nocturne/build.sh`.

### When Haiku or RenkuOS updates

The window look and the control look are built against the private code of one Haiku revision, so they load only on a revision that was tested (Haiku hrev59866 to hrev60764, RenkuOS hrev60072+1180 for release 0.5-576). On any other revision they refuse to load: windows and controls keep the system's own look, the desktop does not crash, and the rest of Nocturne (dock, launcher, programs, colors, wallpapers) keeps working. `~/config/settings/Nocturne/logs/look.log` says why. To try the look on an untested revision, create the file `~/config/settings/Nocturne/allow-untested` and restart the desktop. The plan behind it is [docs/haiku-compatibility-plan.md](docs/haiku-compatibility-plan.md).

### Releases

A tag with a plain version (`v0.5.69`) is a release and is marked Latest; the download links on this page point at it. A tag with `-rc` (`v0.6.0-rc.1`) is a pre-release, a build to try that is not marked Latest. Every release is checked on a Haiku VM with `scripts/verify` before it goes out (the levels are in [docs/stability-plan.md](docs/stability-plan.md), the steps in [docs/release-checklist.md](docs/release-checklist.md)); each release says which level passed and what was not tested. No release has passed the `stable` level yet, because that level is not built.

### From a release (no compiler needed)

Download `nocturne-0.3-x86_64.tar.gz` from the [latest release](https://github.com/danielonet/haiku-nocturn-desktop/releases/latest), then in Terminal:

```
tar xzf nocturne-0.3-x86_64.tar.gz
cd nocturne-0.3-x86_64
./install.sh
```

The download holds the built programs, the screen saver photos (and the extension pack, with `./install.sh --extras`) and the wallpapers. It installs for your user only, and only the fonts need the network.

### From the source

On Haiku or RenkuOS (x86_64), open Terminal and run:

```
curl -fsSL https://raw.githubusercontent.com/danielonet/haiku-nocturn-desktop/main/get-nocturne.sh | sh
```

This fetches the repository to `~/nocturne`, builds Nocturne and installs it for your user only (into `~/config/non-packaged`; nothing under `/boot/system` is touched). The first run takes a few minutes: it installs the build tools and the Inter and JetBrains Mono fonts with `pkgman`. Run it again to update. Options go after `--`, for example `sh -s -- --extras` for the extra screen saver photos. To go back to stock Haiku, run `~/nocturne/uninstall.sh` (it removes everything, the package too) or use Nocturne Settings > Reset.

To install from a clone you made yourself: `git clone https://github.com/danielonet/haiku-nocturn-desktop && cd haiku-nocturn-desktop && ./install.sh`.

## Design

Nocturne is a flat look for Haiku, in a dark and a sepia palette, that keeps the BeOS yellow window tab and adds a query-powered launcher, an optional bottom-center dock, a screen saver and one app for every setting.

- [`design/index.html`](design/index.html): the spec, with both palettes, type, components, icons and what Haiku supports today
- [`design/screens/desktop.html`](design/screens/desktop.html): desktop with top bar, dock, Tracker and Terminal
- [`design/screens/apps.html`](design/screens/apps.html): stock apps (DeskCalc, StyledEdit, MediaPlayer, ActivityMonitor) in the Nocturne look
- [`design/screens/launcher.html`](design/screens/launcher.html): launcher overlay with live query results
- [`design/screens/dock.html`](design/screens/dock.html): top bar and bottom-center dock with a start button
- [`design/screens/depot-home.html`](design/screens/depot-home.html): HaikuDepot redesign, home view
- [`design/screens/depot-app.html`](design/screens/depot-app.html): HaikuDepot redesign, app page
- [`design/screens/updater.html`](design/screens/updater.html): SoftwareUpdater redesign
- [`design/screens/screensaver.html`](design/screens/screensaver.html): screen saver with a night sky photo, the clock and widgets (moon and sunrise, now playing, battery, updates, away since, haiku of the day and an owner message)
- [`design/screens/settings.html`](design/screens/settings.html): Nocturne Settings, the app for every setting, on its Appearance page, where you pick Nocturne Dark, Nocturne Sepia or stock Haiku, the accent color and a font set (Inter with JetBrains Mono by default, IBM Plex, DejaVu or Haiku's Noto fonts)
- [`design/screens/settings-saver.html`](design/screens/settings-saver.html): Nocturne Settings on its Screen saver page: on by default with the night sky group, plus the widgets to show, with the extension pack installed
- [`design/screens/settings-saver-photos.html`](design/screens/settings-saver-photos.html): Nocturne Settings choosing single photos in the night sky group, standard and extension pack
- [`design/screens/settings-saver-widgets.html`](design/screens/settings-saver-widgets.html): Nocturne Settings choosing what each screen saver widget shows and where it goes
- [`design/screens/screensaver-unlock.html`](design/screens/screensaver-unlock.html): the password prompt over the screen saver: a glass panel with a window tab, a button that shows the password, a Caps Lock warning, the keymap and the owner message

Open the files in a browser. Each screen is a 1440×900 mockup in plain HTML and CSS. Use the Palette switch in the bottom-right corner to see a screen in dark or sepia, or add `?palette=sepia` to its address. The spec page passes the choice on to the screens it opens. PNG screenshots of each screen are in [`design/screenshots`](design/screenshots), with the sepia ones in [`design/screenshots/sepia`](design/screenshots/sepia).

### Live demo

[`design/showcase/demo.html`](design/showcase/demo.html) is a working Nocturne desktop in one page. For about a minute a scripted pointer moves over it and sends real mouse and key events, and the desktop reacts through its own event handlers:

- clicking a window gives it the yellow tab, and windows drag by their tabs
- Settings > Appearance > Window header switches the tab to a bar across the window, with minimize, zoom and close on the right
- double-clicking a file in Tracker opens it in StyledEdit
- ⌘ Space opens the launcher, which filters apps, mail, people and files as it types and also searches Haiku's User Guide (the Handbook) for the words: a hit shows the page and the text around the words, and opens in a Nocturne reader window instead of Haiku's help viewer, with the words marked, links to other pages of the guide, and Back and Forward (Alt + left and right arrow). The guide is read in the language of the system, English when there is none; Nocturne Settings > Launcher can turn the Handbook off
- reading a mail lowers the unread count on the Mail dock tile
- the Haiku menu in the top bar opens Nocturne Settings from Preferences
- Settings switches the palette to sepia; the top bar and dock are the default layout, and the Deskbar stays available as an option
- the dock's icons grow under the mouse like a fisheye (the one under the mouse most, its neighbours less) without the bar changing width; it is off for the smallest size and can be turned off in the dock's right-click menu (Magnify icons)
- the start button at the left end of the dock opens the launcher, and a right-click opens the Haiku menu
- the dock names each app on hover and marks the running ones on the desktop shown: each desktop has its own list of open apps
- right-click a dock icon to open, close or move the app to another desktop; a double click closes a running app
- the bottom-left corner starts the screen saver, which wakes to the password prompt with its Caps Lock warning

Click anywhere on the desktop to take over with your own mouse and keyboard; Alt or Ctrl + Space opens the launcher. The buttons under the desktop jump to each part. As on Haiku, which has no compositor, only the pointer moves smoothly: windows, menus and palette changes are instant.

Adding `?render` to the address hides the controls and moves the demo only when `window.renderAt(seconds)` is called, for exact screenshots or a frame-by-frame recording.

### Icons

Nocturne keeps Haiku's own icons, so the mockups show the real ones. [`design/tools/make_icons.py`](design/tools/make_icons.py) converts them from Haiku's vector icon format to SVG in [`design/icons`](design/icons). The icons are listed in [`icons.tsv`](design/icons/icons.tsv). Haiku's icons come from a Haiku source checkout, and other apps' icons come from HaikuDepot's server. To add an icon, add a row and run `python3 design/tools/make_icons.py --haiku /path/to/haiku`. It needs only Python 3.

## Screen saver photos

The screen saver shows photos in five groups: night sky, lighthouses, winter forest, rain and forest. There are 12 in each, all from Wikimedia Commons, in [`packages/nocturne_screensaver/images`](packages/nocturne_screensaver/images).

| Group | Photos | Licenses |
|---|---|---|
| Night sky | Milky Way, star trails and auroras | CC BY-SA 4.0, CC BY 4.0, CC0, public domain |
| Lighthouses | Lighthouses at night, dusk and dawn | CC BY-SA 4.0, CC BY-SA 3.0, CC BY 2.0, CC0 |
| Winter forest | Snowy and frosted woods | CC BY-SA 4.0, CC BY-SA 3.0, public domain |
| Rain | Rain on windows, wet streets at night, storm clouds | CC BY-SA 4.0, CC BY-SA 3.0, CC BY 2.0, CC BY 3.0, CC0, public domain |
| Forest | Sunbeams, misty woods, the Amazon canopy, sequoias | CC BY-SA 4.0, CC BY-SA 2.0, CC BY 2.0, CC0 |

Each photo keeps its credit in its file name, its EXIF data and [`CREDITS.txt`](packages/nocturne_screensaver/images/CREDITS.txt). The license texts are in [`licenses`](packages/nocturne_screensaver/licenses). To change the set, edit [`images.tsv`](packages/nocturne_screensaver/images.tsv) and run `python3 make_images.py` (needs Pillow). The screen saver add-on is not written yet; the photos have their own packages, described below. The night sky group is the only one on by default.

### Weather

The top bar shows the weather, and the screen saver, which is also the lock screen, picks its photo group from it. Type a city and country on the Weather page of Nocturne Settings. The weather comes from [Open-Meteo](https://open-meteo.com) (open source, no account or key, data CC BY 4.0), fetched with `curl`. Only the city name and its coordinates are sent. By default rain at night shows the rain photos, rain by day the lighthouses, a dry night the night sky and a dry day the forest, and snow shows the winter forest. The Weather page can change each of these and can force one group. Haiku's own [Weather](https://github.com/humdingerb/Weather) app is optional: with it installed, the top bar menu can open it for the full forecast.

### Extension pack

An optional extension pack adds 20 photos to each of the first three groups, 60 in all (about 30 MB), so each of those groups has 32. They are in [`packages/nocturne_screensaver_extras/images`](packages/nocturne_screensaver_extras/images), credited the same way, with their own [`CREDITS.txt`](packages/nocturne_screensaver_extras/images/CREDITS.txt) and [`licenses`](packages/nocturne_screensaver_extras/licenses).

| Group | Photos | Licenses |
|---|---|---|
| Night sky | More Milky Way, auroras and star trails, plus nebulae from ESO's telescopes | CC BY 4.0, CC BY-SA 4.0, CC BY 3.0, CC BY-SA 2.5, CC0, public domain |
| Lighthouses | Lighthouses at night, dusk and by day | CC BY-SA 4.0, CC BY-SA 3.0, CC BY-SA 2.0, CC BY 3.0, CC0 |
| Winter forest | Snowy woods, frosted hills and bogs | CC BY-SA 4.0, CC BY-SA 3.0, public domain |

To build both image packages on Haiku:

```sh
cd packages/nocturne_screensaver
./build.sh
pkgman install build/nocturne_screensaver_images-0.3-1-any.hpkg
pkgman install build/nocturne_screensaver_extras-0.3-1-any.hpkg   # optional
```

They install into `/boot/system/data/artwork/screensaver/nocturne`, one folder per group. In Nocturne Settings, each group's photos can be turned on or off one by one.

## Plan

[`docs/work-plan.md`](docs/work-plan.md) breaks the work into eight components, stacked in build order, with tasks, done-when checks, milestones and risks.

## App bundle

Installing Nocturne also installs a set of apps and fonts from HaikuDepot and a set of wallpapers. The apps and fonts come through packages that hold no programs and list them as requirements:

| Package | Installs | List |
|---|---|---|
| `nocturne_desktop` | Firefox, the Inter and JetBrains Mono fonts, plus `nocturne_wallpapers` | [`apps.txt`](packages/nocturne_desktop/apps.txt), [`fonts.txt`](packages/nocturne_desktop/fonts.txt) |
| `nocturne_wallpapers` | 12 dark wallpapers: space images and Pepper&Carrot art | [`wallpapers.tsv`](packages/nocturne_desktop/wallpapers.tsv) |
| `nocturne_desktop_extras` (optional) | LibreOffice, plus everything in `nocturne_desktop` | [`extras.txt`](packages/nocturne_desktop/extras.txt) |

To build and install them on Haiku (x86_64):

```sh
cd packages/nocturne_desktop
./build.sh
pkgman install build/nocturne_wallpapers-0.3-1-any.hpkg build/nocturne_desktop-0.3-1-x86_64.hpkg
pkgman install build/nocturne_desktop_extras-0.3-1-x86_64.hpkg   # optional
```

To add an app, put its HaikuDepot package name on a new line in `apps.txt` (installed for everyone) or `extras.txt` (optional), then build again with a higher version, for example `./build.sh 0.4-1`.

### Fonts

Nocturne's default font set is Inter for the plain and bold fonts and JetBrains Mono for the fixed-width font. `nocturne_desktop` installs both from HaikuDepot. Nocturne Settings also offers IBM Plex Sans with IBM Plex Mono and DejaVu Sans with DejaVu Sans Mono, and installs those packages (`ibm_plex`, `dejavu`) when you pick the set. Haiku's own Noto Sans and Noto Sans Mono are always installed and stay available as the Haiku default. All of them are HaikuPorts packages under open licenses.

### Wallpapers

The wallpapers install to `/boot/system/data/artwork/wallpaper/nocturne`. To pick one, open Backgrounds, choose Image > Other…, then open `wallpaper` and `nocturne`.

The four desktop pictures (Relief, Drift, Veins, Sprout) are the feather wallpaper in four colors: the original dark blue, a deep green, a violet and a warm brown. Only the ground and the mist change; the feathers, the tree and the word keep their colors. The RenkuOS desktops come as a "(RenkuOS)" set: the same four colorings with "RENKUOS" at the bottom right and a lighter ground. They are in the same folder. RenkuOS starts with the RenkuOS pictures and Haiku with the plain ones (first install, and Nocturne Settings > Reset or Defaults); both sets are listed in Backgrounds on both systems. [`design/tools/make_feather_wallpaper.py`](design/tools/make_feather_wallpaper.py) makes the four plain pictures from the source and [`design/tools/make_renkuos_feather_wallpaper.py`](design/tools/make_renkuos_feather_wallpaper.py) the four RenkuOS ones.

| Wallpapers | Source | License |
|---|---|---|
| Hubble Ultra Deep Field, Grazing Galaxies | [ESA/Hubble](https://esahubble.org/copyright/) | CC BY 4.0 |
| Saturn, Protoplanetary Disc, Exoplanet WD 1856 b | [ESA/Webb](https://esawebb.org/copyright/) | CC BY 4.0 |
| Milky Way (Brett Ritchie), Earth at Night (NASA) | Haiku's own [Unsplash set](https://github.com/haiku/wallpaper), also in HaikuDepot as `wallpaper_unsplash` | Unsplash License |
| Temple of Ah, Squirrel's End at Night, Spooky Cute House, Merci, Komona Sunset | [Pepper&Carrot](https://www.peppercarrot.com/en/wallpapers/index.html) by David Revoy | CC BY 4.0 |

Each image keeps its credit in three places: its file name, its EXIF data, and `CREDITS.txt` in the same folder. The package installs the CC BY 4.0 and Unsplash license texts to `/boot/system/data/licenses`.

To change the set, edit [`wallpapers.tsv`](packages/nocturne_desktop/wallpapers.tsv) and run `python3 make_wallpapers.py` (needs Pillow). It downloads each source, crops where the list says so, scales to fit 2560×1600, writes the credits and refreshes `wallpapers/`. Commit the result, then build with a higher version. Only add images whose license allows sharing and changes, such as CC0, CC BY, CC BY-SA or the Unsplash License, and never art of characters from existing anime or manga.
