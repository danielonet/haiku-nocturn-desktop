/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "TabStrip.h"

#include <GraphicsDefs.h>
#include <InterfaceDefs.h>
#include <Message.h>
#include <SupportDefs.h>
#include <View.h>
#include <Window.h>

#include "NocturneDrawing.h"
#include "PlayerDefs.h"


using namespace Nocturne;


TabStrip::TabStrip()
	:
	BView("tabs", B_WILL_DRAW),
	fCurrent(0)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


BSize
TabStrip::MinSize()
{
	return BSize(kTabCount * kTabWidth, 30);
}


BSize
TabStrip::MaxSize()
{
	return MinSize();
}


void
TabStrip::SetCurrent(int32 tab)
{
	fCurrent = tab;
	Invalidate();
}


void
TabStrip::Draw(BRect)
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	SetHighColor(panel);
	FillRect(Bounds());

	font_height height;
	GetFontHeight(&height);
	float baseline = (Bounds().Height() - (height.ascent + height.descent)) / 2
		+ height.ascent - 1;
	for (int32 i = 0; i < kTabCount; i++) {
		bool open = i == fCurrent;
		SetFont(open ? be_bold_font : be_plain_font);
		float left = i * kTabWidth;
		SetHighColor(open ? text : MixColor(text, panel, 40));
		DrawString(kTabNames[i], BPoint(left + (kTabWidth - StringWidth(kTabNames[i])) / 2,
			baseline));
		if (open) {
			SetHighColor(accent);
			FillRect(BRect(left + 10, Bounds().bottom - 2, left + kTabWidth - 10,
				Bounds().bottom - 1));
		}
	}
	SetFont(be_plain_font);
}


void
TabStrip::MouseDown(BPoint where)
{
	int32 tab = static_cast<int32>(where.x / kTabWidth);
	if (tab < 0 || tab >= kTabCount || tab == fCurrent)
		return;
	fCurrent = tab;
	Invalidate();
	BMessage message(kMsgTab);
	message.AddInt32("tab", tab);
	Window()->PostMessage(&message);
}
