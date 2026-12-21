/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "GroupItem.h"

#include <GraphicsDefs.h>
#include <InterfaceDefs.h>
#include <ListItem.h>
#include <String.h>
#include <View.h>

#include "NocturneDrawing.h"


using namespace Nocturne;


GroupItem::GroupItem(GroupKind kind, const BString& name, const BString& detail)
	:
	BListItem(),
	fKind(kind),
	fName(name),
	fDetail(detail)
{
}


GroupKind
GroupItem::Kind() const
{
	return fKind;
}


const BString&
GroupItem::Name() const
{
	return fName;
}


void
GroupItem::DrawItem(BView* owner, BRect frame, bool complete)
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	if (IsSelected())
		owner->SetLowColor(MixColor(panel, text, 10));
	else
		owner->SetLowColor(panel);
	owner->FillRect(frame, B_SOLID_LOW);

	font_height height;
	owner->GetFontHeight(&height);
	float baseline = frame.top + (frame.Height() - (height.ascent + height.descent)) / 2
		+ height.ascent;

	BString detail(fDetail);
	owner->TruncateString(&detail, B_TRUNCATE_END, 240);
	float detailLeft = frame.right - 12 - owner->StringWidth(detail);
	BString name(fName);
	owner->TruncateString(&name, B_TRUNCATE_END, detailLeft - (frame.left + 16) - 8);
	owner->SetHighColor(text);
	owner->DrawString(name, BPoint(frame.left + 16, baseline));
	owner->SetHighColor(MixColor(text, panel, 40));
	owner->DrawString(detail, BPoint(detailLeft, baseline));
}


void
GroupItem::Update(BView* owner, const BFont* font)
{
	BListItem::Update(owner, font);
	SetHeight(30);
}
