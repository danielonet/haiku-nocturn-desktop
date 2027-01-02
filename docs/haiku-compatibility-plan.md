# Compatibility plan: when Haiku or RenkuOS updates

Status key: `[v]` done and checked, `[ ]` not done. What was built goes to [build-results.md](build-results.md). How a build is checked is in [stability-plan.md](stability-plan.md).

Written January 2, 2027. Option 1 is built (release v0.5.71); options 2 to 4 are not.

## The problem

A Haiku or RenkuOS update can make Nocturne stop working until a new Nocturne version is released. The maintainer cannot keep up with that by hand.

## Why it happens

| Part | What it uses | Risk | What a break looks like |
|---|---|---|---|
| Window look (`src/decorator`) | Private classes of `app_server`: `TabDecorator`, `Window`, `ServerWindow`, `FontManager`, `ServerBitmap`, `PatternHandler`. Haiku does not promise to keep them. | High | `app_server` crashes and takes the desktop with it |
| Control look (`src/controllook`) | `BControlLook` and its virtual methods, loaded into every app | Medium | Apps or `app_server` crash when the class layout changes |
| Programs (dock, launcher, Files, Settings, ...) | Haiku's public API | Low | A program built against newer headers asks for a symbol an older Haiku lacks (`Missing symbol: _ZN9BMenuItemC1...`); a library too new for RenkuOS (`CXXABI_1.3.15`) |
| Screen saver | `BScreenSaver` (public) | Low | Rarely |
| Scripts | The text output of `pkgman`, `launch_roster`, the Deskbar signature `application/x-vnd.Be-TSKB` | Medium | A script stops parsing or starting something |

The two add-ons are the problem. They are compiled against one revision of Haiku's headers and run inside `app_server`. A change in the layout of those classes is not caught at compile time on the user's machine.

### What is known

- The programs' two causes are fixed: they are built against the beta6 headers (`NOCTURNE_TARGET_HEADERS` in `packages/nocturne/build32.sh`), and the release is built on RenkuOS with `scripts/ci/check-package --portable`.
- On 32-bit Haiku the add-ons loaded without a rebuild on hrev59866, 60759 and 60764 ([32-bit.md](32-bit.md)). So not every update breaks them.
- No update has been seen to crash `app_server` with the add-ons yet in the tests. A crash seen on a real machine needs its crash report or `nocturne_logs --report` to be placed in the table above.

## The four options

They build on each other: option 1 stops the damage, option 2 limits what a break costs, option 3 finds a break before users do, option 4 removes the work.

### Option 1: fail safe (refuse to load on an untested Haiku)

The window look and the control look check the Haiku revision when they load. If it is newer than the last revision tested, they do not load, and Haiku uses its own look. The desktop stays up. The user has stock windows until the next Nocturne release.

What it costs in design: nothing on a tested revision. On a newer one, the look is missing until a release.

Work:
- [v] The revision is read from `uname()` (its version text starts with `hrev60764` or `hrev60072+1180`). It needs no shell and no Nocturne library, so it works inside `app_server`. `src/common/NocturneRevision.h` holds the tested ranges: Haiku hrev59866 to hrev60764 (any number of commits), RenkuOS hrev60072+1180 only.
- [v] `instantiate_decor_addon` and `instantiate_control_look` return `NULL` for an untested revision. The window look writes one line to `~/config/settings/Nocturne/logs/look.log` (at most 16 KB); the control look, which every program loads, writes nothing.
- [v] Confirmed in Haiku's source (`DecorManager::_LoadDecor`): a `NULL` from the add-on unloads it and app_server keeps its default decorator, both when the look is set and when the saved look is loaded at boot. Checked on the Haiku VM (hrev59866+79) with a build whose tested range was forced to end at hrev1: the set returned an error, the log line was written, app_server kept running, and a program started with Haiku's own controls.
- [v] `touch ~/config/settings/Nocturne/allow-untested` loads the add-ons anyway, for a person who wants to try a newer revision.
- [v] Tests: `TestRevision` in `src/common/NocturneCommonTest.cpp` (parsing, both ranges at and past their ends, the decision with and without the file, a missing folder, a buffer of size 0).
- [ ] Not checked: the bare stock window after a real boot with a refusing add-on. Nocturne writes its own look paths at login, so the test needs the add-on files themselves to refuse, which means a build with the forced range installed under the package path. Do this with the `verify full` step below.
- [ ] A `verify full` step that builds the add-ons with `-DNOCTURNE_HAIKU_LAST_REVISION=1`, switches to them and checks that app_server keeps running, the log line is written and the stock look stays.
- [ ] Settings says the look is off and why (today only `look.log` and the release notes do).
- [ ] Renew the tested range after each Haiku and RenkuOS revision that was tried (`NocturneRevision.h`, `docs/32-bit.md`, the release notes). Option 3 is meant to do this on a schedule.

Done when: a fake newer revision leaves the stock look and a running desktop, on Haiku and on RenkuOS.

### Option 2: split the package (core and look)

The programs, dock, launcher, top bar, palettes, wallpapers and scripts stay in the main package. The window look and the control look go in a second package, `nocturne_look`, that names the revisions it was built for. The main package has no upper limit. The look package is the only one that waits for a release.

What it costs in design: nothing on a tested revision. On a newer one, the user keeps the whole Nocturne desktop except the window chrome and the flat controls.

