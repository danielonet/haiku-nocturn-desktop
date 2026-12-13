# Plan: Nocturne Network, the panel behind the network widget

Status: first slice built 2026-12-13 in `src/network` (signature `application/x-vnd.Nocturne-Network`,
part of the Nocturne package). The network widget in the top bar opens it. It reads state and
shows it; changing settings still goes through Haiku's Network preferences, which a button opens.

## What is wanted

A replacement for the top bar's network menu and, over time, for Haiku's Network preferences,
inspired by Ubuntu's Netplan ([article](https://ubuntu.com/blog/netplan-configuration-across-desktop-server-cloud-and-iot)),
but with everything the Haiku app supports.

## What Netplan teaches

The article is about one idea, not a screen: **one place is the single source of truth** for all
network configuration, in a plain declarative format, and a status view (`netplan status`) shows
the live state of every interface next to it. Graphical tools write into it and stay in sync.
For Nocturne that means:

- an **Overview** that lists every interface with its live state, addresses, gateway, DNS and
  traffic (done);
- all configuration in one readable place, shown by the panel, so what you see is what is
  stored (Haiku's files under `settings/network`);
- changes made in the panel and in Haiku's own tools always agree, because both edit the same
  files; the panel never keeps a second copy.

No screenshots of Ubuntu's own settings window are in the article; the visual style follows
Vitals (cards on the system colors).

## What Haiku's Network preferences does

| Area | Where Haiku keeps it | In Nocturne Network |
|---|---|---|
| Interfaces: DHCP or static IPv4/IPv6, gateway, MTU, media | `~/config/settings/network/interfaces`, `BNetworkSettings` | Overview shows it (done); editing done (step 2) |
| Wi-Fi: scan, join, leave, saved networks | `BNetworkDevice`, `WPASupplicant`, `~/config/settings/network/wpa_supplicant.conf` | Page and join window done (step 3); untested beyond a crash fix on one laptop |
| Host name | `settings/network/hostname` | Shown (done); editing done (step 2) |
| DNS servers, search domain | `settings/network/resolv.conf` | Shown (done); editing done (step 2) |
| Hosts file | `settings/network/hosts` | Shown and editable (step 5) |
| Services (ssh, ftp, telnet): on or off | `settings/network/services` and the user's copy, started by `net_server` | Shown with running state (done); switching on and off done (step 2) |
| Profiles | none in this Haiku version | Left out |

## Steps

1. **Overview, Name and DNS, Services as read-only pages; the widget opens the panel.** Done and
   checked on the VM (Ethernet only; no Wi-Fi device there).
2. **Editing:** IPv4 and IPv6 settings for an interface (DHCP or manual), host name, DNS, and
   switching services on and off. Write through `BNetworkSettings` so net_server picks the
   changes up; keep Haiku's file format.
3. **Wi-Fi (done, needs hardware testing):** the list of networks with signal strength and security, join with a password,
   leave, saved networks. Needs real hardware or a USB passthrough to test.
4. **The top bar widget (done; NetworkPopover.h in the dock):** a small popover (like Ubuntu's quick settings) with the connection
   name, Wi-Fi toggle and the list of nearby networks, and "Network settings" to open the panel.
5. **Replace Haiku's Network preferences (done in code, untested on hardware):** the "Haiku Network
   preferences" button is gone. To cover what it had, the interface window gained MTU, IPv6 on or
   off and "Use this interface", and Name and DNS can edit the hosts file. Not covered: a fixed
   IPv6 address and the interface media setting; Haiku's own app is still installed for those.

## Open questions

1. Should the panel keep a "Profiles" idea (named sets of settings), as Netplan keeps named
   configurations? Haiku does not have it today.
2. Is a popover for the widget wanted, or does a click open the full panel?
