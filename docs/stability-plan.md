# Stability plan: how a Nocturne build is checked

Status key: `[v]` done and checked, `[ ]` not done. Details of what was built go to [build-results.md](build-results.md).

Last updated December 26, 2026 (phase 1 built, except the missing app tests; checked on the Haiku VM: 1,325 checks, a package built with `--test`).

## Why

Nocturne runs on Haiku and on RenkuOS (one package serves both, built on RenkuOS: see the first break below). RenkuOS is a Haiku derivative that moves on its own, and Nocturne uses parts of Haiku that are not a promised interface: private headers (`BPrivate`), the window decorator and control look add-ons, the Deskbar's signature, `pkgman` output, `launch_roster`. A change on either side breaks Nocturne without a line of Nocturne code changing. Releases so far were checked by hand on one Haiku VM, so a break on RenkuOS showed up only after the release.

The goal is a release that is called "Stable" only after a fixed list of checks has passed on both systems, and a way to build quickly the rest of the time.

## Method

These rules hold for every item below.

- **One script per level, the same on a desk and in CI.** The checks live in `scripts/verify`. GitHub Actions only starts it. Nothing exists in a workflow file that cannot be run by hand.
- **Three levels, chosen by the person who builds.** `quick` runs on every change, `full` before a release candidate, `stable` only for a build that will be tagged Stable.
- **Tests never go into the package.** `packages/nocturne/build.sh` copies a fixed list of files. A check fails the build when the package holds anything that is not on that list.
- **Haiku headers exist only on Haiku.** GitHub's hosted runners (Linux) cannot build or run Nocturne. They run only what needs no Haiku: style, shell script checks, icon parsing, release plumbing. Builds and tests run on the VMs.
- **RenkuOS is a separate, opt-in stage.** Its VM has been unreliable. It runs only at `stable` and only when started on purpose. It restores a clean snapshot first and gets one retry.
- **Self-hosted runners and a public repository do not mix.** A runner on the owner's PC runs only `workflow_dispatch`, pushes to `main` and tags, never a pull request from a fork.
- **A check that fails says what to look at.** Reports and logs are kept as the output of the run, with screenshots at `full` and `stable`.

## Levels

| Level | Runs | Takes | When |
|---|---|---|---|
| `app NAME` | style checks, then a compile and the unit tests of one folder of `src/`, from the working tree (uncommitted files too) | under 1 min | while working on one app |
| `quick` | style checks, every unit test on the Haiku VM, a full compile | over 10 min (was about 6 before the window tests) | every change to `main` |
| `full` | `quick`, the package, install on a restored clean Haiku snapshot, a start of every app, crash and error log check, screenshots | about 15 min | before a release candidate |
| `stable` | `full` on Haiku, then on RenkuOS (the VM is started and shut down by the script), each with an upgrade from the last release package (`gh release download`, kept in `verify-cache/`). Not yet: the ISO | about 1 h 50 min (17 + 89) | the build that is tagged Stable |

## Phase 1: unit tests at every build, kept out of the package

- [v] `scripts/ci/run-tests` (runs on Haiku): runs `make test` in every folder that has one, adds up the checks, fails on the first failure and lists the folders it ran, so a new app without a test shows up
- [v] `build.sh --test`: runs `run-tests` before it builds the package
- [v] `scripts/ci/check-package`: lists the files of the built package and fails when one is not on the expected list (no test binaries, no `.cpp`, no build folders)
- [v] `scripts/ci/check-style` (runs anywhere): trailing spaces, newline at the end, license header, lines over 100 columns; skips `src/decorator` and `src/controllook`
- [v] `scripts/ci/check-icons` (runs anywhere): every HVIF in `design/icons` parses, every SVG is well formed
- [v] `scripts/ci/check-tested` (runs anywhere): see phase 1b
- [v] `scripts/verify quick`: runs the above on the host and the Haiku VM and prints one summary
- [v] A test for each app that has none yet: `apply` has one; `controllook`, `decorator` (add-ons of app_server, the load test of `verify full`) and `uninstall` (`main()`, the smoke test) are listed in `tests/untested.txt` with the reason

## Phase 1b: how much of the code the tests reach

