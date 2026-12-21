/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "BackView.h"

#include <GraphicsDefs.h>
#include <InterfaceDefs.h>
#include <View.h>

#include "GlassPanel.h"
#include "LauncherColors.h"
#include "LauncherDefs.h"
#include "LauncherWindow.h"


BackView::BackView(BRect frame, LauncherWindow* owner)
	:
	BView(frame, "back", B_FOLLOW_ALL, B_WILL_DRAW),
	fOwner(owner)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


void
BackView::Draw(BRect)
{
	DrawGlassBase(this, fOwner->Backdrop(), ui_color(B_MENU_BACKGROUND_COLOR));
	SetDrawingMode(B_OP_COPY);
	SetHighColor(FieldColor());
	FillRoundRect(BRect(16, 12, kWidth - 17, 4 + kInputHeight - 8), 10, 10);
	SetHighColor(255, 255, 255, 46);
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	StrokeRoundRect(BRect(16.5f, 12.5f, kWidth - 16.5f, 4 + kInputHeight - 8.5f), 10, 10);

	// the magnifying glass at the start of the field
	rgb_color text = ui_color(B_MENU_ITEM_TEXT_COLOR);
	SetHighColor(text.red, text.green, text.blue, 150);
	SetPenSize(2);
	StrokeEllipse(BPoint(32, 36), 6.5f, 6.5f);
	SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
	StrokeLine(BPoint(37, 41), BPoint(42, 46));
	SetPenSize(1);
	SetLineMode(B_BUTT_CAP, B_MITER_JOIN);
}
