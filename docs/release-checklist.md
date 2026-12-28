# Release checklist

What the person who tags a release does, before and after. The method behind it is in [stability-plan.md](stability-plan.md). Nothing here runs by itself yet: `release.yml` is still to be built, so each step is done by hand.

## Which kind of release

| Tag | Kind | Checked with | Marked Latest |
|---|---|---|---|
| `v0.6.0-rc.1` | pre-release, a build to try | `scripts/verify full` | no (`--prerelease`) |
| `v0.6.0` | release | `scripts/verify full` now, `stable` once it exists | yes |

Only a plain tag is marked Latest, so the download link of the README always points at a checked build. A build that is not finished is an `-rc` pre-release, never a plain tag.

## Before the tag

1. Everything for the release is merged into `main`, and the working tree is clean (`git status`).
2. Run `scripts/verify full` on the Haiku VM from `main`. It must end with `== full passed`. `scripts/verify stable` is not built yet: until it is, say in the release notes that RenkuOS was not tested, and that the install ISO was not checked.
3. Look at the screenshots in `verify-report/full-DATE/` by hand (the clean desktop, after the install, after the smoke test, after the kills, after the uninstall). A script cannot see a broken layout.
4. Read `verify-report/full-DATE/errors.log` and `nocturne-logs.txt`: no `ERROR` lines that are not understood.
5. If the platform step failed because Haiku changed, look at what moved before the baseline in `tests/platform/` is renewed.
6. The version number is higher than the last one (`git rev-list --count HEAD` is the build number in the package version). Change the version in the README download line.

## The tag

1. Commit the README change to `main`.
2. Build the package on the **RenkuOS** VM from that commit: `git archive HEAD` to the VM, then `bash packages/nocturne/build.sh VERSION`. RenkuOS has the older libstdc++, so the package then runs on both systems; one built on Haiku can need symbols RenkuOS lacks (the dock of 0.5-123 did). The tests are never in the package, and `sh scripts/ci/check-package --portable PACKAGE` must pass (it fails on a package that asks for a newer CXXABI/GLIBCXX than RenkuOS has).
3. Copy the `.hpkg` back and compare the sha256 on both sides.
4. Push `main`, then create the release:
   - release: `gh release create vX.Y.Z nocturne-VERSION-x86_64.hpkg --title "..." --notes "..."`
   - pre-release: the same with `vX.Y.Z-rc.N` and `--prerelease`
5. The notes say which level passed, what was not tested (RenkuOS, real hardware), and what changed.

The install ISOs, `.hpkg` files and disk images other than the Nocturne package are never pushed, attached to a release or uploaded.

## After the tag

1. Open the release page: the package is there, the sha256 matches, the pre-release or Latest mark is right.
2. Install the package from the release on a fresh Haiku VM (not the build machine) and turn Nocturne on.
3. What stays manual, because no VM shows it: an install on real hardware, and a look at the screen saver, the sound and the battery on a laptop.
4. Update `docs/build-results.md` with the build and the open items.
