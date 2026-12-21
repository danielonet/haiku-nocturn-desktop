/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "ProcessHeader.h"

#include <ScrollBar.h>
#include <View.h>
#include <Window.h>

#include "NocturneDrawing.h"
#include "ProcessItem.h"
#include "VitalsDefs.h"
#include "VitalsDrawing.h"


using namespace Nocturne;


ProcessHeader::ProcessHeader()
	:
	BView("header", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE)
{
	SetViewColor(B_TRANSPARENT_COLOR);
	SetExplicitMinSize(BSize(100, 26));
	SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, 26));
}


void
ProcessHeader::Draw(BRect)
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
	float edges[4];
	ProcessItem::ColumnEdges(bounds.Width() - B_V_SCROLL_BAR_WIDTH, edges);
	DrawString(_Label("Process", kSortName), BPoint(12, baseline));
	_Right(_Label("ID", kSortId), edges[0], baseline);
	_Right(_Label("CPU", kSortCpu), edges[1], baseline);
	_Right(_Label("Memory", kSortMemory), edges[2], baseline);
	_Right(_Label("Threads", kSortThreads), edges[3], baseline);
}


void
ProcessHeader::MouseDown(BPoint where)
{
	float edges[4];
	ProcessItem::ColumnEdges(Bounds().Width() - B_V_SCROLL_BAR_WIDTH, edges);
	int32 column = kSortName;
	if (where.x > edges[0] - 50)
		column = kSortId;
	if (where.x > edges[1] - 60)
		column = kSortCpu;
	if (where.x > edges[2] - 70)
		column = kSortMemory;
	if (where.x > edges[3] - 70)
		column = kSortThreads;
	if (column == gProcessSortColumn)
		gProcessSortDescending = !gProcessSortDescending;
	else {
		gProcessSortColumn = column;
		gProcessSortDescending = column != kSortName;
	}
	Invalidate();
	Window()->PostMessage(kMsgSort);
}


const char*
ProcessHeader::_Label(const char* name, int32 column)
{
	fLabel = name;
	if (column == gProcessSortColumn)
		fLabel << (gProcessSortDescending ? " \xE2\x96\xBE" : " \xE2\x96\xB4");
	return fLabel.String();
}


void
ProcessHeader::_Right(const char* text, float edge, float baseline)
{
	DrawString(text, BPoint(edge - StringWidth(text), baseline));
}
