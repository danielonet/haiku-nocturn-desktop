# Nocturne work plan

Last updated December 6, 2026.

## Overview

Nocturne is built as six components stacked on Haiku features that already exist, and the look goes first because everything above it uses its colors. Today the design mockups and the two app bundle packages exist. No desktop code has been written yet.

The work splits into two kinds. The look, the launcher and the dock are Nocturne's own add-ons and apps, so they can ship on their own schedule. The HaikuDepot and SoftwareUpdater redesigns change apps that live in Haiku's source tree, so they need agreement from Haiku developers.

Each component below has its goal, where it stands, tasks to tick off, when it counts as done, and what it needs first.

![Nocturne sits on what Haiku already has, and the look is built first](images/stack.png)

The packages sit on top because they install everything below. The apps on the left ship when they are ready; the ones on the right wait for Haiku's review.

## Component plans

The components are stacked in build order, from the base layer up.

### 1. Look: window decorator, control look and color set

**Goal.** Every stock Haiku app takes on the Nocturne look once it is picked in Appearance: square yellow active tab, flat controls, dark palette. It uses Haiku's add-on points only, so no Haiku code changes.

**Today.** Colors, type sizes and component specs are written down in the [design spec](../design/index.html) and shown on the desktop mockup. No add-on code exists yet.

- [ ] Set up a Haiku x86_64 machine or VM with the build tools and the Haiku headers
- [ ] Read the source of the existing flatstyle package as a starting point
- [ ] Write the Nocturne decorator: 26px square tab, yellow active fill with dark text, 10px outlined close and zoom boxes, 1px frame in the tab color
- [ ] Write the Nocturne control look: flat fills, 1px hairlines, yellow focus and checked state, scrollbar thumb #3a3f4b on #1b1e24
- [ ] Map the palette to Haiku's system colors and apply it as one color set
- [ ] Set fonts in Appearance: Noto Sans and Noto Sans Mono by default, Inter and JetBrains Mono if installed
- [ ] Check Tracker, Deskbar, StyledEdit, Mail, every preference app and the stock apps for unreadable text or missing borders. The [stock apps table](../design/index.html) lists what the source suggests
- [ ] Write a Nocturne Terminal theme with the desktop mockup's colors, installed to `data/Terminal/Themes` (Terminal reads its themes from there, so no Terminal code change)
- [ ] Send small dark-mode patches upstream: ActivityMonitor (fixed cream graph background, dark line colors), People (white photo well), SoundRecorder (light gray sliders)
- [ ] Package the add-ons and the color set as `nocturne_theme` and add it to `nocturne_desktop`'s requires

**Done when** Nocturne can be picked in Appearance, Haiku can be switched back to the stock look, and the desktop matches [`desktop.html`](../design/screens/desktop.html) and [`apps.html`](../design/screens/apps.html) with no app showing dark text on a dark background.

**Needs first:** nothing. This is the base layer.

### 2. Launcher: query-powered search overlay

**Goal.** A keyboard shortcut opens a 720px search box near the top of the screen. Results update as you type, grouped into apps, mail, people, files and actions, and Enter opens the selected one.

**Today.** The layout is drawn in [`launcher.html`](../design/screens/launcher.html). It is a new app, and the BFS live queries and BRoster calls it needs are already in Haiku.

- [ ] Choose how the shortcut opens it: a key binding in the Shortcuts preferences, or an input_server filter
- [ ] Build the window: 720px wide, 120px from the top, 4px yellow bar, filter chips, grouped result list
- [ ] Find apps by name with BRoster and the app MIME types
- [ ] Show each app with its own icon on a neutral tile, and a letter tile for apps without an icon, using the same tile code as the dock. Files and actions keep their Tracker icon
- [ ] Run live BQuery searches for mail (MAIL attributes), people (META attributes) and files by name
- [ ] Add a short list of built-in actions, such as opening a preference app, restarting and shutting down
- [ ] Show the BFS query expression in the footer, so people can copy it into a Tracker query
- [ ] Keyboard control: arrow keys move, Enter opens, Tab switches group, Esc closes
- [ ] Decide on the dimmed backdrop: a darkened screenshot behind the box, or no dim
- [ ] Take colors from the system colors, so the launcher also fits the stock look

