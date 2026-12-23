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

#include <Rect.h>

namespace Nocturne {

const float kHeaderBarHeight = 32;
const float kHeaderButtonWidth = 36;
const float kHeaderTitleInset = 12;
const float kHeaderTitleGap = 8;
const float kHeaderStripeGap = 10;
const float kHeaderStripeLeast = 8;
const int32 kHeaderStripeCount = 3;
const float kHeaderStripeSpacing = 3;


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
	float	titleLeft;
	float	titleRight;
};


// Lays the buttons out in a bar: close at the right end, then zoom, then minimize, each as tall
// as the bar's inside and kHeaderButtonWidth wide. The bar's outline takes one pixel at the top,
// the left, the right and the bottom. A button the window does not have gets an invalid
// rectangle, and the others move up to its place. The title runs from the left inset to the gap
// before the leftmost button.
inline HeaderLayout
MakeHeaderLayout(BRect bar, float scale, bool closable, bool zoomable, bool minimizable)
{
	HeaderLayout layout;
	float width = floorf(kHeaderButtonWidth * scale);
	float top = bar.top + 1;
	float bottom = bar.bottom - 1;
	float right = bar.right - 1;

	BRect* rects[3] = {&layout.close, &layout.zoom, &layout.minimize};
	bool wanted[3] = {closable, zoomable, minimizable};
	for (int32 i = 0; i < 3; i++) {
		if (wanted[i]) {
			rects[i]->Set(right - width + 1, top, right, bottom);
			right -= width;
		} else
			rects[i]->Set(right, top, right - 1, top - 1);
	}

	layout.titleLeft = bar.left + 1 + floorf(kHeaderTitleInset * scale);
	layout.titleRight = right - floorf(kHeaderTitleGap * scale);
	return layout;
}


struct HeaderTitle {
	float	left;
	float	stripeLeftStart;
	float	stripeLeftEnd;
	float	stripeRightStart;
	float	stripeRightEnd;
};


// Where the title goes: in the middle of the bar, or as near to it as the buttons and the left
// inset allow. A stripe fills the room on each side of it, from the inset or the buttons to a gap
// before the text. A stripe shorter than kHeaderStripeLeast is left out, and its end is then before
// its start.
inline HeaderTitle
MakeHeaderTitle(BRect bar, const HeaderLayout& layout, float textWidth, float scale)
{
	HeaderTitle title;
	float room = layout.titleRight - layout.titleLeft;
	if (textWidth > room)
		textWidth = room;

	title.left = floorf((bar.left + bar.right + 1 - textWidth) / 2);
	if (title.left + textWidth > layout.titleRight)
		title.left = layout.titleRight - textWidth;
	if (title.left < layout.titleLeft)
		title.left = layout.titleLeft;

	float gap = floorf(kHeaderStripeGap * scale);
	title.stripeLeftStart = layout.titleLeft;
	title.stripeLeftEnd = title.left - gap - 1;
	title.stripeRightStart = title.left + textWidth + gap;
	title.stripeRightEnd = layout.titleRight - 1;
	if (title.stripeLeftEnd - title.stripeLeftStart + 1 < kHeaderStripeLeast * scale)
		title.stripeLeftEnd = title.stripeLeftStart - 1;
	if (title.stripeRightEnd - title.stripeRightStart + 1 < kHeaderStripeLeast * scale)
		title.stripeRightEnd = title.stripeRightStart - 1;
	return title;
}


// The least width of a window with a header: the three buttons, the title's insets and room for a
// few letters of the title.
inline float
HeaderMinimumWidth(float scale)
{
	return floorf((3 * kHeaderButtonWidth + kHeaderTitleInset + kHeaderTitleGap + 40) * scale);
}

}	// namespace Nocturne


#endif	// NOCTURNE_HEADER_H
