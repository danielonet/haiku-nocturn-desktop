# Plan: the launcher shows installed applications in folders

Status: written 2026-12-14. Built and checked on the VM: the application table and scan, the
folder grid, folder view and narrowing in the launcher, the real folders of links with their
manifest (`AppFolders` in `src/common/NocturneApps.cpp`), the `nocturne_groups` tool (`--scan`,
`--list`, `--remove`) and the uninstall step. The launcher makes the folders when it starts.
Settings > Launcher has the checkbox (the `folders` key). The group table is a data file (`src/common/app-groups`, installed to
`data/Nocturne/app-groups`; a copy in `~/config/settings/Nocturne` wins). A folder can be
renamed in the grid (right-click > Rename, or F2): the name goes into the user's copy of the
table and the folder of shortcuts on disk follows. Not built yet: a test of the whole
`nocturne_uninstall` script. Differences from the design below: a folder the
user renames is not followed (its links are found by their targets, so nothing is lost), and
`--remove` lists the folder that still holds a stray file, not the file itself.

## What is wanted

Clicking the leaf in the dock opens the launcher. Today the window is only a search box: with
nothing typed it says "Type to search apps, mail, people and files." and the list is empty.

Wanted:

1. With nothing typed, the launcher shows the installed applications **in groups**. Each group
   is a **folder** with a descriptive name (for example "Internet and Mail", "Sound and Video").
2. Clicking a folder opens it and shows the applications inside it.
3. Typing a name **narrows the folders**: a folder with no application matching the text
   disappears; the folders that remain show how many matches they hold.
4. The folders are real folders that contain shortcuts, so they also work outside the launcher.
5. A **rollback plan**: when someone removes Nocturne, everything goes back to normal.

## Research

### What is installed (VM, hrev59866)

| Where | What | Count |
|---|---|---|
| `/boot/system/apps` | Haiku's applications, one file or one folder each (BePDF, Nocturne) | 45 |
| `/boot/system/preferences` | Preferences apps (Appearance, Network, Screen, ...) | 23 |
| `/boot/system/demos` | Demos (Chart, Clock, Sudoku, ...) | 13 |
| `/boot/system/data/deskbar/menu/` | The Deskbar's own menu, as folders **Applications**, **Demos**, **Desktop applets**, **Preferences** that hold symbolic links to the files above | about 90 |
| `~/config/apps`, `~/config/non-packaged/apps` | Apps the user installed by hand (the VM has Inkwell) | varies |
| `/boot/system/apps/Nocturne` | NocturneSettings, NocturneNetwork, NocturneDock, NocturneLauncher, NocturneVitals | 5 |

Everything under `/boot/system` comes from packages (packagefs) and is **read-only**. Nothing
may be written there at runtime.

### Does Haiku have shortcut icons?

Yes, as **symbolic links**. Haiku has no `.lnk` or `.desktop` file. A symbolic link is a normal
file that points at another path; Tracker shows it with the icon of its target and a small
arrow on the corner, and opening it opens the target. The Deskbar's menu is built the same way
(see the table: `lr-xr-xr-x ... CodyCam -> ../../../../apps/CodyCam`). Tracker creates them
with "Make Link" and Terminal with `ln -s`. Consequences for us:

- A folder of symbolic links is a **group of shortcuts**. Deleting a link never touches the app.
- Links cost nothing and need no attribute copying. Their icon comes from the target.
- `BRoster::Launch(const entry_ref*)` needs the link resolved first (`BEntry(path, true)` or
  `BEntry::SetTo(..., traverse = true)`). To be tested on the VM.
- Links to files inside packages survive an update, because the path stays the same. When a
  package is removed the link dangles; the scan below removes it.

### Does Haiku know categories for applications?

No. There is no category attribute in an application's resources, no `Categories=` key like in
a Linux `.desktop` file. The Deskbar groups only by **where the app is** (apps, demos,
preferences). Two things Nocturne can use instead:

- The application signature, `BEOS:APP_SIG` (for example `application/x-vnd.Haiku-Terminal`).
  Haiku's own apps have stable signatures, so a table keyed by signature is exact.
- The supported file types, `BEOS:FILE_TYPES` (an editor handles `text/plain`, a player handles
  `video/*`). Usable as a hint for apps that are not in the table.

So Nocturne must **ship the grouping itself**, as a table, with a catch-all folder for what it
does not know.

### What the launcher does today (`src/launcher/Launcher.cpp`)

- Results come from live `BQuery` searches on a search thread: apps by name with
  `BEOS:TYPE==application/x-vnd.Be-elfexecutable`, mail, people, files, plus built-in actions.
  Searching starts at 2 characters (BFS queries with a leading wildcard are slow on the VM).
- `ResultView::Draw` paints the rows. With no results it only draws the hint text.
- App icons and letter tiles use the same code as the dock.

The folder view does not need queries: the application list is small (about 100) and is
scanned from folders, so it is instant and works while a BFS query is slow.

## Design

### Groups

