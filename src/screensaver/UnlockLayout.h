/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef UNLOCK_LAYOUT_H
#define UNLOCK_LAYOUT_H


// Where every part of the unlock dialog goes, from design/screens/screensaver-unlock.html. No
// drawing and no windows here, so it can be tested.

#include <Point.h>
#include <Rect.h>
#include <SupportDefs.h>


// The sizes of the design, for a plain font of 12 points.
static const float kUnlockWidth = 704;
static const float kUnlockHeight = 384;
static const float kUnlockLabelSize = 18;
static const float kUnlockFieldSize = 26;
static const float kUnlockTitleSize = 19;
static const float kUnlockTabSize = 15;
static const float kUnlockSmallSize = 14.5f;
static const float kUnlockButtonSize = 17;
static const float kUnlockPoemSize = 13;

static const int32 kUnlockPoemLines = 3;


// What the layout depends on: the scale and the widths of the texts at that scale. A width of
// zero for the key map leaves its box out.
struct UnlockMetrics {
	float scale;
	float tabTextWidth;
	float labelWidth;
	float keymapWidth;
	float buttonTextWidth;
};


// All in the coordinates of the window. Texts are given by the start of their baseline, the
// lines of the poem by the middle of it.
struct UnlockLayout {
	BRect window;
	BRect panel;

	BPoint leaf;
	float leafSize;
	BRect tab;
	BRect tabIcon;
	BPoint tabText;

	BPoint title;
	BPoint label;
	BRect field;
	BRect eye;

	BRect capsLockIcon;
	BPoint capsLockText;
	BRect capsLock;
		// the whole line, to redraw it

	BRect keymap;
	BRect keymapIcon;
	BPoint keymapText;

	BRect ownerIcon;
	BPoint ownerText;
	float ownerWidth;

	BRect unlock;
	BPoint poem[kUnlockPoemLines];
};


// 1 for a plain font of 12 points, and less when the dialog would not fit the screen.
float UnlockScale(float plainFontSize, float screenWidth, float screenHeight);

UnlockLayout LayOutUnlockDialog(const UnlockMetrics& metrics);


#endif	// UNLOCK_LAYOUT_H
