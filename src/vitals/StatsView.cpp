/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "StatsView.h"

#include <algorithm>

#include <String.h>
#include <View.h>

#include "VitalsDefs.h"
#include "VitalsDrawing.h"
#include "VitalsFormat.h"


StatsView::StatsView(const char* name)
	:
	BView(name, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE)
{
	SetViewColor(B_TRANSPARENT_COLOR);
	SetExplicitMinSize(BSize(120, 70));
}


void
StatsView::Clear()
{
	fLabels.clear();
	fValues.clear();
}


void
StatsView::Add(const char* label, const BString& value)
{
	fLabels.push_back(BString(label));
	fValues.push_back(value);
}


void
StatsView::Draw(BRect)
{
	SetHighColor(ui_color(B_PANEL_BACKGROUND_COLOR));
	FillRect(Bounds());
	font_height height;
	be_plain_font->GetHeight(&height);
	float lineHeight = height.ascent + height.descent + 8;
	float columnWidth = Bounds().Width() / 2;
	int32 perColumn = std::max<int32>(1, static_cast<int32>(Bounds().Height() / lineHeight));
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color dim = tint_color(text, text.IsLight() ? B_DARKEN_2_TINT : B_LIGHTEN_2_TINT);
	for (size_t i = 0; i < fLabels.size(); i++) {
		float x = (i / perColumn) * columnWidth + 4;
		float y = (i % perColumn) * lineHeight + height.ascent + 4;
		SetHighColor(dim);
		DrawString(fLabels[i].String(), BPoint(x, y));
		SetHighColor(text);
		DrawString(fValues[i].String(), BPoint(x + 130, y));
	}
}
