# Plan: an updates widget in the top bar

Status: first slice built 2026-12-14 (option C, cards): the top bar mark, the check and the
Updates app in `src/updates` (signature `application/x-vnd.Nocturne-Updates`). See "What is built"
at the end.

## What is wanted

A small widget in the top bar that says when Haiku has updates. If updates are available it shows
an exclamation mark; a click opens Haiku's SoftwareUpdater. With no updates it shows nothing at
all, not even a gap.

(The request said "on clock"; this plan reads it as "on click".)

## Decision 2026-12-14: Nocturne's own Updates app

The click opens a Nocturne app, not Haiku's SoftwareUpdater. It lists the updates with icons and
descriptions, lets people choose, installs with progress and says when a restart is needed.
Four layouts are drawn in [`design/screens/updates-options.html`](../design/screens/updates-options.html)
(grouped list, list and detail, cards, installing); one is to be picked. The listing uses the
same `pkgman update` check as the widget. For the install, `pkgman update -y NAME ...` works as
the first version; real percentages and cancel need the package kit (`BPackageManager` with a job
listener), planned as a later step. Descriptions come from `pkgman info`, icons from the installed
app's file or a generic package icon, the changelog from the depot server (as in work plan item 7).
The sections below that say "opens SoftwareUpdater" now mean this app; SoftwareUpdater stays
installed untouched.

## What Haiku gives us (checked on the VM, R1/beta6 hrev59866)

- **SoftwareUpdater** is `/boot/system/apps/SoftwareUpdater`, signature
  `application/x-vnd.haiku-softwareupdater`. It is a normal app: launching it checks for updates
  itself and offers to install them. Nothing needs to be built for the "open" half.
- **There is no stock check-only tool and no stock notification.** The package daemon only
  activates packages; it never looks for newer ones. Haiku's own Deskbar shows nothing about updates.
- **`pkgman update` is the check.** Run with the answer `n` to its "Continue?" prompt it refreshes
  the repository caches, prints the full list and installs nothing:

  ```
  echo n | pkgman update
  ...
  The following changes will be made:
    in system:
      upgrade package haiku_loader-r1~beta6_hrev59866_79-1 to r1~beta6_hrev59866_101-1 from repository Haiku
      upgrade package grep-3.11-2 to 3.12-1 from repository HaikuPorts
  Continue? [yes/no] (yes) :
  ```

  On the test VM that was 46 packages, 6 from the Haiku repository and 40 from HaikuPorts. When
  nothing is outdated the "The following changes" block is missing. Running it twice gave the same
  46, so the check changes nothing. It takes roughly 5 to 15 seconds, mostly the network.
- **Repositories** are listed by `pkgman list-repos` and kept in
  `/boot/system/settings/package-repositories`; the caches live in
  `/boot/system/cache/package-repositories`.

## Design

### Where the check lives

In the dock process, like the weather widget: a low priority thread (`UpdateThread`, same shape as
`WeatherThread` in `src/dock/Dock.cpp`) runs the check and posts one message to the top bar with
the result. The top bar keeps three values: `fUpdateCount`, the time of the last check, and
whether a check is running. No new app and no new server.

The parsing sits in `src/common/NocturneUpdates.h/.cpp` (a pure function from the pkgman output
to a count and the names), so it can be tested on its own, as `NocturneWeather` is.

### When it checks

- Two minutes after the top bar starts (so login stays quick), then every six hours.
- Again when the network comes back up (the network widget already notices that).
- Again when SoftwareUpdater quits, so the mark disappears right after an install. The top bar
  watches `B_SOME_APP_QUIT` for the SoftwareUpdater signature.
- Never while a check is running, never when there is no network, never more than once a minute.
- Failures (offline, repository down) keep the last known answer and try again at the next time.
  They are not shown to the user: a bar that stays quiet is the wanted behavior.

### What it shows

- No updates: nothing drawn, no space reserved. The widgets to its left do not move.
- Updates: an exclamation mark in the accent color, in the same 28 px slot style as the volume
  and network glyphs, placed just left of the network widget. The mark is a rounded triangle or
  a circle with "!" inside; this is chosen with the user (below). The tooltip reads
  "6 updates available".
- Click: launches SoftwareUpdater (`be_roster->Launch` with the signature, activating it if it is
  already running).
- Right click: a small menu: "Open SoftwareUpdater", "Check now", "Last checked 10:42".

### What counts as an update

