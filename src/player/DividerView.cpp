/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "DividerView.h"

#include <InterfaceDefs.h>
#include <View.h>

#include "NocturneDrawing.h"


using namespace Nocturne;


DividerView::DividerView(bool vertical)
	:
	BView("divider", B_WILL_DRAW),
	fVertical(vertical)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


BSize
DividerView::MinSize()
{
	return fVertical ? BSize(1, 0) : BSize(0, 1);
}


BSize
DividerView::MaxSize()
{
	return fVertical ? BSize(1, B_SIZE_UNLIMITED) : BSize(B_SIZE_UNLIMITED, 1);
}


void
DividerView::Draw(BRect)
{
	SetHighColor(MixColor(ui_color(B_PANEL_BACKGROUND_COLOR), ui_color(B_PANEL_TEXT_COLOR), 12));
	FillRect(Bounds());
}
