/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "UnlockLayout.h"

#include <math.h>

#include <algorithm>


static const float kScreenMargin = 8;
static const float kContentLeft = 48;
static const float kContentRight = 506;


// A rectangle of the design, given by its left, top, width and height, on whole pixels.
static BRect
ScaledRect(float scale, float left, float top, float width, float height)
{
	BRect rect;
	rect.left = roundf(left * scale);
	rect.top = roundf(top * scale);
	rect.right = rect.left + roundf(width * scale) - 1;
	rect.bottom = rect.top + roundf(height * scale) - 1;
	return rect;
}


static BPoint
ScaledPoint(float scale, float x, float y)
{
	return BPoint(roundf(x * scale), roundf(y * scale));
}


float
UnlockScale(float plainFontSize, float screenWidth, float screenHeight)
{
	float scale = plainFontSize / 12;
	scale = std::min(scale, (screenWidth - 2 * kScreenMargin) / kUnlockWidth);
	return std::min(scale, (screenHeight - 2 * kScreenMargin) / kUnlockHeight);
}


UnlockLayout
LayOutUnlockDialog(const UnlockMetrics& metrics)
{
	float scale = metrics.scale;
	UnlockLayout layout;
	layout.window = ScaledRect(scale, 0, 0, kUnlockWidth, kUnlockHeight);
	layout.panel = ScaledRect(scale, 20, 30, 520, 212);

	layout.leaf = ScaledPoint(scale, 2, 6);
	layout.leafSize = roundf(18 * scale);
	layout.tab = ScaledRect(scale, 20, 6, 34, 27);
	layout.tab.right = std::min(layout.tab.right + ceilf(metrics.tabTextWidth + 15 * scale),
		layout.panel.right);
	layout.tabIcon = ScaledRect(scale, 31, 13, 13, 13);
	layout.tabText = ScaledPoint(scale, 52, 25);

	layout.title = ScaledPoint(scale, kContentLeft, 74);
	layout.label = ScaledPoint(scale, kContentLeft, 103);

	// the field takes the width of the panel, so that a long password has room
	layout.field = ScaledRect(scale, kContentLeft, 112, 408, 38);
	layout.eye = ScaledRect(scale, 468, 112, 38, 38);

	layout.capsLockIcon = ScaledRect(scale, kContentLeft, 162, 16, 16);
	layout.capsLockText = ScaledPoint(scale, 70, 175);
	layout.capsLock = ScaledRect(scale, kContentLeft, 158, 300, 26);

	float right = roundf(kContentRight * scale) - 1;
	layout.keymap = ScaledRect(scale, 0, 158, 46, 24);
	layout.keymap.OffsetBy(right - layout.keymap.right, 0);
	layout.keymap.left = std::max(layout.keymap.left - ceilf(metrics.keymapWidth),
		layout.capsLock.right + 1);
	layout.keymapIcon = ScaledRect(scale, 0, 162, 16, 16);
	layout.keymapIcon.OffsetBy(layout.keymap.left + roundf(10 * scale), 0);
	layout.keymapText = ScaledPoint(scale, 0, 175);
	layout.keymapText.x = layout.keymapIcon.right + 1 + roundf(8 * scale);

	layout.unlock = ScaledRect(scale, 389, 192, 117, 38);
	layout.unlock.left = std::min(layout.unlock.left,
		layout.unlock.right + 1 - ceilf(metrics.buttonTextWidth + 56 * scale));

	layout.ownerIcon = ScaledRect(scale, kContentLeft, 203, 14, 14);
	layout.ownerText = ScaledPoint(scale, 68, 215);
	layout.ownerWidth = layout.unlock.left - roundf(14 * scale) - layout.ownerText.x;

	for (int32 i = 0; i < kUnlockPoemLines; i++)
		layout.poem[i] = ScaledPoint(scale, kUnlockWidth / 2, 262 + 14 * i);
	return layout;
}
