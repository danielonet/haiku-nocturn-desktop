/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "SidebarItem.h"

#include <algorithm>

#include <Font.h>
#include <ListItem.h>
#include <String.h>
#include <View.h>

#include "VitalsDefs.h"
#include "VitalsDrawing.h"
#include "VitalsFormat.h"


SidebarItem::SidebarItem(const char* title, rgb_color color, const History* history, float maximum)
	:
	BListItem(),
	fTitle(title),
	fColor(color),
	fHistory(history),
	fMaximum(maximum)
{
}


void
SidebarItem::SetValue(const BString& value)
{
	fValue = value;
}


void
SidebarItem::Update(BView* owner, const BFont* font)
{
	BListItem::Update(owner, font);
	SetHeight(fHistory != NULL ? 66 : 34);
}


void
SidebarItem::DrawItem(BView* owner, BRect frame, bool)
{
	rgb_color background = IsSelected() ? ui_color(B_LIST_SELECTED_BACKGROUND_COLOR)
		: ui_color(B_LIST_BACKGROUND_COLOR);
	rgb_color text = IsSelected() ? ui_color(B_LIST_SELECTED_ITEM_TEXT_COLOR)
		: ui_color(B_LIST_ITEM_TEXT_COLOR);
	owner->SetHighColor(background);
	owner->FillRect(frame);
	font_height height;
	be_plain_font->GetHeight(&height);
	owner->SetHighColor(text);
	owner->SetFont(be_bold_font);
	owner->DrawString(fTitle.String(), BPoint(frame.left + 12, frame.top + 6 + height.ascent));
	owner->SetFont(be_plain_font);
	if (fValue.Length() > 0) {
		owner->DrawString(fValue.String(), BPoint(frame.right - 12
			- owner->StringWidth(fValue.String()), frame.top + 6 + height.ascent));
	}
	if (fHistory != NULL) {
		BRect graph(frame.left + 12, frame.top + 28, frame.right - 12, frame.bottom - 8);
		owner->SetHighColor(tint_color(background, B_DARKEN_1_TINT));
		owner->FillRoundRect(graph, 4, 4);
		float maximum = fMaximum;
		if (maximum <= 0)
			maximum = std::max(fHistory->Maximum() * 1.2f, 4096.0f);
		owner->ClipToRect(graph);
		DrawSeries(owner, graph, *fHistory, fColor, maximum);
		owner->ConstrainClippingRegion(NULL);
	}
}
