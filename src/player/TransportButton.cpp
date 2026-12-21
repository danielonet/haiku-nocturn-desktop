/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "TransportButton.h"

#include <GraphicsDefs.h>
#include <InterfaceDefs.h>
#include <SupportDefs.h>
#include <View.h>
#include <Window.h>

#include "NocturneDrawing.h"
#include "PlayerLibrary.h"


using namespace Nocturne;


TransportButton::TransportButton(ButtonKind kind, uint32 what)
	:
	BView("transport", B_WILL_DRAW),
	fKind(kind),
	fWhat(what),
	fPlaying(false),
	fDown(false)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


BSize
TransportButton::MinSize()
{
	float size = fKind == kButtonPlay ? 44 : 34;
	return BSize(size, size);
}


BSize
TransportButton::MaxSize()
{
	return MinSize();
}


void
TransportButton::SetPlaying(bool playing)
{
	if (playing != fPlaying) {
		fPlaying = playing;
		Invalidate();
	}
}


void
TransportButton::Draw(BRect)
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color background = panel;
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	SetHighColor(background);
	FillRect(Bounds());
	BRect bounds = Bounds();
	BPoint center((bounds.left + bounds.right) / 2, (bounds.top + bounds.bottom) / 2);
	SetDrawingMode(B_OP_ALPHA);
	if (fKind == kButtonPlay) {
		SetHighColor(fDown ? MixColor(accent, panel, 30) : accent);
		FillEllipse(center, 20, 20);
		SetHighColor(panel);
		if (fPlaying) {
			FillRect(BRect(center.x - 6, center.y - 7, center.x - 2, center.y + 7));
			FillRect(BRect(center.x + 2, center.y - 7, center.x + 6, center.y + 7));
		} else {
			FillTriangle(BPoint(center.x - 5, center.y - 8),
				BPoint(center.x - 5, center.y + 8), BPoint(center.x + 8, center.y));
		}
	} else {
		SetHighColor(fDown ? accent : text);
		float direction = fKind == kButtonNext ? 1 : -1;
		FillTriangle(BPoint(center.x - 6 * direction, center.y - 6),
			BPoint(center.x - 6 * direction, center.y + 6),
			BPoint(center.x + 3 * direction, center.y));
		FillRect(BRect(center.x + 4 * direction - 1, center.y - 6, center.x + 4 * direction + 1,
			center.y + 6));
	}
	SetDrawingMode(B_OP_COPY);
}


void
TransportButton::MouseDown(BPoint)
{
	fDown = true;
	SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
	Invalidate();
}


void
TransportButton::MouseUp(BPoint where)
{
	bool click = fDown && Bounds().Contains(where);
	fDown = false;
	Invalidate();
	if (click)
		Window()->PostMessage(fWhat);
}