SoftwareUpdater installs everything outdated, Haiku and HaikuPorts alike. The default counts the
same set, so the mark never shows without something to install, and never hides something it
would install. The Settings page gets a choice "Only count the Haiku repository" for people who
want the mark only for system updates (6 on the test VM).

### Settings

- Show in the bar menu: a new item "Updates", key `showupdates`, on by default like the others.
- Nocturne Settings, Dock and top bar page: "Check for updates" (on by default), the interval
  (every 6 hours, daily, weekly) and "Only count the Haiku repository". Keys in the dock's settings
  file: `updates`, `updatesinterval`, `updatesonlyhaiku`. Buttons stay left aligned.
- Turning the check off draws nothing and starts no thread.

### Uninstall

Nothing new on disk except the three keys inside the dock's settings, which the uninstall already
deletes with the rest of `settings/Nocturne`. `pkgman` is only read from, so there is nothing to
roll back.

## Options and risks

| Question | Recommendation |
|---|---|
| Parse `pkgman update` or use the package kit (`BPackageRoster`, `BRepositoryCache`)? | Parse pkgman. It is exactly what SoftwareUpdater does, needs no extra link libraries, and the count matches. The package kit route is the later upgrade if the text format changes. |
| Count HaikuPorts too? | Yes by default, with the "only Haiku" switch. |
| Is a failed or slow check harmful? | No: it runs in a low priority thread with a time limit (60 s, then the process is killed) and keeps the old answer. |
| Does the check need root? | No. It ran as the normal user on the VM. |
| Bandwidth | Two checksum files and, when a repository changed, its cache, a few MB, four times a day. Acceptable; the interval is configurable. |
| Mark design | Two sketches in `design/` first (a plain accent "!" and one in a circle), then build. |

## Build order

1. `NocturneUpdates` parser with a sample of real `pkgman update` output (46 packages, none,
   a failing run) and a command line test.
2. Check thread, state in the top bar, settings keys, the "Show in the bar" item.
3. Glyph drawing, click and right click menu, tooltip.
4. Re-check on network up and when SoftwareUpdater quits.
5. Settings page entries.
6. Test on the VM: with updates, after installing them with SoftwareUpdater (mark must vanish),
   offline (mark must stay as it was), with the check turned off.
7. Add to `docs/build-results.md`; package and release when asked.

## Needs from the user

- The mark: plain accent "!" or "!" in a circle?
- Count all packages (recommended) or only the Haiku repository by default?
- Should the right click menu exist, or is click-only enough?

## What is built (2026-12-14)

- `src/common/NocturneUpdates.h/.cpp`: runs `echo n | timeout 120 pkgman update`, reads the
  "upgrade package" lines, then fills the summary, the kind (system, app, tool, library, other) and the
  application name from the repository caches (`BRepositoryCache`). Sorted system first. The last
  answer is saved in `~/config/settings/Nocturne/updates` (`count`, `checked`).
- Top bar (`src/dock/Dock.cpp`): a filled accent dot with "!" appears left of the clock cluster's
  first item when the saved count is above zero, and nothing is drawn otherwise. A check starts two
  minutes after the bar starts and then every six hours; the bar follows the settings file, so the
  Updates app's own checks and installs change the mark too. "Updates" is in the "Show in the bar"
  menu. A click opens the Updates app.
- Updates app: header with what is going on, Update all and Check again (left aligned), filter
  chips with counts (All, Apps, System, Tools, Libraries, Other), and a card grid (icon, name,
  version change, summary, Update button; "Restart needed" for the boot loader and the `haiku`
  package). Install uses `pkgman update -y NAMES`: the lines `100% NAME-...hpkg` count the downloads
  for the progress bar, "upgrade package" lines add packages pkgman pulls in on its own.
- Checked on the VM: 39 updates found with summaries and kinds, WebPositive's real icon, one card
  installed (the card turned to "Installed" and the count dropped to 38), filter chips, the mark
  appearing and opening the app from the installed 0.5-28 package.

Differences from the mockup, and what is left:

- No download sizes: pkgman only prints them after a package has been downloaded.
- The window cannot be closed while installing, and there is no Cancel (that needs the package kit).
- The progress bar counts downloaded packages, not bytes.
- The check on "network came back" and "SoftwareUpdater quit" is not done; the six-hour timer and
  the Check again button cover it.
- Not tried: Update all on all 38 packages (it includes the boot loader and the system package),
  a failed install, and an offline check.
- The mark is the filled dot; the other three drawn marks are not built.
