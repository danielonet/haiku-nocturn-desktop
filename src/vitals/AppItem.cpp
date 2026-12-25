/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "AppItem.h"

#include <ScrollBar.h>
#include <String.h>

#include "NocturneDrawing.h"
#include "NocturneFormat.h"


using namespace Nocturne;


AppItem::AppItem(const InstalledPackage& package)
	:
	BListItem(),
	fPackage(package)
{
}


const InstalledPackage&
AppItem::Package() const
{
	return fPackage;
}


void
AppItem::ColumnEdges(float width, float* version, float* size)
{
	*size = width - 16;
	*version = width - 270;
}


void
AppItem::DrawItem(BView* owner, BRect frame, bool)
{
	rgb_color background = IsSelected() ? ui_color(B_LIST_SELECTED_BACKGROUND_COLOR)
		: ui_color(B_LIST_BACKGROUND_COLOR);
	rgb_color text = IsSelected() ? ui_color(B_LIST_SELECTED_ITEM_TEXT_COLOR)
		: ui_color(B_LIST_ITEM_TEXT_COLOR);
	owner->SetHighColor(background);
	owner->FillRect(frame);
	owner->SetHighColor(text);
	owner->SetFont(be_plain_font);
	font_height height;
	be_plain_font->GetHeight(&height);
	float baseline = frame.top + (frame.Height() + height.ascent - height.descent) / 2;

	float version, size;
	ColumnEdges(frame.Width(), &version, &size);
	BString name = fPackage.name;
	owner->TruncateString(&name, B_TRUNCATE_END, version - 24);
	owner->DrawString(name.String(), BPoint(frame.left + 12, baseline));
	BString shown = fPackage.version;
	owner->TruncateString(&shown, B_TRUNCATE_END, size - 80 - version);
	owner->DrawString(shown.String(), BPoint(version, baseline));
	BString bytes = FormatBytes(static_cast<double>(fPackage.size));
	owner->DrawString(bytes.String(), BPoint(size - owner->StringWidth(bytes.String()), baseline));
}


AppHeader::AppHeader()
	:
	BView("appHeader", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE)
{
	SetViewColor(B_TRANSPARENT_COLOR);
	SetExplicitMinSize(BSize(100, 26));
	SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, 26));
}


void
AppHeader::Draw(BRect)
{
	BRect bounds = Bounds();
	SetHighColor(CardColor());
	FillRect(bounds);
	SetHighColor(tint_color(CardColor(), B_DARKEN_2_TINT));
	StrokeLine(bounds.LeftBottom(), bounds.RightBottom());
	SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
	SetFont(be_bold_font);
	font_height height;
	be_bold_font->GetHeight(&height);
	float baseline = (bounds.Height() + height.ascent - height.descent) / 2;
	// the list has a scroll bar next to it, so the columns are measured without it
	float version, size;
	AppItem::ColumnEdges(bounds.Width() - B_V_SCROLL_BAR_WIDTH, &version, &size);
	DrawString("Application", BPoint(12, baseline));
	DrawString("Version", BPoint(version, baseline));
	DrawString("Size on disk", BPoint(size - StringWidth("Size on disk"), baseline));
}
