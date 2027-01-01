/*
 * Copyright 2027, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_TAB_H
#define NOCTURNE_TAB_H


// The numbers of the window tab: a tab with the app's icon and the title at the top left of the
// window, and the three buttons as small boxes of their own at the top right, with the desktop
// between them. They live here, away from the decorator, so a test can check them: the decorator
// is an add-on of app_server and cannot be run on its own.

#include <math.h>

#include <algorithm>

#include <Rect.h>

namespace Nocturne {

const float kTabIconInset = 8;
const float kTabIconSize = 16;
const float kTabIconGap = 7;
const float kTabTitleInset = 12;
const float kTabButtonWidth = 24;
const float kTabButtonHeight = 18;
const float kTabButtonGap = 4;
const float kTabButtonInset = 2;
const float kTabButtonsDistance = 10;


struct TabButtons {
	BRect	close;
	BRect	zoom;
	BRect	minimize;
	float	left;
		// where the leftmost box starts, or one pixel past the window without any box
};


// Lays the boxes out above a window whose borders run from left to right (the last pixel), in the
// rows of its tab: close at the right end, then zoom, then minimize. A box is never as tall as the
// tab, so the desktop shows above and under it. A button the window does not have gets an invalid
// rectangle, and the others move up to its place.
inline TabButtons
MakeTabButtons(float left, float right, float tabTop, float tabBottom, float scale, bool closable,
	bool zoomable, bool minimizable)
{
	TabButtons buttons;
	float width = floorf(kTabButtonWidth * scale);
	float room = tabBottom - tabTop - 2;
	float height = std::min(floorf(kTabButtonHeight * scale), room);
	float top = tabTop + floorf((tabBottom - tabTop - height) / 2);
	float edge = right - floorf(kTabButtonInset * scale) + 1;
	buttons.left = right + 1;

	BRect* rects[3] = {&buttons.close, &buttons.zoom, &buttons.minimize};
	bool wanted[3] = {closable, zoomable, minimizable};
	for (int32 i = 0; i < 3; i++) {
		if (!wanted[i]) {
			rects[i]->Set(left, tabTop, left - 1, tabTop - 1);
			continue;
		}
		rects[i]->Set(edge - width, top, edge - 1, top + height - 1);
		buttons.left = edge - width;
		edge -= width + floorf(kTabButtonGap * scale);
	}
	return buttons;
}


// The width the tabs of a window share, as BRect::Width() counts it: from the window's left edge to
// the gap before the boxes.
inline float
TabRoom(float left, float right, float buttonsLeft, float scale)
{
	if (buttonsLeft > right)
		return right - left;
	return std::max(0.0f, buttonsLeft - 1 - floorf(kTabButtonsDistance * scale) - left);
}


inline float
TabTitleLeft(float tabLeft, float scale)
{
	return tabLeft + floorf(kTabIconInset * scale) + floorf(kTabIconSize * scale)
		+ floorf(kTabIconGap * scale);
}


inline float
TabTitleRight(float tabRight, float scale)
{
	return tabRight - floorf(kTabTitleInset * scale);
}


// The width of a tab that shows its whole title.
inline float
WantedTabWidth(float titleWidth, float scale)
{
	return TabTitleLeft(0, scale) + ceilf(titleWidth) + floorf(kTabTitleInset * scale);
}


// The least width of a tab: the icon with the same inset on both sides.
inline float
LeastTabWidth(float scale)
{
	return 2 * floorf(kTabIconInset * scale) + floorf(kTabIconSize * scale);
}


// Makes tabs that are wider than their room together fit in it. The widest ones give way first, so
// a short title stays whole next to a long one. Whole pixels, and never under the least width.
inline void
FitTabWidths(float* widths, int32 count, float room, float least)
{
	float limit = room;
	float left = room;
	int32 wide = count;
	// Each round takes out the tabs that are under an even share. What they leave is shared by
	// the others, so the share can only grow, and it settles within as many rounds as tabs.
	for (int32 round = 0; round < count && wide > 0; round++) {
		limit = floorf(left / wide);
		float narrowWidth = 0;
		int32 wider = 0;
		for (int32 i = 0; i < count; i++) {
			if (widths[i] > limit)
				wider++;
			else
				narrowWidth += widths[i];
		}
		if (wider == wide)
			break;
		wide = wider;
		left = room - narrowWidth;
	}

	if (wide == 0)
		return;
	for (int32 i = 0; i < count; i++) {
		if (widths[i] > limit)
			widths[i] = std::max(limit, least);
	}
}

}	// namespace Nocturne


#endif	// NOCTURNE_TAB_H