Eleven groups (ten, and Other), named for what people want to do, not for where the files sit. An app is in one group only. The table below is the proposal for Haiku's own apps; it is data, not code.

| Folder | Apps |
|---|---|
| Internet and Mail | WebPositive, Mail, Vision, People, RemoteDesktop |
| Sound and Video | MediaPlayer, MidiPlayer, SoundRecorder, CodyCam, MediaConverter |
| Images and Documents | ShowImage, BePDF, Icon-O-Matic, WonderBrush, Screenshot |
| Writing and Code | StyledEdit, Pe, Terminal, Debugger, TextSearch, GLInfo |
| Tools | DeskCalc, CharacterMap, Expander, Magnify, SerialConnect, LaunchBox |
| Disks and System | DriveSetup, DiskUsage, DiskProbe, Installer, BootManager, Devices, ActivityMonitor, ProcessController, PowerStatus, NetworkStatus, AboutSystem, Workspaces, AutoRaise, PoorMan |
| Software | HaikuDepot, SoftwareUpdater, LegacyPackageInstaller |
| Settings | everything from `/boot/system/preferences` |
| Games and Demos | everything from `/boot/system/demos` |
| Nocturne | NocturneSettings, NocturneNetwork, NocturneVitals (NocturneDock and NocturneLauncher are hidden: they are the shell) |
| Other | any app the table does not know: user-installed apps, HaikuPorts apps |

Rules for sorting an app, in this order:

1. Its signature is in the table: use that group.
2. Its file name is in the table (for apps whose signature differs between versions).
3. It lives in `/boot/system/preferences`: Settings. In `/boot/system/demos`: Games and Demos.
4. Its supported types give a clear hint (`audio/*`, `video/*` to Sound and Video; `image/*`
   to Images and Documents; `text/*` to Writing and Code).
5. Otherwise: Other.

The user can move a shortcut to another folder in Tracker. A move is remembered (see
"Keeping the user's changes") and the scan never undoes it.

The table is one text file, `data/Nocturne/app-groups` (`/boot/system/data/Nocturne` for the
package, `~/config/non-packaged/data/Nocturne` for a home install), written as `[Folder name]`
lines each followed by the file names of its applications. The order of the sections is the
order of the folders. A copy at `~/config/settings/Nocturne/app-groups` wins, so people can sort
their own way. Adding a group later needs no code change. Without any file everything goes to
Other, except the Settings, Games and Demos and Nocturne folders, which come from where the
application lives.

### The folders and shortcuts

One root, in the Nocturne settings folder, which Haiku users know and which the uninstaller
already clears:

```
~/config/settings/Nocturne/Applications/
    .nocturne-groups                 marker and manifest (what the scan created)
    Internet and Mail/   WebPositive -> /boot/system/apps/WebPositive  ...
    Sound and Video/     MediaPlayer -> ...
    ...
```

- Each folder is a plain directory; each application is a symbolic link to the real file.
- The marker file lists every folder and link the scan made, with the target. The scan and the
  rollback only ever touch what is in this list.
- A scan runs when the launcher starts and when a watched folder changes (`BPathMonitor` on the
  five source folders in the table above, because packages appear and vanish at any time). It
  adds links for new apps, removes links whose target is gone and removes empty folders it made.
- The folders show in Tracker like any other. "Open in Tracker" in the launcher footer opens
  the root.
- Nothing is added to the Desktop and nothing to Haiku's own Deskbar menu by default.

Why real folders and not only a screen in the launcher:

- Tracker, Open/Save panels and the dock can use them (drag a folder to the dock).
- Re-sorting is drag and drop in Tracker; no settings page to build.
- The launcher stays simple: list folders, list links.

