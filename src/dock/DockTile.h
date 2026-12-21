/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef DOCK_TILE_H
#define DOCK_TILE_H


#include <Bitmap.h>
#include <OS.h>
#include <String.h>
#include <SupportDefs.h>


// A pinned item of the dock: an app (by signature) or a folder or file (by path).
struct DockItem {
	bool isApp;
	BString key;
};


struct Tile {
	BString label;
	BString signature; // app signature, empty for folders and start
	BString path; // folder or file path
	BBitmap* icon;
	bool running;
	bool active;
	bool isStart;
	bool separator;
	int32 itemIndex; // position in the pinned items, -1 for the start tile and unpinned apps
	int32 unread;
	int32 windowToken; // the window this tile stands for, -1 for apps, folders and start
	bool minimized;
	team_id team; // the team of the window, -1 otherwise
};


#endif	// DOCK_TILE_H
