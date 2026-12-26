/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "WallpaperInfo.h"

#include <algorithm>

#include <Path.h>
#include <Point.h>

#include <be_apps/Tracker/Background.h>


namespace Nocturne {


// the workspaces are the bits of a 32 bit mask
static const int32 kWorkspaceLimit = 32;
static const char* const kStockImage
	= "/boot/system/data/artwork/HAIKU logo - white on blue - big.png";


int32
WallpaperWorkspaces(int32 index, int32 count)
{
	if (count == 1)
		return static_cast<int32>(0xffffffff);
	if (index == count - 1)
		return static_cast<int32>(0xffffffffU << index);
	return 1 << index;
}


void
MakeBackgroundInfo(BMessage* info, const std::vector<BString>& images, bool stock)
{
	int32 count = stock ? 1 : std::min(static_cast<int32>(images.size()), kWorkspaceLimit);
	for (int32 i = 0; i < count; i++) {
		BPath imagePath(stock ? kStockImage : images[i].String());
		info->AddString(B_BACKGROUND_IMAGE, imagePath.Path());
		info->AddInt32(B_BACKGROUND_WORKSPACES, WallpaperWorkspaces(i, count));
		info->AddInt32(B_BACKGROUND_MODE,
			stock ? B_BACKGROUND_MODE_USE_ORIGIN : B_BACKGROUND_MODE_SCALED);
		info->AddBool(B_BACKGROUND_ERASE_TEXT, false);
		info->AddPoint(B_BACKGROUND_ORIGIN, stock ? BPoint(258, 519) : BPoint(0, 0));
	}
}


}	// namespace Nocturne
