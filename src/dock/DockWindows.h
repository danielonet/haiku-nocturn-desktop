/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef DOCK_WINDOWS_H
#define DOCK_WINDOWS_H


#include <vector>

#include <OS.h>
#include <Rect.h>
#include <String.h>
#include <SupportDefs.h>


struct WindowEntry {
	int32 token;
	team_id team;
	BString name;
	uint32 workspaces;
	bool minimized;
	bool zoomable;
	BRect frame;
};


// The titled, normal windows of other apps, as the Deskbar's window list shows them.
std::vector<WindowEntry> ListWindows(team_id ownTeam);

// False for a dialog-like window (one that can not be zoomed) of an app that also has a window
// that can: it shows on the tile of the app, not on a tile of its own.
bool HasOwnTile(const std::vector<WindowEntry>& windows, size_t index);

// True when one of the windows belongs to the app with the signature.
bool HasWindowOf(const std::vector<WindowEntry>& windows, const BString& signature);

// True while the screen saver covers the screen. A copy of the screen taken then is a picture
// of the saver, which stays on the bars after it has gone.
bool ScreenSaverShown(team_id ownTeam);

// True when the mouse pointer is inside the rectangle (in screen coordinates). A copy of the
// screen taken then can have the pointer in it, which stays on the bar as a ghost.
bool MouseInside(BRect frame);

// Describes the workspace and the windows of other apps that are on screen behind the dock, and
// where they are. It differs from an earlier one when what the dock copied from the desktop is
// out of date: each workspace can have its own wallpaper.
BString BehindSignature(team_id ownTeam, BRect dockRect);

// True when a window of another app that is on screen now reaches into the rectangle where the
// dock sits while it is shown.
bool WindowCovers(team_id ownTeam, BRect dockRect);

BString AppNameForTeam(team_id team);

// Windows that open with their lower edge under the dock are moved clear of it, and windows
// whose tab is under the top bar are moved down at any time. After it has opened, a window may
// be dragged or resized down behind the dock: moving it back there fought the user's drag and
// made the resize handle unusable. Nothing in Haiku lets a window ask for a reserved edge, so
// the dock looks at the window list. A window too tall for the room between the two bars is
// moved up only as far as the top bar allows.
void KeepWindowsClearOfBars(team_id ownTeam);

// Changes whenever a window opens, closes, is renamed, is minimized or moves to another
// desktop, and when the desktop shown changes, because the dock lists the apps of that
// desktop. The desktop is a number from 0; without it, the desktop shown.
BString WindowSignature(const std::vector<WindowEntry>& windows, int32 desktop);
BString WindowSignature(const std::vector<WindowEntry>& windows);

// The windows that are on the desktop, or on the desktop shown.
std::vector<WindowEntry> WindowsOnDesktop(const std::vector<WindowEntry>& windows,
	int32 desktop);
std::vector<WindowEntry> WindowsOnDesktop(const std::vector<WindowEntry>& windows);


#endif	// DOCK_WINDOWS_H
