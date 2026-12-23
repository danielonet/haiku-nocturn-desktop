/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "SidebarView.h"

#include <stdio.h>

#include <Font.h>
#include <Message.h>
#include <Window.h>

#include "DepotDefs.h"
#include "DepotDrawing.h"


static const float kSidebarWidth = 196;
static const float kRowHeight = 36;
static const float kRowTop = 12;
static const float kAccentWidth = 3;


SidebarView::SidebarView()
	:
	BView("sidebar", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fSelected(0)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetExplicitMinSize(BSize(kSidebarWidth, B_SIZE_UNSET));
	SetExplicitMaxSize(BSize(kSidebarWidth, B_SIZE_UNLIMITED));
	fRows[0].label = "Featured";
	fRows[1].label = "All packages";
	fRows[2].label = "Installed";
	for (int32 i = 0; i < 3; i++)
		fRows[i].count = -1;
}


void
SidebarView::SetCounts(int32 featured, int32 all, int32 installed)
{
	fRows[0].count = featured;
	fRows[1].count = all;
	fRows[2].count = installed;
	Invalidate();
}


void
SidebarView::SetFooter(const char* text)
{
	fFooter = text;
	Invalidate();
}


void
SidebarView::Select(int32 section)
{
	fSelected = section;
	Invalidate();
}


void
SidebarView::GetPreferredSize(float* width, float* height)
{
	if (width != NULL)
		*width = kSidebarWidth;
	if (height != NULL)
		*height = kRowTop + 3 * kRowHeight;
}


BRect
SidebarView::_RowFrame(int32 index) const
{
	float top = kRowTop + index * kRowHeight;
	return BRect(0, top, Bounds().right, top + kRowHeight - 1);
}


void
SidebarView::Draw(BRect updateRect)
{
	rgb_color background = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	rgb_color dim = tint_color(text, background.Brightness() < 127 ? B_DARKEN_1_TINT
		: B_LIGHTEN_1_TINT);

	SetLowColor(background);
	FillRect(updateRect, B_SOLID_LOW);

	BFont small(be_plain_font);
	small.SetSize(be_plain_font->Size() * 0.9f);
	BFont fixed(be_fixed_font);
	fixed.SetSize(be_plain_font->Size() * 0.85f);
	font_height height;
	be_plain_font->GetHeight(&height);

	for (int32 i = 0; i < 3; i++) {
		BRect row = _RowFrame(i);
		float baseline = row.top + (row.Height() + height.ascent - height.descent) / 2;
		bool selected = i == fSelected;
		if (selected) {
			SetHighColor(Surface(background, 8));
			FillRect(row);
			SetHighColor(accent);
			FillRect(BRect(row.left, row.top, row.left + kAccentWidth - 1, row.bottom));
		}
		SetFont(be_plain_font);
		SetHighColor(selected ? text : dim);
		DrawString(fRows[i].label, BPoint(row.left + 18, baseline));

		if (fRows[i].count >= 0) {
			char count[16];
			snprintf(count, sizeof(count), "%d", static_cast<int>(fRows[i].count));
			SetFont(&fixed);
			SetHighColor(dim);
			DrawString(count, BPoint(row.right - 14 - fixed.StringWidth(count), baseline));
		}
	}

	if (fFooter.Length() > 0) {
		BRect bounds = Bounds();
		SetHighColor(Surface(background, 12));
		StrokeLine(BPoint(bounds.left, bounds.bottom - 34), BPoint(bounds.right,
			bounds.bottom - 34));
		SetFont(&small);
		SetHighColor(dim);
		BString footer = fFooter;
		small.TruncateString(&footer, B_TRUNCATE_END, bounds.Width() - 28);
		DrawString(footer.String(), BPoint(bounds.left + 18, bounds.bottom - 12));
	}
	SetHighColor(Surface(background, 12));
	StrokeLine(BPoint(Bounds().right, updateRect.top), BPoint(Bounds().right, updateRect.bottom));
}


void
SidebarView::MouseDown(BPoint where)
{
	for (int32 i = 0; i < 3; i++) {
		if (!_RowFrame(i).Contains(where))
			continue;
		Select(i);
		BMessage message(kMsgSection);
		message.AddInt32("section", i);
		Window()->PostMessage(&message);
		return;
	}
}
