# Nocturne: notes for Claude

Nocturne is a desktop look and layout for Haiku: window decorator, control look, palettes, Settings app, launcher, dock and top bar, screen saver.
Plan: `docs/work-plan.md`. Build record, decisions and leftovers: `docs/build-results.md`. Design source of truth: `design/index.html`.

## Code style: follow Haiku's coding guidelines

Source: https://haiku-os.org/development/coding-guidelines (Haiku rejects code that does not follow it) and
https://dev.haiku-os.org/wiki/CodingGuidelines/SubmittingPatches.
Nocturne code should read like Haiku code, so pieces can go upstream. The first rule: make code consistent with the code around it.
When touching an existing file, match its style.

### Layout
- Tabs for indentation, editor tab width 4. Lines at most 100 columns.
- Wrapped lines get one extra tab, plus one more tab per expression level. `&&` and `||` start the next line.
- Namespace contents are not indented. Spaces around operators and after commas.
- Braces: opening brace on the same line for `if`/`for`/`while`/`switch`/classes. For functions, return type on its own line and the brace on its own line:
  ```
  static int32
  my_static_function()
  {
  	return 42;
  }
  ```
- Omit braces for single-line statements (statement on its own line). Always use braces for multi-line statements.
- Constructor initializer lists: the `:` on its own line, one initializer per line.
- Class declarations: `public:` / `private:` sections, with a redundant `private:` before the fields.
- Two blank lines between functions and after the license block, includes and defines. Newline at end of file. No trailing whitespace.

### Naming
- Classes, structs, types, namespaces, functions: `InterCaps`. Variables: `interCaps`.
- Members `fName`, constants `kName`, globals `gName`, statics `sName`, private methods `_Name()`.
- Full words, no abbreviations (`message`, not `msg`; `rect`, not `r`). US English in names and comments.

### Language and API use
- Use Haiku types: `int32`, `uint32`, `status_t`, `off_t`, `NULL`, `true`/`false`.
- Prefer Haiku APIs over rolling your own: `BObjectList` over `BList`, `BString` (with `<<` and `SetToFormat()`) over `malloc`/`sprintf`/fixed buffers.
- C++ casts, not C casts. Use `const` properly. Prefer stack objects. Initializer lists over assigning in the constructor body.
- Boolean conditions only: `pointer != NULL`, `value != 0`. Parenthesize bitmask tests: `(flags & kFlag) != 0`.
- No assignment inside `if`/`while` conditions. Use a `for (;;)` with a `break` instead.
- Do not check for `NULL` before `delete` or `free`. No parentheses around return values.
- No `else` after a block that returns. No gotos. Use inlines sparingly.
- Locking: use the `AutoLock` template, never `BAutolock` and never `Lock()`/`Unlock()` by hand.

### Includes
- Own header first, then POSIX headers, then Haiku `<...>` headers, then local `"..."` headers. Alphabetical within each group. No `<path/x.h>` unless needed.

### Comments and cleanliness
- C++ `//` comments. Comment above a block, or below a single line and indented by a tab. Comment why, not what. No names or initials in comments, no `// hack!` (explain why it is fragile).
- No dead, commented-out or `#if 0` code, and no leftover debug printfs. Debug code goes in `#if DEBUG` blocks and uses `ASSERT`. Nocturne's own debug switch is the `NOCTURNE_DEBUG` environment variable.
- License header on every source file, MIT, in Haiku's format (`Copyright <years>, <owner>. All rights reserved. Distributed under the terms of the MIT License.`).
  Files derived from Haiku's FlatDecorator or FlatControlLook keep Haiku's copyright and add ours.
- Header guards with two blank lines before `#endif	// NAME_H`. No blank line between the license block and the guard.
- Style-only clean-ups go in their own commit marked "no functional changes", never mixed with behavior changes.
- Formatting: `.clang-format` in the repo root approximates the style (`pip install clang-format`, then `clang-format -i <files>`).
  It cannot do Haiku's constructor initializer layout (`:` on its own line) or tab-aligned class members, so fix those by hand. Do not run it on `src/decorator` or `src/controllook`, which stay close to Haiku's own files.
