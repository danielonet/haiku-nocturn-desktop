/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "GraphView.h"

#include <algorithm>

#include <String.h>
#include <View.h>

#include "NocturneDrawing.h"
#include "VitalsDefs.h"
#include "VitalsDrawing.h"
#include "VitalsFormat.h"


using namespace Nocturne;


GraphView::GraphView(const char* name, rgb_color color, const History* primary,
	const History* secondary, float fixedMaximum)
	:
	BView(name, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fColor(color),
	fPrimary(primary),
	fSecondary(secondary),
	fMaximum(fixedMaximum)
{
	SetViewColor(B_TRANSPARENT_COLOR);
	SetExplicitMinSize(BSize(120, 90));
}


void
GraphView::SetCaption(const BString& caption)
{
	fCaption = caption;
}


void
GraphView::SetSecondaryColor(rgb_color color)
{
	fSecondaryColor = color;
}


void
GraphView::Draw(BRect)
{
	BRect bounds = Bounds();
	SetHighColor(ui_color(B_PANEL_BACKGROUND_COLOR));
	FillRect(bounds);
	BRect card = bounds.InsetByCopy(1, 1);
	SetHighColor(CardColor());
	FillRoundRect(card, 8, 8);
	SetHighColor(tint_color(CardColor(), B_DARKEN_2_TINT));
	StrokeRoundRect(card, 8, 8);

	BRect plot = card.InsetByCopy(10, 10);
	plot.top += 18;
	SetHighColor(tint_color(CardColor(), B_DARKEN_1_TINT));
	for (int32 i = 1; i < 4; i++) {
		float y = plot.top + plot.Height() * i / 4;
		StrokeLine(BPoint(plot.left, y), BPoint(plot.right, y));
	}
	float maximum = fMaximum;
	if (maximum <= 0) {
		maximum = fPrimary->Maximum();
		if (fSecondary != NULL)
			maximum = std::max(maximum, fSecondary->Maximum());
		maximum = std::max(maximum * 1.2f, 4096.0f);
	}
	DrawSeries(this, plot, *fPrimary, fColor, maximum);
	if (fSecondary != NULL)
		DrawSeries(this, plot, *fSecondary, fSecondaryColor, maximum);

	SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
	SetFont(be_plain_font);
	font_height height;
	be_plain_font->GetHeight(&height);
	DrawString(fCaption.String(), BPoint(card.left + 10, card.top + 8 + height.ascent));
}
