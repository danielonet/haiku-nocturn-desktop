/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef WALLPAPER_INFO_H
#define WALLPAPER_INFO_H


#include <vector>

#include <Message.h>
#include <String.h>


namespace Nocturne {


// The workspaces that the image at "index" of "count" images covers, as a bit mask: with one
// image all of them; otherwise each image has the workspace of its place, and the last one also
// the ones after it.
int32 WallpaperWorkspaces(int32 index, int32 count);

// The message that Backgrounds keeps in the "be:bgndimginfo" attribute of the Desktop folder:
// for each image its path, workspaces, mode, origin, and whether the text is erased. "stock" is
// Haiku's logo, placed at its origin; the images are ignored then.
void MakeBackgroundInfo(BMessage* info, const std::vector<BString>& images, bool stock);


}	// namespace Nocturne


#endif	// WALLPAPER_INFO_H
