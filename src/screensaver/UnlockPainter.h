/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef UNLOCK_PAINTER_H
#define UNLOCK_PAINTER_H


// Draws the unlock dialog: the frosted panel with its tab, the texts and the small icons. All of
// it goes into one bitmap that becomes the background of the window. Views of our own are not an
// option, see UnlockDialog.h.

#include <Bitmap.h>
#include <Font.h>
#include <GraphicsDefs.h>
#include <Rect.h>
#include <String.h>

#include "UnlockLayout.h"


// The words on the dialog. An empty key map or owner message is left out, and so is the poem
// when it is turned off.
struct UnlockTexts {
	BString title;
	BString label;
	BString button;
	BString keymap;
	BString owner;
	bool poem;
};


BFont UnlockFont(float size, bool bold = false);

// The part of the photo behind the dialog, given by its frame on the screen, with the frosted
// panel on it. Black where there is no photo; the photo may be NULL.
BBitmap* MakeUnlockGlass(const BBitmap* photo, BRect frame, const UnlockLayout& layout);

// The glass with the tab, the texts and the icons.
BBitmap* MakeUnlockBackdrop(const BBitmap* glass, const UnlockLayout& layout,
	const UnlockTexts& texts, float scale, bool capsLock);

// The contents of the two buttons, for a button filled with the color "base".
BBitmap* MakeEyeIcon(float scale, rgb_color base, rgb_color color);
BBitmap* MakeUnlockLabel(const char* text, float scale, rgb_color base, rgb_color color);

// The average color of a bitmap along the edge of an area, which is where a control's rounded
// corners meet its background.
rgb_color EdgeColor(const BBitmap* bitmap, BRect area);


#endif	// UNLOCK_PAINTER_H
