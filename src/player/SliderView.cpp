/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "SliderView.h"

#include <algorithm>

#include <GraphicsDefs.h>
#include <InterfaceDefs.h>
#include <Message.h>
#include <SupportDefs.h>
#include <View.h>
#include <Window.h>

#include "NocturneDrawing.h"
#include "PlayerDefs.h"


using namespace Nocturne;


SliderView::SliderView(const char* name, uint32 what, float width)
	:
	BView(name, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fWhat(what),
	fWidth(width),
	fFraction(0),
	fDragging(false)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


BSize
SliderView::MinSize()
{
	return BSize(fWidth, 18);
}


BSize
SliderView::MaxSize()
{
	return BSize(fWidth > 0 ? fWidth : B_SIZE_UNLIMITED, 18);
}


void
SliderView::SetFraction(float fraction)
{
	if (fDragging)
		return;
	fFraction = std::max(0.0f, std::min(1.0f, fraction));
	Invalidate();
}


void
SliderView::Draw(BRect)
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	SetHighColor(panel);
	FillRect(Bounds());
	BRect bounds = Bounds();
	float middle = floorf(bounds.Height() / 2);
	float left = bounds.left + 6;
	float right = bounds.right - 6;
	SetHighColor(MixColor(panel, text, 22));
	FillRect(BRect(left, middle - 2, right, middle + 1));
	float knob = left + (right - left) * fFraction;
	SetHighColor(accent);
	FillRect(BRect(left, middle - 2, knob, middle + 1));
	SetHighColor(text);
	SetDrawingMode(B_OP_ALPHA);
	FillEllipse(BPoint(knob, middle - 0.5f), 5, 5);
	SetDrawingMode(B_OP_COPY);
}


void
SliderView::MouseDown(BPoint where)
{
	fDragging = true;
	SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
	_Move(where, false);
}


void
SliderView::MouseMoved(BPoint where, uint32, const BMessage*)
{
	if (fDragging)
		_Move(where, false);
}


void
SliderView::MouseUp(BPoint where)
{
	if (!fDragging)
		return;
	_Move(where, true);
	fDragging = false;
}


void
SliderView::_Move(BPoint where, bool release)
{
	BRect bounds = Bounds();
	float left = bounds.left + 6;
	float right = bounds.right - 6;
	fFraction = std::max(0.0f, std::min(1.0f, (where.x - left) / (right - left)));
	Invalidate();
	// the volume changes while it is dragged; the seek waits for the release
	if (release || fWhat == kMsgVolume) {
		BMessage message(fWhat);
		message.AddFloat("fraction", fFraction);
		Window()->PostMessage(&message);
	}
}
