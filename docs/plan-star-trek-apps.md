# Plan: which apps can run without a window in the Star Trek desktop

Status: list written 2027-01-01, nothing built. The concept is
[`design/screens/lcars.html`](../design/screens/lcars.html): one app at a time on a full stage.
The 67 apps of that mockup are all below, each once. Some of them do not come with Haiku.

## The idea

The stage draws the screen. The work is done behind it, in one of three ways:

- **Command**: run a program in the background and read what it prints, as Nocturne Updates and
  Nocturne Depot do with `pkgman`.
- **Engine**: call code. Nocturne already has classes that do the work apart from their window.
  Where both exist, this is better than a command: no text to parse, and live updates.
- **Window**: the app keeps its own window, and the desktop sizes it to fill the stage.

Haiku's commands print text for people, and the text can change between versions. Each one that
is used needs a parser with a test, as `InstallProgress` has for `pkgman`.

**How sure**: *built* = this repository does it now. *documented* = in Haiku's user guide or
forum. *check* = from general knowledge, to be tried on the VM before anything is built on it.

## 1. Ready: Nocturne has the engine (20)

| App | Works through | How sure |
|---|---|---|
| HaikuDepot | `pkgman install`, `uninstall`, `refresh`; `PackageCatalog`, `InstallProgress` | built |
| SoftwareUpdater | `pkgman update`; `UpdatesJobs` | built |
| Repositories | `pkgman list-repos`; `add-repo` and `drop-repo` to change them | list documented in `plan-updates.md`, changes check |
| Tracker | `FolderListing`, `FolderOperations` (trash, move, rename, new folder) | built |
| ShowImage | the picture panel of Nocturne Files (`ImagePreviewView`) | built, needs a full-stage version |
| DiskUsage | `Scanner` | built |
| ActivityMonitor | the sampling in `src/vitals` | built |
| Pulse | same as ActivityMonitor: one screen for both | built |
| ProcessController | the process list of Vitals, with quit and kill | built |
| DeskCalc | `Expression` | built |
| MediaPlayer | `PlayerEngine` for sound; film needs its window (group 4) | built for sound |
| NetworkStatus | `NetworkConfig`, `NetworkCards` | built |
| Network | `NetworkFiles`, `NetworkServices`, `NetworkWifi`; also `ifconfig DEVICE scan` and `join` | built, commands documented |
| PowerStatus | `BatterySampler` | built |
| Appearance | `nocturne_apply`, `nocturne_look` | built |
| Backgrounds | `nocturne_wallpaper` | built |
| Fonts | `ApplyFontSet` | built for the font sets |
| Keymap | `KeymapFiles` | built, without editing single keys |
| Deskbar | the settings of the dock and top bar | built |
| ScreenSaver | the screen saver pages of Nocturne Settings | built |

## 2. A command does the work, the screen is new (16)

| App | Works through | How sure |
|---|---|---|
| Terminal | `bash`, see "Terminal is two things" | check |
| TextSearch | `grep -rn`; `query` for names and attributes | `query` documented |
| Expander | `unzip`, `tar`, `package extract` | check |
| Screenshot | `screenshot -s`, `-c` for the clipboard, `-d` for a delay | documented |
| Devices | `listdev`, `listusb` | documented |
| Screen | `screenmode` | check |
| Media | `setvolume`; `MixerVolume` | documented, `MixerVolume` built |
| Notifications | `notify` sends one; showing them on the stage needs code | documented |
| FileTypes | `mimeset`, `setmime`; `nocturne_sysicons` for icons | icons built, commands check |
| Locale | `locale` shows the language; changing it needs code | documented |
| People | `query` finds them, `listattr`, `catattr` and `addattr` read and write the fields | check |
| Mail | `query` finds mail, which are plain files; `mail` sends | check |
| Beam | same as Mail: one screen for both | check |
| DataTranslations | `translate` converts pictures between formats | check |
| PoorMan | `python3 -m http.server`, from the python package | check |
| Vision | `irssi` from HaikuPorts, drawn by the Terminal screen | check |

Commands without an app, useful to the flow: `filepanel` and `alert` are documented but open
windows, so the stage draws its own instead. `clipboard` (documented) moves text between steps.
`hey` (documented) drives apps that do have windows.

