/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "ToggleSwitch.h"

#include <algorithm>

#include <CheckBox.h>
#include <GraphicsDefs.h>
#include <InterfaceDefs.h>
#include <Message.h>
#include <SupportDefs.h>


static const float kPillWidth = 34;
static const float kPillHeight = 18;


ToggleSwitch::ToggleSwitch(const char* label, BMessage* message)
	:
	BCheckBox(label, message)
{
}


void
ToggleSwitch::GetPreferredSize(float* _width, float* _height)
{
	font_height height;
	GetFontHeight(&height);
	if (_width != NULL)
		*_width = kPillWidth + 10 + ceilf(StringWidth(Label())) + 2;
	if (_height != NULL)
		*_height = std::max(kPillHeight, ceilf(height.ascent + height.descent)) + 4;
}


BSize
ToggleSwitch::MinSize()
{
	BSize size;
	GetPreferredSize(&size.width, &size.height);
	return size;
}


BSize
ToggleSwitch::MaxSize()
{
	return BSize(B_SIZE_UNLIMITED, MinSize().height);
}


void
ToggleSwitch::SetValue(int32 value)
{
	BCheckBox::SetValue(value);
	Invalidate();
}


void
ToggleSwitch::SetEnabled(bool enabled)
{
	BCheckBox::SetEnabled(enabled);
	Invalidate();
}


void
ToggleSwitch::MakeFocus(bool focus)
{
	BCheckBox::MakeFocus(focus);
	Invalidate();
}


void
ToggleSwitch::MouseDown(BPoint where)
{
	BCheckBox::MouseDown(where);
	Invalidate();
}


void
ToggleSwitch::MouseUp(BPoint where)
{
	BCheckBox::MouseUp(where);
	Invalidate();
}


void
ToggleSwitch::Draw(BRect updateRect)
{
	rgb_color background = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	bool on = Value() == B_CONTROL_ON;
	bool disabled = !IsEnabled();

	SetLowColor(background);
	FillRect(Bounds(), B_SOLID_LOW);
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);

	float top = floorf((Bounds().Height() - kPillHeight) / 2);
	BRect pill(1, top, kPillWidth, top + kPillHeight);
	rgb_color outline = on ? accent : mix_color(background, text, 90);
	if (disabled)
		outline = mix_color(background, text, 50);
	if (IsFocus())
		outline = accent;

	SetHighColor(text.red, text.green, text.blue, 14);
	FillRoundRect(pill, kPillHeight / 2, kPillHeight / 2);
	SetHighColor(outline);
	SetPenSize(1.5f);
	StrokeRoundRect(pill.InsetByCopy(0.5f, 0.5f), kPillHeight / 2, kPillHeight / 2);

	float knob = kPillHeight - 8;
	float left = on ? pill.right - 4 - knob : pill.left + 4;
	rgb_color knobColor = on ? accent : mix_color(background, text, 160);
	if (disabled)
		knobColor = mix_color(background, text, 70);
	SetHighColor(knobColor);
	FillEllipse(BRect(left, top + 4, left + knob, top + 4 + knob));

	font_height height;
	GetFontHeight(&height);
	SetHighColor(disabled ? mix_color(background, text, 110) : text);
	DrawString(Label(), BPoint(kPillWidth + 10,
		floorf((Bounds().Height() + height.ascent - height.descent) / 2)));
}
