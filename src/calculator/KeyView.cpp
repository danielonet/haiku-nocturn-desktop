/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "KeyView.h"

#include <GradientLinear.h>
#include <Message.h>
#include <Window.h>

#include "CalculatorColors.h"
#include "NocturneDrawing.h"


using namespace Nocturne;


KeyView::KeyView(const KeyDefinition& definition, int32 index)
	:
	BView(definition.label, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fDefinition(definition),
	fLabel(definition.label),
	fIndex(index),
	fActive(false),
	fHover(false),
	fPressed(false)
{
	SetViewColor(B_TRANSPARENT_COLOR);
	SetExplicitMinSize(BSize(48, 36));
	SetExplicitPreferredSize(BSize(54, 38));
	SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
}


void
KeyView::SetLabel(const char* label)
{
	fLabel = label;
	Invalidate();
}


void
KeyView::SetActive(bool active)
{
	if (fActive != active) {
		fActive = active;
		Invalidate();
	}
}


void
KeyView::Draw(BRect)
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);

	rgb_color fill;
	rgb_color label;
	switch (fDefinition.kind) {
		case kKeyDigit:
			fill = MixColor(panel, text, 17);
			label = text;
			break;
		case kKeyOperator:
			fill = MixColor(panel, accent, 38);
			label = MixColor(text, accent, 20);
			break;
		case kKeyAccent:
		case kKeyEquals:
			fill = accent;
			label = InkColor();
			break;
		default:
			fill = MixColor(panel, text, 8);
			label = MixColor(panel, text, 78);
			break;
	}
	if (fActive) {
		fill = accent;
		label = InkColor();
	}
	if (fPressed)
		fill = MixColor(fill, make_color(0, 0, 0), 28);
	else if (fHover)
		fill = MixColor(fill, make_color(255, 255, 255), 10);

	BRect bounds = Bounds();
	SetHighColor(panel);
	FillRect(bounds);

	// the key stands a little over the pad: a dark rim, a lit top edge and a shadow below
	BRect key = bounds.InsetBySelf(0.5f, 0.5f);
	key.bottom -= 1;
	SetDrawingMode(B_OP_ALPHA);
	SetHighColor(0, 0, 0, 110);
	FillRoundRect(key.OffsetByCopy(0, 1.5f), 6, 6);
	BGradientLinear gradient(key.LeftTop(), key.LeftBottom());
	gradient.AddColor(fPressed ? MixColor(fill, make_color(0, 0, 0), 10)
		: MixColor(fill, make_color(255, 255, 255), 16), 0);
	gradient.AddColor(fPressed ? fill : MixColor(fill, make_color(0, 0, 0), 14), 255);
	FillRoundRect(key, 6, 6, gradient);
	SetHighColor(0, 0, 0, 150);
	StrokeRoundRect(key, 6, 6);
	if (!fPressed) {
		SetHighColor(255, 255, 255, 46);
		StrokeLine(BPoint(key.left + 5, key.top + 1.5f), BPoint(key.right - 5, key.top + 1.5f));
	}

	BFont font(be_plain_font);
	float size = 12;
	if (fDefinition.kind == kKeyDigit && fDefinition.action == kActionInsert)
		size = 17;
	else if (fDefinition.kind == kKeyOperator && fDefinition.action == kActionInsert)
		size = 17;
	else if (fDefinition.kind == kKeyEquals)
		size = 12;
	font.SetSize(size);
	if (fDefinition.kind == kKeyAccent || fDefinition.kind == kKeyEquals)
		font.SetFace(B_BOLD_FACE);
	SetFont(&font);
	font_height height;
	font.GetHeight(&height);
	float width = font.StringWidth(fLabel.String());
	SetHighColor(label);
	float offset = fPressed ? 1 : 0;
	DrawString(fLabel.String(),
		BPoint(bounds.left + (bounds.Width() - width) / 2,
			offset + bounds.top + (bounds.Height() - 1 + height.ascent - height.descent) / 2));
	SetFont(be_plain_font);
	SetDrawingMode(B_OP_COPY);
}


void
KeyView::MouseDown(BPoint)
{
	fPressed = true;
	SetMouseEventMask(B_POINTER_EVENTS, B_NO_POINTER_HISTORY);
	Invalidate();
}


void
KeyView::MouseUp(BPoint where)
{
	bool inside = Bounds().Contains(where);
	bool wasPressed = fPressed;
	fPressed = false;
	Invalidate();
	if (wasPressed && inside) {
		BMessage message(kMsgKey);
		message.AddInt32("index", fIndex);
		Window()->PostMessage(&message);
	}
}


void
KeyView::MouseMoved(BPoint where, uint32 transit, const BMessage*)
{
	bool hover = transit != B_EXITED_VIEW && Bounds().Contains(where);
	if (hover != fHover) {
		fHover = hover;
		Invalidate();
	}
}
