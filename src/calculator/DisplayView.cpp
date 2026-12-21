/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "DisplayView.h"

#include <GradientLinear.h>
#include <Message.h>
#include <Window.h>

#include "CalculatorColors.h"
#include "CalculatorKeys.h"
#include "NocturneDrawing.h"


using namespace Nocturne;


DisplayView::DisplayView()
	:
	BView("display", B_WILL_DRAW | B_NAVIGABLE | B_FULL_UPDATE_ON_RESIZE),
	fSecond(false),
	fDegrees(true),
	fHyperbolic(false),
	fMemory(false)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


BSize
DisplayView::MinSize()
{
	return BSize(330, 104);
}


BSize
DisplayView::MaxSize()
{
	return BSize(B_SIZE_UNLIMITED, 104);
}


void
DisplayView::SetExpression(const char* expression)
{
	fExpression = expression;
	Invalidate();
}


void
DisplayView::SetResult(const char* result)
{
	fResult = result;
	Invalidate();
}


void
DisplayView::SetProblem(const char* problem)
{
	fProblem = problem;
	Invalidate();
}


void
DisplayView::SetBadges(bool second, bool degrees, bool hyperbolic, bool memory)
{
	fSecond = second;
	fDegrees = degrees;
	fHyperbolic = hyperbolic;
	fMemory = memory;
	Invalidate();
}


void
DisplayView::Draw(BRect)
{
	BRect bounds = Bounds();
	SetHighColor(ui_color(B_PANEL_BACKGROUND_COLOR));
	FillRect(bounds);

	rgb_color glass = GlassColor();
	rgb_color ink = InkColor();
	BRect face = bounds.InsetBySelf(0.5f, 0.5f);
	BGradientLinear gradient(face.LeftTop(), face.LeftBottom());
	gradient.AddColor(MixColor(glass, make_color(0xff, 0xff, 0xf0), 45), 0);
	gradient.AddColor(MixColor(glass, make_color(0x93, 0x60, 0x0f), 20), 255);
	SetDrawingMode(B_OP_ALPHA);
	FillRoundRect(face, 6, 6, gradient);
	SetHighColor(ink.red, ink.green, ink.blue, 200);
	StrokeRoundRect(face, 6, 6);
	SetHighColor(ink.red, ink.green, ink.blue, 40);
	StrokeLine(BPoint(face.left + 5, face.top + 2), BPoint(face.right - 5, face.top + 2));

	float room = face.Width() - 28;

	// the expression, from its end when it is too long for the display
	BFont small(be_fixed_font);
	small.SetSize(13);
	SetFont(&small);
	BString expression(fExpression);
	small.TruncateString(&expression, B_TRUNCATE_BEGINNING, room);
	SetHighColor(ink.red, ink.green, ink.blue, 190);
	DrawString(expression, BPoint(face.right - 14 - small.StringWidth(expression), 25));
	SetHighColor(ink.red, ink.green, ink.blue, 150);
	FillRect(BRect(face.right - 12, 14, face.right - 11, 27));

	// the answer, smaller when it is long
	float size = 34;
	BFont large(be_plain_font);
	for (;;) {
		large.SetSize(size);
		if (size <= 14 || large.StringWidth(fResult.String()) <= room)
			break;
		size -= 2;
	}
	SetFont(&large);
	SetHighColor(ink);
	DrawString(fResult.String(),
		BPoint(face.right - 14 - large.StringWidth(fResult.String()), 64));

	// the badges
	BFont badge(be_bold_font);
	badge.SetSize(9);
	SetFont(&badge);
	float left = face.left + 10;
	float top = face.bottom - 22;
	left += _Badge(left, top, "2ND", fSecond);
	left += _Badge(left, top, fDegrees ? "DEG" : "RAD", true);
	left += _Badge(left, top, "HYP", fHyperbolic);
	left += _Badge(left, top, "M", fMemory);

	if (fProblem.Length() > 0) {
		BFont note(be_plain_font);
		note.SetSize(11);
		SetFont(&note);
		BString problem(fProblem);
		note.TruncateString(&problem, B_TRUNCATE_END, face.right - 14 - left);
		SetHighColor(make_color(0x8a, 0x2a, 0x1c));
		DrawString(problem, BPoint(face.right - 14 - note.StringWidth(problem),
			face.bottom - 11));
	}
	SetFont(be_plain_font);
	SetDrawingMode(B_OP_COPY);
}


void
DisplayView::MouseDown(BPoint)
{
	MakeFocus(true);
}


void
DisplayView::KeyDown(const char* bytes, int32 count)
{
	BMessage message;
	if ((modifiers() & B_COMMAND_KEY) != 0) {
		if (bytes[0] == 'c' || bytes[0] == 'C')
			Window()->PostMessage(kMsgCopy);
		else if (bytes[0] == 'v' || bytes[0] == 'V')
			Window()->PostMessage(kMsgPaste);
		return;
	}
	switch (bytes[0]) {
		case B_BACKSPACE:
			Window()->PostMessage(kMsgBackspace);
			return;
		case B_ENTER:
		case '=':
			Window()->PostMessage(kMsgEnter);
			return;
		case B_ESCAPE:
			Window()->PostMessage(kMsgClear);
			return;
	}
	// the printable keys go into the expression as they are
	if (static_cast<uint8>(bytes[0]) >= 0x20 && bytes[0] != B_DELETE) {
		message.what = kMsgText;
		message.AddString("text", BString(bytes, count));
		Window()->PostMessage(&message);
	}
}


float
DisplayView::_Badge(float left, float top, const char* label, bool lit)
{
	rgb_color ink = InkColor();
	float width = StringWidth(label) + 10;
	BRect box(left, top, left + width, top + 13);
	if (lit) {
		SetHighColor(ink);
		FillRoundRect(box, 3, 3);
		SetHighColor(GlassColor());
	} else {
		SetHighColor(ink.red, ink.green, ink.blue, 70);
		StrokeRoundRect(box, 3, 3);
		SetHighColor(ink.red, ink.green, ink.blue, 110);
	}
	DrawString(label, BPoint(left + 5, top + 10));
	return width + 5;
}