Work:
- [ ] Decide how the look package states its range (`haiku >= X` and `< Y` in `.PackageInfo`) and what `pkgman` and SoftwareUpdater do when an OS update would break the range: hold the OS update, or drop the look package. Test both on a VM before choosing; an update that is held back for a cosmetic package is not acceptable.
- [ ] `packages/nocturne/build.sh` and `build32.sh` build two packages; the main package recommends the look package instead of requiring it.
- [ ] The scripts (`nocturne_activate`, `nocturne_upgrade`, `nocturne_look`) work without the look package: palette, fonts, dock and wallpaper are set, the window look is skipped. (`build32.sh` already has guards for a missing dock and programs; the same pattern.)
- [ ] Settings shows the look as "not installed for this Haiku" with a one-line reason, and its Window header and Window Style rows are disabled.
- [ ] `check-package` checks both packages; tests never ship in either.
- [ ] An upgrade test in `verify stable` from the single package of v0.5.70 to the two packages.
- [ ] Docs: README, `docs/32-bit.md`, `docs/release-checklist.md`.

Done when: on a Haiku revision outside the range, `pkgman install nocturne` gives a working Nocturne desktop with the stock window frames, and nothing crashes.

### Option 3: find a break before users do

A job builds and starts Nocturne against the newest Haiku nightly (and the newest RenkuOS image) on a schedule and reports what moved. A break becomes a planned rebuild instead of a bug report.

What it costs in design: nothing.

Work:
- [ ] A nightly Haiku VM image and a way to renew it (the plan for images is in stability-plan.md, phase 6: adding a package to the Haiku image already works).
- [ ] A `scripts/verify compat` level: build the add-ons against the headers of that revision, load them in a clean session, run the smoke test, and compare with `tests/platform/*.txt` (the platform baseline already exists for the released revision).
- [ ] Headers: fetch the headers of the exact revision under test (the 32-bit build already clones the Haiku source sparsely; use the tag or commit of the revision).
- [ ] A schedule on the self-hosted runner (`nocturne-vms`), weekly, and a GitHub issue opened when it fails, with the log and the revision.
- [ ] A small table in `docs/32-bit.md` and the README with the last revision that passed, updated by the job (or by hand after each run).
- [ ] The same for 32-bit: one run on the T43 or a 32-bit VM per new Haiku release, not per nightly (the VM is damaged and the T43 is a real machine; decide which).

Done when: a Haiku nightly that breaks the window look produces an issue within a week, with the revision named.

### Option 4: send the window look to Haiku

If the decorator lives in Haiku's own source, Haiku's developers keep it building when they change the classes. This is the only option that removes the maintenance, and the slowest.

What it costs in design: Haiku's reviewers may not accept everything (for example the bar header with the centered title and stripes, or the amber palette). The accepted part is maintained by them; the rest stays as an add-on under options 1 to 3.

Work:
- [ ] Read Haiku's patch rules again (CLAUDE.md links them) and ask on the Haiku developer list or in the forum which of the parts they would take, before writing patches.
- [ ] Split the decorator into small, separate patches for review.haiku-os.org: first the parts that are generic (the `header=bar` layout as another decorator style, the resize triangle), then the look.
- [ ] Keep the code like Haiku's own (the style rules are already followed; `src/decorator` stays close to FlatDecorator).
- [ ] Track each patch here with its Gerrit link and its state; do not count it as done until it is merged.
- [ ] After a merge, the Nocturne add-on shrinks to what Haiku did not take.

Done when: a Haiku nightly contains the decorator style that Nocturne's Bar window look uses, and the Nocturne add-on does not need to be rebuilt for it.

## What you give up in design, by option

| Choice | You lose | You keep |
|---|---|---|
| Options 1 and 2 | Nothing on a tested revision. On a newer revision: the bar header, the app icon and stripes in the title, the resize triangle, the sheen, and the flat amber controls in other apps, until a release. | Palette and the rest of the desktop (with option 2; with option 1 alone, the look is stock but the desktop still starts) |
| Options 1, 2 and 3 | The same, for a shorter time, because a break is found earlier | |
| Option 4 | Whatever Haiku does not accept | What is merged is maintained by Haiku |
| Fallback: drop the window look for good | The window chrome of Nocturne: the bar across the window, the icon and stripes in the title, the resize triangle, the sheen. Haiku's own frame in the palette colors. | The palette and the amber tab color |
| Fallback: drop the control look too | Flat controls and amber toggles in other programs. Haiku's controls in the dark palette. | All Nocturne programs: they draw their own views (cards, rings, tiles) |

The dock, launcher, top bar, Files, Depot, Settings, screen saver, wallpapers and palettes stay in every case.

## Order

1. Option 1 first. It is the smallest change and it removes the crash, which is what hurts most.
2. Option 3 next, because it tells how often a break really happens and so whether option 2 is worth its size.
3. Option 2 when option 3 shows breaks more often than a release a quarter.
4. Option 4 in parallel, after a first answer from Haiku's developers. It does not block the others.
5. The fallback (dropping the window look) only if the cost of 1 to 3 stays too high after two Haiku updates.

## Risks

- `app_server` has no shell and little room for checks at load time; the revision source for option 1 must be read without the Nocturne libraries. Decide this first.
- A layout change can happen without a revision change that Nocturne can see (a RenkuOS fork moves on its own). Option 3 needs the RenkuOS image too, not only Haiku's nightly.
- Option 2 changes the package name and layout: it needs an upgrade path from v0.5.70, and a `nocturne_uninstall` that knows both packages.
- Each option adds to `scripts/verify`; keep `quick` under its current time.
