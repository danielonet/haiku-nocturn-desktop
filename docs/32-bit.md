# Nocturne on 32-bit Haiku

One package, `nocturne-VERSION-x86_gcc2.hpkg`, built on 32-bit Haiku with `packages/nocturne/build32.sh`.
It holds the window look, the control look, the screen saver, the scripts and all the programs.
The 64-bit package is a separate file, built on RenkuOS.

## Which Haiku revisions it runs on

Tested on a ThinkPad T43 (hybrid `x86_gcc2h`):

| Haiku | Result |
|-------|--------|
| hrev59866+79 (R1/beta6) | window look and controls load; the programs load when built against beta6 headers |
| hrev60759 | everything works: look, dock, launcher, Watchdog, programs |
| hrev60764 | everything works after a restart |

The package requires `haiku >= r1~beta6_hrev59866` and has no upper limit.

## Why one package covers that range

- The **programs** are built against the headers of the oldest revision we support (beta6, hrev59866;
  `NOCTURNE_TARGET_HEADERS` in `build32.sh`). A program built against older headers runs on newer
  Haiku, not the other way round. Built against hrev60724 headers, the same programs failed on
  hrev59866 with `Missing symbol: _ZN9BMenuItemC1EPKcP8BMessagemm`.
- The **add-ons** (window look, control look, screen saver) load inside `app_server`, which is gcc 2.95
  on this hybrid, so they are built with gcc 2.95 against the current Haiku headers. They loaded on
  every revision above. If Haiku changes the decorator or control look interface, they need a rebuild
  for that revision.

After each Haiku update, open the window look and the dock on a 32-bit machine before a release.

## A revision that was not tested

The window look and the control look load only on a tested revision (Haiku hrev59866 to hrev60764
at the time of release 0.5.71; `src/common/NocturneRevision.h` holds the range). On any other
revision they refuse to load, so that an interface change cannot crash `app_server`: the windows
and controls keep Haiku's own look, and the rest of Nocturne (dock, launcher, programs, colors,
wallpapers) works as before. `~/config/settings/Nocturne/logs/look.log` says which revision was
refused. To try the look on an untested revision anyway, create the file
`~/config/settings/Nocturne/allow-untested` and restart the desktop. If it crashes `app_server`,
delete the file (from a Terminal on another machine or in safe mode).
Background: [haiku-compatibility-plan.md](haiku-compatibility-plan.md).

## Things to know

- Packages of the secondary architecture carry the architecture `x86_gcc2`; `x86` makes `pkgman` say
  "not installable".
- The package is about 80 MB: keep 200 MB free on the boot volume while installing.
- Installing over an older Nocturne whose settings were kept but whose start at login was removed
  (`nocturne_uninstall --keep-settings`) is treated as a fresh install: it sets the wallpaper and
  adds the start at login again.
- The window style (`header=tab` or `header=bar` in `~/config/settings/Nocturne/appearance`) is the
  choice of the user; a fresh install starts with the tab.
