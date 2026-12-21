/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "PageItem.h"

#include <Font.h>
#include <GraphicsDefs.h>
#include <InterfaceDefs.h>
#include <SupportDefs.h>
#include <View.h>

#include "SettingsDrawing.h"


PageItem::PageItem(const char* name, int32 page)
	:
	BStringItem(name),
	fPage(page)
{
}


void
PageItem::Update(BView* owner, const BFont* font)
{
	BStringItem::Update(owner, font);
	SetHeight(34);
}


void
PageItem::DrawItem(BView* owner, BRect frame, bool complete)
{
	rgb_color background = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	owner->SetLowColor(background);
	owner->FillRect(frame, B_SOLID_LOW);
	owner->SetDrawingMode(B_OP_ALPHA);
	owner->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	if (IsSelected()) {
		rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
		owner->SetHighColor(accent);
		owner->FillRoundRect(frame.InsetByCopy(6, 2), 5, 5);
		text = accent.Brightness() > 127 ? make_color(30, 24, 10) : make_color(255, 255, 255);
	}

	BRect box(frame.left + 18, 0, frame.left + 34, 0);
	box.top = frame.top + (frame.Height() - 16) / 2;
	box.bottom = box.top + 16;
	DrawPageGlyph(owner, fPage, box, text);

	font_height height;
	owner->GetFontHeight(&height);
	owner->SetHighColor(text);
	owner->DrawString(Text(), BPoint(frame.left + 46,
		frame.top + (frame.Height() + height.ascent - height.descent) / 2));
	owner->SetDrawingMode(B_OP_COPY);
}
