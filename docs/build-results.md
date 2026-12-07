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
- **Decorator** (`src/decorator/NocturneDecorator.*`): derived from Haiku's `FlatDecorator`. Flat tab fill in the accent, no bevel or gradient, outlined close and zoom boxes,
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
