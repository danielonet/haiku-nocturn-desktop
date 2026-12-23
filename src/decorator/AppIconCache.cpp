/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "AppIconCache.h"

#include <new>
#include <string.h>

#include <Autolock.h>
#include <Bitmap.h>
#include <IconUtils.h>
#include <Locker.h>
#include <Node.h>
#include <String.h>

#include "ServerBitmap.h"


namespace {

struct IconEntry {
	BString			path;
	int32			size;
	UtilityBitmap*	bitmap;
	IconEntry*		next;
};


BLocker sLock("app icon cache");
IconEntry* sEntries = NULL;


// The file the team's application image was loaded from.
bool
AppPathForTeam(team_id team, BString& path)
{
	int32 cookie = 0;
	image_info info;
	for (;;) {
		if (get_next_image_info(team, &cookie, &info) != B_OK)
			return false;
		if (info.type == B_APP_IMAGE)
			break;
	}
	path = info.name;
	return true;
}


UtilityBitmap*
ReadIcon(const char* path, int32 size)
{
	BNode node(path);
	if (node.InitCheck() != B_OK)
		return NULL;

	// no server link: app_server cannot open a connection to itself
	BBitmap source(BRect(0, 0, size - 1, size - 1), B_BITMAP_NO_SERVER_LINK, B_RGBA32);
	if (source.InitCheck() != B_OK)
		return NULL;

	if (BIconUtils::GetIcon(&node, "BEOS:ICON", "BEOS:M:STD_ICON", "BEOS:L:STD_ICON",
			B_MINI_ICON, &source) != B_OK)
		return NULL;

	UtilityBitmap* bitmap = new(std::nothrow) UtilityBitmap(BRect(0, 0, size - 1, size - 1),
		B_RGBA32, 0);
	if (bitmap == NULL)
		return NULL;

	int32 rowBytes = size * 4;
	for (int32 row = 0; row < size; row++) {
		memcpy(static_cast<uint8*>(bitmap->Bits()) + row * bitmap->BytesPerRow(),
			static_cast<uint8*>(source.Bits()) + row * source.BytesPerRow(), rowBytes);
	}
	return bitmap;
}

}	// namespace


ServerBitmap*
AppIconCache::IconForTeam(team_id team, int32 size)
{
	BString path;
	if (!AppPathForTeam(team, path))
		return NULL;

	BAutolock locker(sLock);
	for (IconEntry* entry = sEntries; entry != NULL; entry = entry->next) {
		if (entry->size == size && entry->path == path)
			return entry->bitmap;
	}

	IconEntry* entry = new(std::nothrow) IconEntry;
	if (entry == NULL)
		return NULL;
	entry->path = path;
	entry->size = size;
	entry->bitmap = ReadIcon(path.String(), size);
	entry->next = sEntries;
	sEntries = entry;
	return entry->bitmap;
}
