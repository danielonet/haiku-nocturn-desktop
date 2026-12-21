/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef DOCK_ICONS_H
#define DOCK_ICONS_H


#include <Bitmap.h>
#include <GraphicsDefs.h>
#include <String.h>
#include <SupportDefs.h>
#include <View.h>


// The Downloads folder as in the design: an open folder with papers, a blue box in front and a
// green arrow pointing down. Drawn here because Haiku has no special icon for it. The gradients
// of the design icon are flat colors here.
BBitmap* DownloadsIcon(int32 size);

BString BrowserSignature();

// Raises the color and the light of every pixel in place, keeping each pixel's own transparency.
// Only the icon under the mouse is treated, see LitCopy().
void BoostBitmap(BBitmap* bitmap, float saturation, float brightness);

// A brighter copy of an icon, for the one under the mouse.
BBitmap* LitCopy(const BBitmap* icon);

BBitmap* IconForRef(const entry_ref& ref, int32 size);

// The icon of a folder window: Tracker's own icon is a dog, and the window is a folder.
BBitmap* FolderIcon(int32 size);

void DrawLeaf(BView* view, BPoint at, float size, rgb_color color);


#endif	// DOCK_ICONS_H
