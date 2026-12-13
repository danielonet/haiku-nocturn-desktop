# Plan: a new activity monitor for Haiku

Status: first version built 2026-12-13 in `src/vitals` (this repository, signature
`application/x-vnd.Nocturne-Vitals`, part of the Nocturne package). It has the sidebar with live mini
graphs and the Processor, Memory, Network, File systems and Processes pages (search, sort, quit,
force quit). Ctrl+Alt+Del also opens Vitals, through an input_server filter (`src/keys`); see
"Opening instead of the stock app". Still to do: Apps page, process details and priority, settings, an icon, and
the opening-instead-of-ActivityMonitor step. Researched 2026-12-13. A separate app from Inkwell; "Vitals" is a
working name.

## What is wanted

An activity monitor that opens instead of Haiku's stock one, looking like Ubuntu's
resource monitor.

## The look

Ubuntu 26.04 ships [Resources](https://apps.gnome.org/Resources/) in place of GNOME System
Monitor ([release notes](https://documentation.ubuntu.com/release-notes/26.04/summary-for-lts-users/)).
Take the layout from Resources, and the file system table and stacked CPU graph from
System Monitor.

![Resources: processor page](https://static.gnome.org/catalog/app-screenshot/org.gnome.Resources/3.png)

![Resources: processes page, dark](https://static.gnome.org/catalog/app-screenshot/org.gnome.Resources/2.png)

![Resources: memory page, dark](https://static.gnome.org/catalog/app-screenshot/org.gnome.Resources/4.png)

![System Monitor: stacked CPU graph](https://static.gnome.org/catalog/app-screenshot/org.gnome.SystemMonitor/Resources.png)

![System Monitor: file systems](https://static.gnome.org/catalog/app-screenshot/org.gnome.SystemMonitor/Disks.png)

    +------------------+------------------------------------------+
    | Apps             |  Processor                               |
    | Processes        |  [x] Show each CPU                       |
    |                  |  +------------+  +------------+          |
    | Processor   18 % |  | /\_/\__    |  | __/\___    |          |
    | [small graph]    |  | CPU 1 18 % |  | CPU 2  2 % |          |
    | Memory      41 % |  +------------+  +------------+          |
    | [small graph]    |                                          |
    | Network          |  Teams 62   Threads 410   Up 3 h 12 min  |
    | [small graph]    |                                          |
    | File systems     |                                          |
    +------------------+------------------------------------------+

- A sidebar with a live mini graph and value for each resource; the page is on the right.
- Rounded cards, filled line graphs, one color per resource (CPU blue, memory pink,
  network teal, disks orange).
- Light and dark from the system colors.
- Drawn with our own `BView`s; no web view.

## Features

| Page | Shows | Haiku source |
|---|---|---|
| Apps | Running applications with icon, CPU, memory; quit | `BRoster`, team calls below |
| Processes | Team, ID, CPU %, memory, threads, user, priority; search, sort | `get_next_team_info`, `get_team_usage_info`, `get_next_thread_info`, `get_next_area_info` |
| Processor | Total and per CPU graphs, frequency | `get_cpu_info`, `get_cpu_topology_info` |
| Memory | Used, cached, swap, page faults | `get_system_info` |
| Network | Receive and send per interface | `BNetworkInterface::GetStats` |
| File systems | Volume, type, total, free, usage bar | `BVolumeRoster`, `BVolume` |

Process actions: quit (ask the app), kill, change priority, show in Tracker, details
(arguments, threads, memory areas). Confirm before killing, and warn for system teams.

Settings: update interval (default 1 s), history length, units.

Left out for now: GPU, temperature, battery, and disk or network use per process. No
public call for the per-process numbers was found
([OS.h](https://github.com/haiku/haiku/blob/master/headers/os/kernel/OS.h)).

The stock [ActivityMonitor](https://www.haiku-os.org/docs/userguide/en/applications/activitymonitor.html)
also graphs semaphores, ports, threads, teams, block cache, clipboard sizes, media nodes
and temperature, and can put graphs on the Desktop as replicants
([sources](https://github.com/haiku/haiku/blob/master/src/apps/activitymonitor/DataSource.cpp)).
Decide which of these users would miss.

## Opening instead of the stock app

Two different things could be meant:

- **ActivityMonitor** (signature `application/x-vnd.Haiku-ActivityMonitor`). The system
  folder is read-only, so do not overwrite it. Give Vitals its own signature, a Deskbar
  menu entry and a keyboard shortcut set in the Shortcuts preferences. To check on the VM:
  who else launches the stock app, and whether its menu entry can be hidden.
- **Team Monitor** (Ctrl+Alt+Del). It is shown by the input server, not by
  ActivityMonitor ([guide](https://www.haiku-os.org/docs/userguide/en/teammonitor.html)).
  Replacing it would likely need an input server add-on that catches the keys first. Not
  verified, and it is the way out when the desktop hangs, so keep the original reachable.

### Decided and built

- The stock ActivityMonitor and Team Monitor stay installed, so the uninstall can leave Haiku as it
  was and the desktop always has a way out.
- Ctrl+Alt+Del opens Vitals. Haiku's keyboard device shows the Team Monitor itself before any
  filter sees the keys, and it cannot be turned off from outside. `NocturneKeys`, an input_server
  filter in the Nocturne package, lets every key through and launches Vitals. Both windows
  appear: checked on the VM after a reboot.
- The dock and launcher open Vitals as an app; no shortcut for the stock ActivityMonitor was
  found to replace, because Haiku does not bind one by default.

## Design

- C++11, the Interface Kit, and the [coding standards](coding-standards.md).
- Its own repository. Reuse Inkwell's test, coverage and packaging scripts.
- Portable and unit tested: sample history, CPU % from time differences, unit formatting,
  process sorting and filtering.
- Haiku only: the samplers, one thread that collects and posts messages, and the views.
- Sample only what is visible, plus the sidebar graphs. The monitor must stay cheap.

## Steps

1. **Try on Haiku:** check the calls in the table, per-team memory cost, network counters
   in a VM, and both ways of opening the app.
2. **Window and sidebar** with the Processor and Memory pages.
3. **Processes** page with search, sort, quit and kill.
4. **Apps, Network, File systems** pages.
5. **Settings, dark theme, icon, help, `.hpkg`.**
6. **Opening instead of the stock app.**

Each step ends with a run on Haiku.

## Open questions

1. Replace ActivityMonitor, Ctrl+Alt+Del, or both?
2. Is the Resources layout right, or System Monitor's three tabs?
3. Name and repository.
