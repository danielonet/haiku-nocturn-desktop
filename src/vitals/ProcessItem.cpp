/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "ProcessItem.h"

#include <ListItem.h>
#include <String.h>
#include <View.h>

#include "NocturneFormat.h"
#include "VitalsDrawing.h"
#include "VitalsFormat.h"


using namespace Nocturne;


ProcessItem::ProcessItem(team_id team)
	:
	BListItem()
{
	fRow.team = team;
	fRow.cpu = 0;
	fRow.memory = 0;
	fRow.threads = 0;
	fRow.lastTime = 0;
	fRow.seen = true;
}


ProcessRow&
ProcessItem::Row()
{
	return fRow;
}


void
ProcessItem::ColumnEdges(float width, float edges[4])
{
	edges[3] = width - 16;	// threads
	edges[2] = width - 90;	// memory
	edges[1] = width - 170;	// cpu
	edges[0] = width - 240;	// id
}


void
ProcessItem::DrawItem(BView* owner, BRect frame, bool)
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

	float edges[4];
	ColumnEdges(frame.Width(), edges);
	BString name = fRow.name;
	owner->TruncateString(&name, B_TRUNCATE_END, edges[0] - 60);
	owner->DrawString(name.String(), BPoint(frame.left + 12, baseline));
	_Right(owner, BString() << fRow.team, edges[0], baseline);
	_Right(owner, FormatPercent(fRow.cpu), edges[1], baseline);
	_Right(owner, FormatBytes(fRow.memory), edges[2], baseline);
	_Right(owner, BString() << fRow.threads, edges[3], baseline);
}


void
ProcessItem::_Right(BView* owner, const BString& text, float edge, float baseline)
{
	owner->DrawString(text.String(), BPoint(edge - owner->StringWidth(text.String()), baseline));
}


int
CompareProcesses(const void* first, const void* second)
{
	return CompareProcessRows((*static_cast<ProcessItem* const*>(first))->Row(),
		(*static_cast<ProcessItem* const*>(second))->Row(), gProcessSortColumn,
		gProcessSortDescending);
}
