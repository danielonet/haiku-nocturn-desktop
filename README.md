# haiku-nocturn-desktop
reconceptualizing Haiku desktop design and usability 

## Design

Nocturne is a dark, flat look for Haiku that keeps the BeOS yellow window tab and adds a query-powered launcher and an optional bottom-center dock.

- [`design/index.html`](design/index.html): the spec, with color, type, components and what Haiku supports today
- [`design/screens/desktop.html`](design/screens/desktop.html): desktop with Deskbar, Tracker and Terminal
- [`design/screens/launcher.html`](design/screens/launcher.html): launcher overlay with live query results
- [`design/screens/dock.html`](design/screens/dock.html): top bar and bottom-center dock
- [`design/screens/depot-home.html`](design/screens/depot-home.html): HaikuDepot redesign, home view
- [`design/screens/depot-app.html`](design/screens/depot-app.html): HaikuDepot redesign, app page
- [`design/screens/updater.html`](design/screens/updater.html): SoftwareUpdater redesign

Open the files in a browser. Each screen is a 1440×900 mockup in plain HTML and CSS.

## App bundle

Installing Nocturne also installs a set of apps from HaikuDepot. The bundle is a package, `nocturne_desktop`, that holds no programs and lists the apps as requirements. It starts with Firefox.

To build and install it on Haiku (x86_64):

```sh
cd packages/nocturne_desktop
./build.sh
pkgman install build/nocturne_desktop-0.1-1-x86_64.hpkg
```

To add an app, put its HaikuDepot package name on a new line in [`packages/nocturne_desktop/apps.txt`](packages/nocturne_desktop/apps.txt) and build again with a higher version, for example `./build.sh 0.2-1`.
