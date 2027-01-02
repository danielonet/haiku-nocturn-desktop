/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_HEADER_H
#define NOCTURNE_HEADER_H


// The numbers of the window header, the bar that runs across the whole top of a window, as an
// alternative to the tab. They live here, away from the decorator, so a test can check them: the
// decorator is an add-on of app_server and cannot be run on its own.

#include <math.h>
#include <string.h>

#include <algorithm>

#include <Rect.h>

namespace Nocturne {

const float kHeaderBarHeight = 32;
const float kHeaderButtonWidth = 36;
const float kHeaderButtonInset = 2;
const float kHeaderIconInset = 10;
const float kHeaderIconSize = 16;
const float kHeaderIconGap = 8;
const float kHeaderTitleGap = 8;
const float kResizeGripLeg = 14;
const float kResizeGripInset = 2;
const float kResizeGripLong = 9;
const float kResizeGripShort = 5;


// True when the "header" value of the appearance settings asks for the bar. Anything else,
// including no value, is the tab.
inline bool
IsHeaderBar(const char* value)
{
	return value != NULL && strcmp(value, "bar") == 0;
}


// The size factor of the window decorations: the font size over 12, and never smaller than one,
// as Haiku's own decorator scales its borders.
inline float
HeaderScale(float fontSize)
{
	return fontSize / 12.0f > 1.0f ? fontSize / 12.0f : 1.0f;
}


struct HeaderLayout {
	BRect	close;
	BRect	zoom;
	BRect	minimize;
	float	iconLeft;
	float	iconSize;
	float	titleLeft;
	float	titleRight;
};


// Lays the buttons out in a bar: close at the right end, then zoom, then minimize, each as tall
// as the bar's inside and kHeaderButtonWidth wide. The bar's outline takes one pixel at the top,
// the left, the right and the bottom, and a pixel of the bar's color keeps the buttons off it.
// A button the window does not have gets an invalid rectangle, and the others move up to its
// place. The title runs from the left inset to the gap before the leftmost button. The app's
// icon is at the left, the title follows it.
inline HeaderLayout
MakeHeaderLayout(BRect bar, float scale, bool closable, bool zoomable, bool minimizable)
{
	HeaderLayout layout;
	float width = floorf(kHeaderButtonWidth * scale);
	float top = bar.top + kHeaderButtonInset;
	float bottom = bar.bottom - kHeaderButtonInset;
	float right = bar.right - kHeaderButtonInset;

	BRect* rects[3] = {&layout.close, &layout.zoom, &layout.minimize};
	bool wanted[3] = {closable, zoomable, minimizable};
	for (int32 i = 0; i < 3; i++) {
		if (wanted[i]) {
			rects[i]->Set(right - width + 1, top, right, bottom);
			right -= width;
		} else
			rects[i]->Set(right, top, right - 1, top - 1);
	}

	layout.iconLeft = bar.left + 1 + floorf(kHeaderIconInset * scale);
	layout.iconSize = floorf(kHeaderIconSize * scale);
	layout.titleLeft = layout.iconLeft + layout.iconSize + floorf(kHeaderIconGap * scale);
	layout.titleRight = right - floorf(kHeaderTitleGap * scale);
	return layout;
}


// The legs of the right triangle in a window's bottom right corner that starts a resize, with the
// right angle at the corner of the border. In the window's content it leaves a triangle with legs
// of kResizeGripLeg, which has room for the lines of the handle.
inline float
ResizeTriangleLeg(float scale, float borderWidth)
{
	return floorf(kResizeGripLeg * scale) + 2 * borderWidth;
}


// The two diagonal lines of the resize handle, from their lower left to their upper right end.
struct ResizeGrip {
	BPoint	longStart;
	BPoint	longEnd;
	BPoint	shortStart;
	BPoint	shortEnd;
	int32	thickness;
};


// Lays the lines out in the corner of the content, whose last pixel is given.
inline ResizeGrip
MakeResizeGrip(BPoint corner, float scale)
{
	float inset = floorf(kResizeGripInset * scale);
	float longReach = inset + floorf(kResizeGripLong * scale);
	float shortReach = inset + floorf(kResizeGripShort * scale);

	ResizeGrip grip;
	grip.longStart.Set(corner.x - longReach, corner.y - inset);
	grip.longEnd.Set(corner.x - inset, corner.y - longReach);
	grip.shortStart.Set(corner.x - shortReach, corner.y - inset);
	grip.shortEnd.Set(corner.x - inset, corner.y - shortReach);
	grip.thickness = std::max(static_cast<int32>(1), static_cast<int32>(scale));
	return grip;
}


// The least width of a window with a header: the three buttons, the icon with its insets and room
// for a few letters of the title.
inline float
HeaderMinimumWidth(float scale)
{
	return floorf((3 * kHeaderButtonWidth + kHeaderIconInset + kHeaderIconSize + kHeaderIconGap
		+ kHeaderTitleGap + 40) * scale);
}

}	// namespace Nocturne


#endif	// NOCTURNE_HEADER_H
