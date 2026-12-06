# haiku-nocturn-desktop
reconceptualizing Haiku desktop design and usability 

## Design

Nocturne is a dark, flat look for Haiku that keeps the BeOS yellow window tab and adds a query-powered launcher, an optional bottom-center dock, a screen saver and one app for every setting.

- [`design/index.html`](design/index.html): the spec, with color, type, components and what Haiku supports today
- [`design/screens/desktop.html`](design/screens/desktop.html): desktop with Deskbar, Tracker and Terminal
- [`design/screens/launcher.html`](design/screens/launcher.html): launcher overlay with live query results
- [`design/screens/dock.html`](design/screens/dock.html): top bar and bottom-center dock
- [`design/screens/depot-home.html`](design/screens/depot-home.html): HaikuDepot redesign, home view
- [`design/screens/depot-app.html`](design/screens/depot-app.html): HaikuDepot redesign, app page
- [`design/screens/updater.html`](design/screens/updater.html): SoftwareUpdater redesign
- [`design/screens/screensaver.html`](design/screens/screensaver.html): screen saver with night sky, lighthouse and winter forest images
- [`design/screens/settings.html`](design/screens/settings.html): Nocturne Settings, the app for every setting, on its Appearance page
- [`design/screens/settings-saver.html`](design/screens/settings-saver.html): Nocturne Settings on its Screen saver page

Open the files in a browser. Each screen is a 1440×900 mockup in plain HTML and CSS. PNG screenshots of each screen are in [`design/screenshots`](design/screenshots).

## Plan

[`docs/work-plan.md`](docs/work-plan.md) breaks the work into eight components, stacked in build order, with tasks, done-when checks, milestones and risks.

## App bundle

Installing Nocturne also installs a set of apps from HaikuDepot. This is done with two packages that hold no programs and list the apps as requirements:

| Package | Installs | App list |
|---|---|---|
| `nocturne_desktop` | Firefox | [`apps.txt`](packages/nocturne_desktop/apps.txt) |
| `nocturne_desktop_extras` (optional) | LibreOffice, plus everything in `nocturne_desktop` | [`extras.txt`](packages/nocturne_desktop/extras.txt) |

To build and install them on Haiku (x86_64):

```sh
cd packages/nocturne_desktop
./build.sh
pkgman install build/nocturne_desktop-0.2-1-x86_64.hpkg
pkgman install build/nocturne_desktop_extras-0.2-1-x86_64.hpkg   # optional
```

To add an app, put its HaikuDepot package name on a new line in `apps.txt` (installed for everyone) or `extras.txt` (optional), then build again with a higher version, for example `./build.sh 0.3-1`.
