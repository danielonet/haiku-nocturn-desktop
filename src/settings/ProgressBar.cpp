/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "ProgressBar.h"

#include <algorithm>

#include <GraphicsDefs.h>
#include <InterfaceDefs.h>
#include <View.h>


ProgressBar::ProgressBar()
	:
	BView("progress", B_WILL_DRAW),
	fPercent(0)
{
	SetViewColor(B_TRANSPARENT_COLOR);
	SetExplicitMinSize(BSize(B_SIZE_UNSET, 10));
	SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, 10));
	SetExplicitPreferredSize(BSize(B_SIZE_UNSET, 10));
}


void
ProgressBar::SetTo(float percent)
{
	fPercent = std::max(0.0f, std::min(100.0f, percent));
	Invalidate();
}


void
ProgressBar::Draw(BRect updateRect)
{
	rgb_color background = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	SetDrawingMode(B_OP_COPY);
	SetLowColor(background);
	FillRect(Bounds(), B_SOLID_LOW);
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);

	// the bar of the design: a dark rounded track with an amber fill
	BRect track = Bounds();
	SetHighColor(text.red, text.green, text.blue, 14);
	FillRoundRect(track, 4, 4);
	if (fPercent > 0) {
		BRect fill = track;
		fill.right = fill.left + std::max(track.Height(), floorf(track.Width() * fPercent / 100));
		SetHighUIColor(B_CONTROL_HIGHLIGHT_COLOR);
		FillRoundRect(fill, 4, 4);
	}
	SetHighColor(mix_color(background, text, 70));
	StrokeRoundRect(track.InsetByCopy(0.5f, 0.5f), 4, 4);
}