Measured on December 26, 2026: of 203 `.cpp` files, 50 are built into a test (`make -n test` in each app folder). 153 are not: about 95 are windows, views and list items, and about 58 hold other code (the programs of `src/apply`, the jobs that run in threads, the add-ons, drawing code, the `main()` files). The 50 that are tested have 60 to 100 percent line coverage (gcov, earlier run). So there is no full coverage, and one test per `.cpp` is not possible for the windows and views: they need a display and the window server.

- [v] `scripts/ci/coverage` (runs on Haiku, gcov): line coverage per file for the files that are built into a test; `sh scripts/ci/coverage [folder...]`. Baseline on December 26, 2026: 3,631 of 5,321 lines, 68.2 percent. Files that are built into a test and have no line run: `NocturneFonts`, `NocturneSystemIcons`, `NocturneTerminal`, `DepotFetch`, `NetworkFiles`; under 30 percent: `SettingsActions` 2%, `NocturneUpdates` 10%, `DockWindows` 11%, `NocturneDrawing` 12%, `FolderListing` 24%, `NocturneWeather` 28%. Keeping the report with each `verify` run is still to do
- [v] A list of the files that have no unit test, `tests/untested.txt`, one line each with the reason (window, view, `main()`, add-on, drawing): 154 of 211 files on December 26, 2026, 29 of them marked "logic still to be moved out" (the next item). `scripts/ci/check-tested` (runs anywhere, part of `verify quick`) fails for a `.cpp` that is neither built into a test (read from `make -n test`) nor on the list, and for a listed file that is in a test now, so a new file cannot slip in without a test
- [v] Move the logic out of the non-window files that have some, and test it. Done: `FolderOperations`, `KeymapFiles`, `NetworkWifi`, `NetworkCards`, `BatterySampler` (`BatteryLevel`), `NocturneFileIcons`, `PlayerEngine` (`PlayerAudio`: the loudness and the track text), `DockIcons` (`IconBoost`: the pixel arithmetic of the lit icon). Looked at and left: the jobs (`ScanJob`, `SearchJob`, `InstallJob`, `WeatherJob`, `CoverJob`, `DepotLoader`) are thread and message glue around code that is already tested (`NocturneApps`, `LauncherSearch`, `HandbookIndex`, `NocturneWeather`, `NocturneUpdates`), and the window tests start them; `LauncherIcons` and `AppIconCache` only ask the system for an icon (Tracker, the roster, app_server's team list) and have no arithmetic of their own (December 28, 2026)
  - State on December 27, 2026: `tests/untested.txt` no longer lists these files as untested, because the window tests build them (the jobs, `FolderOperations`, `KeymapFiles`, `NetworkWifi`, `NetworkCards`, `BatterySampler`, `PlayerEngine`, `DockIcons`, `LauncherIcons`) but that only shows they link and start; their logic is not checked by a test of its own yet. Done: `NocturneFileIcons` (text parts moved to `NocturneFileIconTable`, 26 checks) and `BatterySampler` (the arithmetic moved to `BatteryLevel`, 23 checks: full charge, percent without a 32 bit overflow, battery swap), `NetworkWifi` (names and the merge of a scan moved to `WifiNetworks`, 25 checks), `KeymapFiles` (18 checks on reading and writing in a temporary folder; the lists and `keymap -l` are not run) and `FolderOperations` (22 checks on create, rename, move and the name check in a temporary folder; `MoveToTrash` is not run because it would use the Trash of the person who tests). `NetworkCards` (the words moved to `NetworkCardText`, 50 checks; they found a bug: a hosts file line with a tab before the first space was split wrong, fixed in its own commit). Looked at and left: `LauncherIcons` (only system calls) and `DockIcons` (drawing), which the window tests start. Still to do: the jobs (`ScanJob`, `SearchJob`, `InstallJob`, `WeatherJob`, `CoverJob`, `DepotLoader`), `PlayerEngine`, `AppIconCache`. One class at a time: look at each file, move what needs no window, no thread and no system call into a class of its own, test it
- [v] Tests for the programs of `src/apply`: the command lines, the icon layout, the pose info bytes, the keys of the saved positions and the Backgrounds message are classes of their own now and `ApplyTest` checks them (164 checks, 94 to 100 percent of their lines). Found by it and fixed: a command line that is not understood was saved as a palette (`nocturne_apply fonts`, `nocturne_apply purple`), `fonts abc` applied font set 0, the saved icon positions of a name with a newline were restored to a wrong path, more than 32 wallpapers shifted a 32 bit mask. Not covered: the parts of the programs that talk to Tracker, the window server and `pkgman` (`main()`, `StopTracker`, `DockFrame`, `SetDecorator`), `nocturne_groups`, `nocturne_sysicons`
- [v] `nocturne_look nocturne` says success (exit 0, look saved) when the decorator or the control look add-on is not installed; it should fail and change nothing. Not changed yet: it needs a safe check on a VM, and `nocturne_activate` and `install.sh` call it without a fallback (fixed: exits 1, saves nothing)
- [v] A test of each window class that builds it with a `BApplication` on the VM (`src/common/NocturneWindowTest.h`, one `<App>WindowsTest` per app, built from the app's sources without `main()`): the window is shown far off screen, drawn for 0.4 s, checked for a size and quit. Done December 27, 2026 for Calculator, Depot (and its install details), Disk Usage, the dock and top bar, Files, Keymap, the launcher and handbook, Network (3 pages, interface, Wi-Fi), Player, Settings (main, welcome, optional apps), Updates, Vitals (3 pages). Not built: the popovers and the glass menu of the dock, `NameDialog`, `PlacePicker`, `SaverTestWindow` (they need a parent or arguments). Found no crash. 120 files left `tests/untested.txt`
- [v] A line coverage floor: `tests/coverage-floor`, checked by `verify full` with `scripts/ci/coverage --floor N` on the VM (the table is kept in `verify-report/`). It was 68 (measured 68.8, 3,735 of 5,429 lines) until the window tests of December 27, 2026 brought the windows and views into the measure: 11,223 of 25,865 lines, 43.4 percent, so the floor is 43. That is a change of what is measured, not a loss of tests: the logic files are as covered as before. Raise the number when tests are added; never lower it to pass. Windows are mostly drawing code that a person has to look at, so the share of them that the window tests run is low
- [v] The rest of the windows are covered by the smoke test and the screenshots of phase 2, not by unit tests: `tests/untested.txt` says so for each file, and `check-tested` fails a new `.cpp` that is in neither a test nor that list

## Phase 2: verification on the VM after the build

- [v] A clean snapshot of the Haiku VM, `clean-haiku` (December 26, 2026): Haiku R1~beta6 hrev59866+79, the build tools and the Haiku source in `~/haiku-src`, no Nocturne; an internal qcow2 snapshot made with the VM shut off. It also holds the old `media_addon_server` crash report on the Desktop, so a run counts only new reports. Make a new one the same way: `nocturne_uninstall --keep-extras`, `virsh shutdown`, `virsh snapshot-create-as haikur1beta4 clean-haiku "text"` (delete the old one first)
- [v] `scripts/ci/vm-restore` (instead of the planned `vm-run`; `verify` already runs commands with ssh): puts the VM back to the snapshot and waits for ssh and Tracker; 17 seconds
- [v] `scripts/ci/smoke` (runs on the VM on an installed Nocturne): starts each app, waits (`NOCTURNE_SMOKE_WAIT`, 5 s), fails when the app is not running, wrote no `started` line, logged an `ERROR` line, does not quit when asked, wrote no `closed` line (a crash) or when a new `.report` file shows up in `~/Desktop` or `cache/tmp`; the dock and the launcher are only looked at, the uninstaller is not started. Checked on the Haiku VM: 11 apps pass; a script that dies, one that logs nothing and one that ignores quit fail it. Not run on RenkuOS
- [v] Screenshots of the clean desktop, after the install, after the smoke test and after the uninstall, kept in `verify-report/` (ignored by git) with the logs. Settings, Vitals, Depot, Files and the launcher are not in them yet
- [v] The post-install and `nocturne_activate` run on the clean snapshot, and the uninstall brings back the stock Deskbar and removes the package and the settings (`verify full`). The upgrade from the last release is checked now (`NOCTURNE_UPGRADE_FROM`, used by `stable`; on Haiku with v0.5.69, December 27, 2026: the new version replaces the old, one package is left, the settings are the same). Not yet: a check that the stock look is really on the screen (only the screenshot)
- [v] `scripts/verify full`: `quick`, then restore, build the package with its tests (`build.sh --test 0.0-N`), install, 45 s wait, app_server, dock, look and package contents, smoke, errors in the logs, new crash reports, uninstall; 15 minutes. First run on December 26, 2026: everything passed except a check of mine that counted the old report of the snapshot (fixed). Not run on RenkuOS

## Run on RenkuOS

`verify full` passed on the RenkuOS VM on December 27, 2026 (hrev60072+1180, snapshot `clean-renkuos`, no Nocturne): the same steps as on Haiku, 1,677 unit checks, coverage 68.8 percent (before the window tests; 41.9 percent after them, so RenkuOS has its own floor in `tests/coverage-floor-renkuos`: it executes about 500 fewer lines than Haiku), the platform as in `tests/platform/renkuos.txt`, install, smoke, kill test, look switch, uninstall. It took 89 minutes against 16 on Haiku (the VM is slow to compile). Use `NOCTURNE_VM_HOST=user@192.168.122.78 NOCTURNE_VM_DOMAIN=renkuos NOCTURNE_VM_SNAPSHOT=clean-renkuos NOCTURNE_VM_HAIKU_SRC= scripts/verify full`. The snapshot `before-test-20261227` holds the VM as it was before, with Nocturne 0.5-117 installed.

## Phase 3: checks that Haiku and RenkuOS code has not moved under Nocturne

- [v] `scripts/ci/probe` (a test-only tool, instead of the planned `nocturne_probe`; not in the package): prints as text the hrev, the machine, the flavor, where each signature in the source is found (Deskbar, Tracker, Terminal, Haiku's own apps; `MISSING` when no program has it), the private `libbe` functions the source calls (`set_decorator`, `GetSystemColor`, ...), the launch daemon services, the `pkgman` commands and options, the tools and folders the scripts need. The signatures and functions are read from the source with grep, so new code is probed without a change to the tool. Two runs on the same system print the same text
- [v] A baseline of that output for each system in `tests/platform/` (`haiku.txt`, made on the clean snapshot, hrev59866+79; `renkuos.txt` is still to be made), and `scripts/ci/probe-diff`, which `verify full` runs on the clean VM before the install and which names each changed line (`-` the baseline, `+` the system). A new Haiku means a new baseline in the same commit
- [v] A load test of the add-ons, in `verify full` after the kill test: `nocturne_look stock`, 20 s, `app_server` and the saved look checked; `nocturne_look nocturne`, 60 s, `app_server`, the saved look and the dock checked. Not run on RenkuOS
- [v] Unit tests for what depends on the flavor, with both flavors faked through `NOCTURNE_SYSTEM_DATA_FOLDER` (`TestSystemFlavor`, the wallpapers, `RunningSystemFlavor` in `NocturneCommonTest`): they run in `quick`
- [v] The probe run on the RenkuOS VM (hrev60072+1180, December 27, 2026), its baseline in `tests/platform/renkuos.txt`: it differs from Haiku's only in the hrev and flavor lines. One `catattr` call stalled once, so the probe gives each call 10 seconds
- [v] A short note in this file for each RenkuOS break that happened, with the check that would have caught it. None has been recorded: the history (December 27, 2026) shows problems found on the RenkuOS VM, but each was in Nocturne, not in RenkuOS moving under it: the wallpaper set that first said "raiku" (0.5.51, fixed in `d9fc617`; the wallpaper names are tested in `NocturneCommonTest`), and a numbered launcher link left by an older install (`9de8606`, fixed with checks that fail on the old code). When a RenkuOS or Haiku update does break Nocturne, add a line here under the heading below: what broke, the commit that fixed it, and the check (a line of the probe baseline, a unit test or a step of `verify full`) that would have caught it

### Breaks caused by a system update

- Toolchain difference, found by `verify stable` on December 28, 2026: Haiku (gcc 15.3, libstdc++ 6.0.34) is newer than RenkuOS (gcc 13.3, libstdc++ 6.0.32). `NocturneDock` of release 0.5-123, built on Haiku, needs `CXXABI_1.3.15` and did not start on RenkuOS, so the upgrade step ended with the fallback Deskbar and the Watchdog giving up. Fixes: releases are built on RenkuOS; `scripts/ci/check-package --portable` fails a package that needs newer symbol versions than RenkuOS has (checked on the 0.5-123 package: it names the dock); `nocturne_start` and the Watchdog quit a Deskbar that the launch daemon does not own, so the dock can take the signature. Caught by: the upgrade-from-release step of `stable` (the one that built the old package on the other system)

## Phase 4: GitHub Actions

- [v] A hosted job (`.github/workflows/style.yml`): `check-style`, `check-icons`, `check-tested`, `shellcheck` (warnings and worse) on `scripts/`, `install.sh`, `build.sh`; runs on pushes to `main` and pull requests. Checked by running each step by hand; the first run on GitHub is the pull request that adds it
- [ ] A self-hosted runner on the PC that hosts the VMs (libvirt access, the ssh agent), started only for the jobs below
- [ ] `verify.yml`: `workflow_dispatch` with a `level` input (`quick`, `full`, `stable`) and a run on every push to `main` at `quick`; the self-hosted jobs never run for pull requests from forks
- [ ] Reports, logs and screenshots attached to the run as artifacts
- [ ] Branch protection on `main`: the hosted job must pass; `quick` must pass before a release

## Phase 5: the Stable release

- [v] Versions (written down in `docs/release-checklist.md`, not enforced by a workflow yet): a build for testing is a pre-release (`v0.6.0-rc.1`), a Stable build is a plain tag (`v0.6.0`). Only a plain tag is marked "Latest", so the README link points at a tested build
- [ ] `release.yml`: on a plain tag, runs `stable`, builds the package on the VM, checks its sha256 and attaches it to a release together with the reports. A failing check creates no release
- [ ] A GitHub Environment named `stable` with the owner as required reviewer, so the run waits for a button press before the RenkuOS stage
- [v] `docs/release-checklist.md` (written December 27, 2026, for releases made by hand; `release.yml` will replace the steps it can): what the person who tags does before and after, including what stays manual (a look at the screenshots, a try of the installer on real hardware)
- [v] The README (section Releases) says which tags are releases and which are pre-releases, and that no release has passed `stable` yet. It does not name one release as Stable until the `stable` level exists

## Phase 6: the install ISO

- [v] How the RenkuOS image is made (read from the files, December 27, 2026, nothing booted): `RenkuOS-x86_64-20261221-build00030.iso` (659 MiB) has the same layout as Haiku's `haiku-r1beta6-x86_64-anyboot.iso` (1.4 GiB): an ISO 9660 header of about 6 MB (README, boot catalog, `esp.image`, the floppy boot image) and an MBR with two partitions, a BFS partition of type `eb` (650 MiB on RenkuOS, 1.4 GiB on Haiku) that holds the system and its `system/packages`, and a 2.8 MB EFI partition. The volume name of the RenkuOS one is `haiku-nightly-x86_64`, so it is made by Haiku's own build (`anyboot` image) with RenkuOS's tree. Both can therefore be handled the same way. Linux cannot write BFS, so the package has to be added from a running Haiku (next item)
- [ ] A way to add `nocturne-VERSION-x86_64.hpkg` to a Haiku anyboot image: either Haiku's build with the package in `UserBuildConfig`, or a stock image booted in a VM, mounted, the package copied into `system/packages`, and the image written back
  - Tried on December 27, 2026 on the Haiku VM, with the Haiku R1~beta6 anyboot image copied there (7 min 48 s over scp: the VM disk is slow): `diskimage register image.img` makes the file a disk device and Haiku finds both partitions (`/dev/disk/virtual/files/N/0` is the BFS one, `/1` the EFI one); `mount -t bfs /dev/disk/virtual/files/N/0 /mountpoint` (the mount point must be an existing folder, `~/x` is not expanded by it) gives a writable volume with `system/packages` (143 packages, no `administrative` state folder, so a boot activates every package that is there), `_packages_` (the optional packages the Installer offers: compilers and the like) and `_sources_`. A Nocturne package was copied into `system/packages` (byte for byte the same, 78 MB), the volume unmounted and the file unregistered cleanly. The ISO 9660 header and the EFI partition are not touched, so the image should stay bootable
  - Not done: copying the image back, booting it (libvirt cannot read files in the home folder without a change of permissions that was not made; this user is not in the `kvm` group, so a direct `qemu` would run without acceleration), and running the Installer to see that the package is copied to the target and activated. Nocturne could also go in `_packages_`, as an optional package the person ticks in the Installer; which of the two is better is to be decided after the boot test
- [ ] The same for RenkuOS
- [ ] A VM boots the new image to the desktop with Nocturne installed (the ISO is checked, not only built)
- [ ] `scripts/ci/make-iso`, called by `stable`; the images stay on the disk of the machine that builds them (ignored by git), and are never pushed, attached to a release or uploaded

## Open questions

- Which Haiku hrev does the RenkuOS base follow, and does it update itself?
- Should `quick` also run on a RenkuOS VM, if that VM can be made reliable?