Why not `~/config/settings/deskbar/menu` (the Deskbar's user menu): that would change the
stock Deskbar, which the user gets back when Nocturne goes. Keeping everything in Nocturne's
own folder means one place to delete. A later opt-in could mirror the groups there.

### The launcher window

Three states, one window, same 720 px width, same yellow bar and colors as today.

1. **No text: folder grid.** The empty window becomes a grid of folder tiles, four to a row.
   Each tile: the folder name, the number of apps, and a preview of up to four app icons (2 by
   2) on the neutral tile used by the dock. Arrow keys move, Enter or a click opens a folder.
2. **A folder open.** A header "< Internet and Mail" and the apps as rows in the existing row
   style (icon, name, signature as subtitle). Backspace on an empty box, `Esc`, or the header
   goes back to the grid. Enter launches the app and closes the launcher.
3. **Text typed (2 or more characters, as today).** The grid is **reduced** to the folders that
   contain at least one app whose name contains the text (case-insensitive). Each remaining
   tile shows "2 of 6" and previews only the matching apps. Below the grid the existing
   groups (apps, mail, people, files, actions) appear as now. With one character typed the
   grid is filtered by name too, because that is a memory scan, not a BFS query.
   Opening a folder while text is typed lists only the matching apps.
   When no folder matches, the grid is replaced by "No application matches" and the old
   behavior continues.

The footer hint becomes "Type to search, or open a folder".

### Settings

Under Nocturne Settings > Launcher:

- "Show applications in folders when the box is empty" (on by default).
- "Rebuild application folders" (button, left aligned): runs the scan now.
- "Open the folders in Tracker".

## Rollback plan: when someone removes Nocturne

Principle: **everything the feature makes is under one folder, every item is listed in a
manifest, and removing it never touches an application.** Three levels, from lightest:

| Action | Result |
|---|---|
| Turn the setting off | The launcher shows its old empty box again. The folders stay, unused. |
| Nocturne Settings > Reset > Stock Haiku | Quits the launcher, the dock and the top bar; the Deskbar returns. The folders are kept (they are inert shortcuts) so Nocturne can come back. |
| Reset > Remove Nocturne, or `nocturne_uninstall` | Deletes the folders and links, then everything else Nocturne put in the home folder, then uninstalls the package. |

Details of the removal (added to `scripts/nocturne_uninstall`, new step before step 5):

1. Read the manifest `~/config/settings/Nocturne/Applications/.nocturne-groups`.
2. Delete each **symbolic link** in it (`rm`, never `rm -r` on a link; never follow it).
3. Delete each folder it made if now empty (`rmdir`).
4. A folder that still holds something the scan did not make (a file the user dropped in) is
   **kept**, and the uninstaller prints its path and the line "left in place".
5. Delete the manifest. `~/config/settings/Nocturne` is already removed afterwards unless
   `--keep-settings` is given; with that option the folders stay on purpose.
6. If the manifest is missing or damaged, fall back to deleting only symbolic links directly
   inside folders of the root, and only empty folders. Never `rm -rf` the root by path alone
   while any entry in it is a regular file.

Why this is safe:

- Links point at files in `/boot/system` and `~/config`; removing a link cannot remove its
  target. The uninstaller must use `rm` on the link path, not on `link/`.
- Nothing is written to `/boot/system`, to Haiku's Deskbar menu, to the Desktop or to Tracker's
  own settings. No Haiku file is edited, so there is nothing to restore.
- The package's table `/boot/system/data/Nocturne/app-groups` goes away with the package.

Check on the VM after writing it: install, open the launcher, make the folders, drop a stray
file in one folder, run `nocturne_uninstall`; the stray file is reported and kept, every link
and every other folder is gone, stock apps (Terminal, WebPositive) still start,
and the list of files under `~/config/settings/Nocturne` is empty or absent.

## Keeping the user's changes

- If the user moves a shortcut to another folder, the scan finds the link by its target in the
  manifest and records the new place as an override (`~/config/settings/Nocturne/launcher`,
  key `group.<signature>`). It does not move the link back.
- If the user deletes a shortcut, the app is recorded as hidden and is not recreated. A button
  "Show hidden applications" in Settings clears the list.
- If the user renames a folder, the new name is kept and the manifest follows it by its
  folder identity (node reference), not by its name.

## Steps

1. **Try on Haiku:** make a link by hand, launch it through `BRoster` with and without
   traversing, check Tracker's icons and that a dangling link does not crash the launcher.
   Check what `BPathMonitor` reports when a package is installed or removed.
2. **The table and the scan:** `NocturneApps.cpp` and the data file in `src/common`, a small
   tool `nocturne_groups` (`--scan`, `--remove`, `--list`) built from the same code. The tool is
   also what the uninstaller runs. Test on the VM and, as plain code, on the development
   machine with a fake folder tree.
3. **Folder grid in the launcher:** tiles, keyboard control, folder view, back.
4. **Search narrows the folders** and the "2 of 6" counts.
5. **Settings page entries** and the user's changes (moves, hides, renames).
6. **Rollback:** `nocturne_uninstall` step, Reset page text, the stray-file test above.
7. **Docs and screenshots** (`build-results.md`, `design/screens/launcher.html`), package, release.

Each step ends with a run on the VM.

## Risks

| Risk | Answer |
|---|---|
| A wrong group for an app | The table is data; a move in Tracker sticks; unknown apps go to Other |
| The scan is slow with many apps | About 100 links; it runs on its own thread and only on change |
| A dangling link after a package update | The scan removes links whose target is missing; the launcher skips them when drawing |
| The user keeps files in the folders | The uninstaller keeps anything it did not make and says so |
| Symbolic links to packagefs paths | Paths stay stable across updates; checked in step 1 |
| `rm` follows a link by mistake | The uninstaller only calls `rm` on the link path, and the tool never recurses into links; tested with a link to a scratch folder |

## Open questions

1. Real folders in `~/config/settings/Nocturne/Applications` (proposed), or a visible folder
   such as `~/Applications`? A visible folder is easier to find but clutters the home folder.
2. Should the dock's right-click menu or the top-bar leaf list the same folders as sub menus?
3. Are eleven groups too many? The Deskbar has four; Ubuntu's Activities has about eight.
4. Where should Haiku's preferences go: one Settings folder (proposed), or stay out of the
   grid because Nocturne Settings already exists?
