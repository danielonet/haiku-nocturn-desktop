/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "StatusBarView.h"

#include <Font.h>

#include "FilesDefs.h"
#include "NocturneDrawing.h"

using Nocturne::MixColor;


StatusBarView::StatusBarView()
	:
	BView("status", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE)
{
	SetViewColor(B_TRANSPARENT_COLOR);
	SetExplicitMinSize(BSize(0, kStatusHeight));
	SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, kStatusHeight));
	SetExplicitPreferredSize(BSize(B_SIZE_UNSET, kStatusHeight));
}


void
StatusBarView::SetTexts(const char* left, const char* right)
{
	if (fLeft == left && fRight == right)
		return;
	fLeft = left;
	fRight = right;
	Invalidate();
}


void
StatusBarView::Draw(BRect updateRect)
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	BRect bounds = Bounds();

	SetHighColor(panel);
	FillRect(updateRect);
	SetHighColor(MixColor(panel, text, 18));
	StrokeLine(BPoint(bounds.left, bounds.top), BPoint(bounds.right, bounds.top));

	SetFont(be_plain_font);
	font_height height;
	GetFontHeight(&height);
	float baseline = bounds.top
		+ floorf((bounds.Height() + 1 + height.ascent - height.descent) / 2);
	SetHighColor(MixColor(text, panel, 25));
	DrawString(fLeft.String(), BPoint(bounds.left + 14, baseline));
	DrawString(fRight.String(), BPoint(bounds.right - 14 - StringWidth(fRight.String()),
		baseline));
}
