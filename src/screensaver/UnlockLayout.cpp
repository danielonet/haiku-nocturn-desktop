/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "UnlockLayout.h"

#include <math.h>

#include <algorithm>


static const float kScreenMargin = 8;
static const float kContentLeft = 82;
static const float kContentRight = 622;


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
	layout.panel = ScaledRect(scale, 46, 40, 612, 272);

	layout.leaf = ScaledPoint(scale, 10, 11);
	layout.leafSize = roundf(28 * scale);
	layout.tab = ScaledRect(scale, 46, 18, 34, 28);
	layout.tab.right = std::min(layout.tab.right + ceilf(metrics.tabTextWidth + 15 * scale),
		layout.panel.right);
	layout.tabIcon = ScaledRect(scale, 57, 24, 15, 15);
	layout.tabText = ScaledPoint(scale, 80, 37);

	layout.title = ScaledPoint(scale, kContentLeft, 95);
	layout.label = ScaledPoint(scale, kContentLeft, 154);

	// a long translation of the label pushes the field, which keeps a usable width
	layout.field = ScaledRect(scale, 231, 127, 222, 42);
	layout.field.left = std::max(layout.field.left,
		std::min(layout.label.x + ceilf(metrics.labelWidth + 11 * scale),
			layout.field.right - roundf(140 * scale)));
	layout.eye = ScaledRect(scale, 466, 127, 42, 42);

	layout.capsLockIcon = ScaledRect(scale, kContentLeft, 186, 18, 18);
	layout.capsLockText = ScaledPoint(scale, 110, 200);
	layout.capsLock = ScaledRect(scale, kContentLeft, 180, 300, 32);

	float right = roundf(kContentRight * scale) - 1;
	layout.keymap = ScaledRect(scale, 0, 182, 46, 27);
	layout.keymap.OffsetBy(right - layout.keymap.right, 0);
	layout.keymap.left = std::max(layout.keymap.left - ceilf(metrics.keymapWidth),
		layout.capsLock.right + 1);
	layout.keymapIcon = ScaledRect(scale, 0, 186, 18, 18);
	layout.keymapIcon.OffsetBy(layout.keymap.left + roundf(10 * scale), 0);
	layout.keymapText = ScaledPoint(scale, 0, 200);
	layout.keymapText.x = layout.keymapIcon.right + 1 + roundf(8 * scale);

	layout.unlock = ScaledRect(scale, 505, 235, 117, 42);
	layout.unlock.left = std::min(layout.unlock.left,
		layout.unlock.right + 1 - ceilf(metrics.buttonTextWidth + 60 * scale));

	layout.ownerIcon = ScaledRect(scale, kContentLeft, 248, 16, 16);
	layout.ownerText = ScaledPoint(scale, 105, 261);
	layout.ownerWidth = layout.unlock.left - roundf(14 * scale) - layout.ownerText.x;

	for (int32 i = 0; i < kUnlockPoemLines; i++)
		layout.poem[i] = ScaledPoint(scale, kUnlockWidth / 2, 334 + 17 * i);
	return layout;
}
