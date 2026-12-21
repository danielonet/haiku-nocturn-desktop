/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "ThemeRow.h"

#include <Font.h>
#include <GraphicsDefs.h>
#include <InterfaceDefs.h>
#include <Message.h>
#include <View.h>
#include <Window.h>

#include "SettingsDefs.h"


ThemeRow::ThemeRow(const char* value, const char* title, const char* subtitle, rgb_color paper,
	rgb_color ink, rgb_color mark)
	:
	BView("theme", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fValue(value),
	fTitle(title),
	fSubtitle(subtitle),
	fPaper(paper),
	fInk(ink),
	fMark(mark),
	fSelected(false)
{
	SetExplicitMinSize(BSize(300, 56));
	SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, 56));
	SetExplicitPreferredSize(BSize(B_SIZE_UNSET, 56));
}


const BString&
ThemeRow::Value() const
{
	return fValue;
}


void
ThemeRow::SetSelected(bool selected)
{
	if (selected == fSelected)
		return;
	fSelected = selected;
	Invalidate();
}


void
ThemeRow::Draw(BRect updateRect)
{
	rgb_color background = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	SetLowColor(background);
	FillRect(Bounds(), B_SOLID_LOW);
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);

	BRect frame = Bounds().InsetByCopy(1, 2);
	SetHighColor(text.red, text.green, text.blue, fSelected ? 14 : 8);
	FillRoundRect(frame, 7, 7);
	SetPenSize(fSelected ? 1.5f : 1);
	SetHighColor(fSelected ? accent : mix_color(background, text, 50));
	StrokeRoundRect(frame, 7, 7);
	SetPenSize(1);

	float middle = (frame.top + frame.bottom) / 2;
	SetHighColor(fSelected ? accent : mix_color(background, text, 120));
	StrokeEllipse(BPoint(frame.left + 22, middle), 7, 7);
	if (fSelected)
		FillEllipse(BPoint(frame.left + 22, middle), 3.5f, 3.5f);

	BRect swatch(frame.left + 42, middle - 14, frame.left + 70, middle + 14);
	SetHighColor(fPaper);
	FillRoundRect(swatch, 6, 6);
	SetHighColor(fInk);
	FillEllipse(BPoint(swatch.left + 14, swatch.top + 14), 7, 7);
	SetHighColor(fMark);
	FillEllipse(BPoint(swatch.left + 18, swatch.top + 10), 4.5f, 4.5f);

	float textLeft = swatch.right + 14;
	BFont bold(be_bold_font);
	SetFont(&bold);
	SetHighColor(text);
	DrawString(fTitle.String(), BPoint(textLeft, middle - 2));
	BFont small(be_plain_font);
	small.SetSize(be_plain_font->Size() * 0.9f);
	SetFont(&small);
	SetHighColor(mix_color(background, text, 150));
	DrawString(fSubtitle.String(), BPoint(textLeft, middle + 15));
}


void
ThemeRow::MouseDown(BPoint where)
{
	BMessage message(kMsgPalette);
	message.AddString("value", fValue.String());
	Window()->PostMessage(&message);
}
