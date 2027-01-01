/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef APP_ICON_CACHE_H
#define APP_ICON_CACHE_H


#include <OS.h>
#include <SupportDefs.h>


class ServerBitmap;


// The icons of the apps, for the tab or header bar of their windows. The decorator runs inside
// app_server, which must not ask the registrar or the mime database anything, so the icon is read straight from the
// attributes of the app's file. An icon is read once and kept for the life of app_server.
class AppIconCache {
public:
	// The icon of the app the team runs, size pixels square, or NULL when the app has none. The
	// bitmap belongs to the cache.
	static	ServerBitmap*		IconForTeam(team_id team, int32 size);
};


#endif	// APP_ICON_CACHE_H