## 3. No command, but small enough to draw on the stage (16)

| App | What it takes |
|---|---|
| StyledEdit | a `BTextView` on the stage; plain text first, styles later |
| CharacterMap | a grid of characters that copies to the clipboard |
| Time | the clock is easy; time zone and network time need Haiku's settings |
| E-Mail | a form over the mail settings |
| Input | sliders over Haiku's mouse and keyboard functions |
| Shortcuts | a list over its settings file; the format has to be read first |
| Sounds | a list of events with a sound for each |
| VirtualMemory | one switch and a size in a settings file |
| Printers | a list of printers and jobs; the most work in this group |
| SoundRecorder | the media kit, with the VU gauges of Nocturne Player |
| CDPlayer | few laptops have a drive: leave out |
| FontDemo | sample text in the installed fonts |
| Magnify | a zoomed part of the screen; of little use on a single stage |
| Minesweeper | a small game, drawn again |
| Pairs | a small game, drawn again |
| Chart | a starfield; fits as the idle screen |

## 4. Keeps its window, sized to the stage (15)

| App | Why |
|---|---|
| WebPositive | a web engine cannot be replaced by a command |
| Pe | a full editor |
| WonderBrush | drawing with the mouse |
| Icon-O-Matic | drawing with the mouse |
| BePDF | pages have to be drawn; only the text could come from a command |
| RemoteDesktop | shows another screen |
| CodyCam | live picture |
| TV | live picture |
| Cortex | a graph that is edited with the mouse |
| GLTeapot | 3D |
| Caya | chat with many protocols |
| SerialConnect | moves to group 2 once the stage has a real terminal |
| DriveSetup | partitioning can destroy a disk: keep Haiku's own checks and warnings |
| Installer | same |
| BootManager | same: a mistake leaves the computer unable to start |

`src/dock/DockWindows.cpp` already moves the windows of other apps, with the message that
`hey APP set Frame of Window` sends. Filling the stage is the same message with the stage's
frame. Not solved: windows with a fixed or smallest size, dialogs, and apps that open several
windows.

## Terminal is two things

- **Run and show**: type `ls` or `df`, see the text. Simple: a pipe and a text view. This is what
  the mockup shows.
- **A real terminal**: `nano`, `ssh`, `irssi`, `htop` and everything that asks a question or moves
  the cursor needs a pseudo terminal and the escape codes. That is a program of its own. Until it
  exists, Haiku's Terminal fills the stage as in group 4.

## What makes it a flow

Steps can hand their result to the next one. That is what separate windows do not give:

| Flow | Steps |
|---|---|
| Free some space | DiskUsage ▶ Tracker (the folder picked) ▶ Trash |
| Install and try | HaikuDepot ▶ progress ▶ the new app, on the stage |
| Update | SoftwareUpdater ▶ progress ▶ restart |
| Find and edit | TextSearch ▶ StyledEdit at the line that matched |
| Share a picture | Screenshot ▶ ShowImage ▶ Mail with the file attached |
| Get online | Network ▶ pick a Wi-Fi ▶ password ▶ WebPositive |
| Unpack | Tracker ▶ Expander ▶ the new folder |

## Order of work

1. The stage and the work stream bar, with Updates and Depot, whose engines are built.
2. The rest of group 1. Most of it is moving existing views from a window onto the stage.
3. Group 4's window sizing, so that every app can be used from the stage.
4. Group 2, starting with TextSearch, Screenshot, Expander and Devices.
5. Group 3, starting with StyledEdit.

## To check on the VM first

Shows which commands are there; a name that prints nothing is missing:

```
for name in pkgman package query listattr catattr addattr listdev listusb screenmode \
	setvolume notify clipboard screenshot translate mimeset setmime locale mail hey ifconfig \
	unzip tar grep python3 irssi; do command -v "$name"; done
```

Sources: [Commandline applications](https://www.haiku-os.org/docs/userguide/en/applications/cli-apps.html),
[List of commands](https://www.haiku-os.org/docs/userguide/en/applications/list-cli-apps.html),
[Wireless networking](https://www.haiku-os.org/docs/userguide/en/workshop-wlan.html) and the
[options of screenshot](https://discuss.haiku-os.org/t/screenshot-app-question/15710). They were
read through a search engine's extracts, not in full.