**Done when** typing a few letters finds an app, a mail, a person and a file. Results change while a matching file is created or deleted, and the launcher works under both Nocturne and the stock look.

**Needs first:** nothing to start. The look decides its final colors.

### 3. Dock and top bar: optional layout that replaces the Deskbar

**Goal.** An optional layout with a 30px top bar and a dock centered 14px above the bottom edge. People who like the Deskbar keep it, and anyone can switch back.

**Today.** The layout is drawn in [`dock.html`](../design/screens/dock.html). It is a new app. Borderless floating windows and BRoster's launch and quit notices make it possible without core changes.

- [ ] Dock window: borderless, floating above all windows, on every workspace, centered at the bottom
- [ ] Tiles: 44px neutral tiles (#262a33) with the app's own icon at 32px and a 10px gap. Read the icon from the app's file with BAppFileInfo, as Deskbar does. Pinned favorites come from links in a settings folder, running apps from BRoster
- [ ] Letter tile for apps without an icon: the first letter of the app's name on the same tile, in place of Haiku's generic app icon
- [ ] Running marker: 3px line under each running app, yellow under the active one
- [ ] Divider, then folders and Trash. Drag files onto tiles to open them with that app
- [ ] Top bar: leaf menu, active app name, workspaces, clock
- [ ] Status icons: find a way to show the Deskbar's tray icons in the top bar, or keep the Deskbar running in a corner
- [ ] A switch in the app to turn the layout on and off, bringing the Deskbar back when it is off
- [ ] Leave the global menu bar out: it needs app_server and Interface Kit work, so it stays an idea in the mockup

**Done when** the dock and top bar can be turned on and off without logging out. Running apps and tray icons stay correct across launches, quits and workspace changes.

**Needs first:** the look for colors. Shares app-finding code with the launcher.

### 4. HaikuDepot redesign: Discover view and app page

**Goal.** HaikuDepot opens on a Discover view with a featured app, a category sidebar and rows of app cards. The app page shows a large icon, a screenshot strip, what's new and a ratings breakdown.

**Today.** Both screens are drawn in [`depot-home.html`](../design/screens/depot-home.html) and [`depot-app.html`](../design/screens/depot-app.html). All the data they show is already served by the depot server, so most of the work is new layout.

- [ ] Ask HaikuDepot's maintainers on the forum or mailing list whether they want this upstream, and agree on scope before writing code
- [ ] Build HaikuDepot from the Haiku source tree and find where its views are laid out
- [ ] Discover view: featured hero and category rows over the existing featured list and categories
- [ ] Icons on tiles: 32px icons on 48px tiles in cards, an 80px icon on a 104px tile on the app page, from the icons HaikuDepot already caches
- [ ] App page: screenshot strip, ratings histogram, what's new box
- [ ] Updates tab: use the same Package Kit solver as SoftwareUpdater, or open SoftwareUpdater
- [ ] Nocturne bundle in the sidebar: read `nocturne_desktop`'s requires and show those apps with their install state. Generalize it as "bundles" if it goes upstream
- [ ] Send the changes for review through Haiku's code review in small, separate patches

**Done when** the changes are merged into Haiku, or ship as a Nocturne build of HaikuDepot if upstream says no.

**Needs first:** the maintainers' answer. The code can start once scope is agreed.

### 5. SoftwareUpdater redesign: icons, changelogs, choosing updates

**Goal.** Updates are grouped into system and apps, each row shows the app's real icon, the version change, size and changelog, and people pick which updates to install.

**Today.** The screen is drawn in [`updater.html`](../design/screens/updater.html). Every piece builds on something Haiku already has: the depot server's changelogs, pkgman's updates of named packages, and the restart flag the updater already reads.

- [ ] Raise it in the same conversation as HaikuDepot, since both touch package UI
- [ ] Real app icons on 44px tiles: take the icon from HaikuDepot's cache or the installed app's file. Fall back to the generic package icon for packages that are not apps, such as Haiku itself
- [ ] Changelog: fetch it from the depot server with the same call HaikuDepot makes, and show the package summary when offline
- [ ] Checkboxes: pass the selected package names to the existing update job
- [ ] Groups: system updates that need a restart, then apps. Mark apps that are running, found through BRoster
- [ ] Send each change for review as its own patch, so one can merge without the others

**Done when** a system update and an app update show in their own groups with icons and changelogs, and installing only the app update leaves the system update waiting.

**Needs first:** the same maintainer answer as HaikuDepot. Shares the icon and changelog code with it.

### 6. App bundle packages: build, test and publish

**Goal.** One install gets the whole Nocturne desktop: the look, the launcher, the dock, the starter apps and the wallpapers. Optional apps come in a separate package.

**Today.** Version 0.3-1 of `nocturne_desktop` (Firefox), `nocturne_wallpapers` (12 dark wallpapers: space images and Pepper&Carrot art) and `nocturne_desktop_extras` (LibreOffice) is in [`packages/nocturne_desktop`](../packages/nocturne_desktop). `nocturne_desktop` requires `nocturne_wallpapers`. The build script was checked with a stand-in for Haiku's `package` tool but has not run on Haiku.

- [ ] Run `build.sh` on Haiku x86_64 and install the packages with pkgman
- [ ] Check that the wallpapers show up in Backgrounds under Image > Other… > wallpaper > nocturne, and that each one fills a 16:9 and a 16:10 screen when set to "Scale to fit"
- [ ] Check that pkgman pulls in Firefox and LibreOffice, and that removing a Nocturne package leaves them installed
- [ ] Install on a fresh Haiku to make sure nothing depends on a developer setup
- [ ] Add `nocturne_theme`, the launcher and the dock to `nocturne_desktop`'s requires as each one ships
- [ ] Choose where to publish: a recipe in HaikuPorts, or a Nocturne repository that people add with `pkgman add-repo`
- [ ] Publish 1.0 and write install steps in the README

**Done when** a fresh Haiku install gets the full Nocturne desktop from HaikuDepot or a single pkgman command.

**Needs first:** nothing for testing. Each shipped component adds a line to the requires list.

## Milestones and order of work

The forum feedback comes first, because it settles the design and opens the conversation with HaikuDepot's maintainers. After that, each layer ships as its own update to `nocturne_desktop`.

![Forum feedback settles the design, then each layer ships on its own](images/roadmap.png)

The HaikuDepot and SoftwareUpdater work runs alongside the Nocturne apps and can merge at any point. No dates are set yet.

## Risks and open questions

The largest risk is the HaikuDepot and SoftwareUpdater work, because it depends on other people's agreement. Everything else has a fallback that keeps Nocturne usable.

| Risk or open question | Affects | Fallback |
| --- | --- | --- |
| HaikuDepot and SoftwareUpdater maintainers may not want the redesign upstream | 4, 5 | Upstream only the small additions (icons, changelogs, choosing updates), and ship the layouts as Nocturne builds |
| app_server has no compositing, so no alpha between windows | 2, 3 | Every surface stays square and opaque. The launcher uses a darkened screenshot as backdrop, or no dim |
| Deskbar tray icons live inside the Deskbar | 3 | Keep the Deskbar running in a corner next to the top bar |
| Global menu bar needs app_server and Interface Kit work | 3 | Left out of this plan. It stays an idea in the mockup |
| Some apps set their own colors and ignore the system colors. A source check found three stock apps that need small patches: ActivityMonitor, People and SoundRecorder | 1 | Send the patches upstream as dark-mode fixes. Until they merge, those apps show light patches in a dark window but stay usable |
| Firefox and LibreOffice are only built for x86_64 | 6 | The look, launcher and dock can still be built for 32-bit, without the app bundle |
| The community may prefer Nocturne as an add-on, not a new default | All | Nocturne stays optional and never replaces the stock look |