- Tools: `haiku-format` (https://github.com/owenca/haiku-format) or the `src/tools/checkstyle` script in Haiku's tree. They give false positives, so judge each hit.

## Logging
- Every Nocturne program logs to one folder, `~/config/settings/Nocturne/logs`, through `src/common/NocturneLog.h`: `Nocturne::Log::Start("Name")` first in `main()`, `Log::Stop()` last, `Log::Info()` and `Log::Error()` for flow and failures. A new app wraps `main()` in `try`/`catch (...)` with `Log::Exception("main")` and puts `NOCTURNE_GUARDED_DISPATCH(BWindow, "ClassName")` in each window and application class.
- Log events (start, close, a failure), never every redraw or every message: logs must stay small. Programs are built with `-fno-omit-frame-pointer -rdynamic` so the stack traces have names.
- `nocturne_logs --report` collects the logs for a bug report.

## Tests
- One class per `.h`/`.cpp`. Logic that needs no window (text, numbers, parsing, ordering) goes in classes or functions of its own, so it can be tested.
- `make test` in an app folder runs its tests on Haiku (the Haiku headers do not exist elsewhere), with `src/common/NocturneTest.h`. `src/common` has its own `make test`. Tests never touch the real settings: set `NOCTURNE_SETTINGS_FOLDER` to a temporary folder (see `Nocturne::SettingsFolder()`).
- A bug found while writing a test gets its own commit, with the check that shows it.

## Checking a change before it goes to main
Run `scripts/verify` on the Haiku VM before a change is merged into `main` (it checks the last commit, so commit first):
- While working on one app: `scripts/verify app NAME` (`NAME` is the folder in `src/`, for example `dock`). It checks the working tree, not only the commit, and builds and tests only that app.
- A change that touches `src/common`, a script, the install, the package or what happens on a real desktop (start, dock, Watchdog, look): `scripts/verify quick` (over 10 minutes: every unit test and a full compile). That is enough to merge.
- `scripts/verify full` is only for making a release version, pre-releases included. Do not run it, or ask for it, before a merge.
- Say which level was run, and which not, when asking to merge. A level that failed is reported with its output, never skipped.
- `stable` is only for the build that is tagged Stable. Test builds are pre-releases, checked with `full`.

## Releases and stability
The method and its open items: `docs/stability-plan.md`.
- When asked for a release, run `scripts/verify` first. Before a stable release, ask which level (`quick`, `full`, `stable`) and suggest `stable`. Say plainly what a level does not check yet: `stable` runs `full` on Haiku and RenkuOS with an upgrade from the last release, but the install ISO is not checked (phase 6 of the plan).
- A release goes out only after the chosen level passes on the Haiku VM. Say when RenkuOS was not tested.
- Only plain version tags are marked Latest. Tests never ship: `check-package` must pass.
- A new `.cpp` gets a unit test, or an entry with the reason in `tests/untested.txt`; `scripts/ci/check-tested` fails otherwise.


## Commits and patches
- Commit title is at most 50 characters and descriptive. Then a blank line, then what and why. `Fixes #<ticket>.` on its own last line when a ticket exists.
- Commits must end with `Co-Authored-By: Claude Sonnet 5.5 <noreply@anthropic.com>`. Do not push unless asked.
- Anything meant for upstream Haiku goes to review.haiku-os.org (Gerrit) as small separate patches: `git push origin master:refs/for/master`.
  Keep the `Change-Id:` at the end of the message when amending. The git name and email must match the Gerrit account.

## Project rules learned the hard way
- Never overwrite an add-on file that is loaded (decorator, control look, screen saver). It crashes app_server. Switch away, remove the file, copy, switch back (see the `install` targets).
- `BPrivate::set_decorator` needs a full path. `Default` is the stock decorator.
- Stop or start the Deskbar with `launch_roster stop|start x-vnd.Be-TSKB`. A plain quit makes it restart.
- The dock app uses the Deskbar's signature `application/x-vnd.Be-TSKB` so Tracker and `BWindow::Zoom` use the top bar's frame. Start it by path (`nocturne_start`), never by signature, and do not run `mimeset` on it.
- Tracker saves icon positions when it quits: stop it with `launch_roster stop x-vnd.Be-TRAK` before writing them (see `nocturne_icons`).
- Every app needs an application signature (rdef resource), or BRoster and the dock cannot identify it.
- Inside app_server, `ui_color()` returns app_server's own defaults. Read the colors from `DesktopSettings`.
- The Haiku VM: `ssh user@192.168.122.12`. Reboot with `virsh -c qemu:///system reset haikur1beta4`, because `reboot` and `shutdown -r` do nothing there.
  Screenshot with `virsh -c qemu:///system screenshot haikur1beta4 file.ppm`.
- Palettes, sizes and colors come from `design/index.html`. Do not invent new values in code.
