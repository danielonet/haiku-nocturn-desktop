/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "HeaderView.h"

#include <algorithm>
#include <stdio.h>

#include <Font.h>
#include <Message.h>
#include <Window.h>

#include "DepotDefs.h"
#include "DepotDrawing.h"


static const float kHeaderHeight = 120;
static const float kMargin = 16;
static const float kTileWidth = 80;
static const float kTileHeight = 88;
static const float kTileTop = 24;
static const float kTileGap = 8;
static const float kGroupGap = 33;
static const float kRingRadius = 19;
static const float kMarkSize = 56;

static const int32 kTileCount = 7;

// the first three are the sections, the others the kinds
static const char* const kLabels[kTileCount] = {"Featured", "All packages", "Installed",
	"Applications", "Libraries and tools", "Development files", "Debug information"};


void
FormatCount(int32 count, char* buffer, size_t size)
{
	if (count < 0)
		snprintf(buffer, size, "\xe2\x80\x93");
	else if (count >= 1000)
		snprintf(buffer, size, "%d,%03d", static_cast<int>(count / 1000),
			static_cast<int>(count % 1000));
	else
		snprintf(buffer, size, "%d", static_cast<int>(count));
}


HeaderView::HeaderView()
	:
	BView("header", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fTotal(0),
	fSelected(0),
	fShown(0)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetExplicitMinSize(BSize(900, kHeaderHeight));
	SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, kHeaderHeight));
	SetExplicitPreferredSize(BSize(B_SIZE_UNSET, kHeaderHeight));
	for (int32 i = 0; i < 3; i++)
		fSections[i] = -1;
	for (int32 i = 0; i < 4; i++)
		fKinds[i] = -1;
}


void
HeaderView::SetSubtitle(const char* text)
{
	fSubtitle = text;
	Invalidate();
}


void
HeaderView::SetCounts(int32 total, const int32* sections, const int32* kinds)
{
	fTotal = total;
	for (int32 i = 0; i < 3; i++)
		fSections[i] = sections[i];
	for (int32 i = 0; i < 4; i++)
		fKinds[i] = kinds[i];
	Invalidate();
}


void
HeaderView::SelectSection(int32 section)
{
	fSelected = section;
	Invalidate();
}


void
HeaderView::SetKinds(uint32 kinds)
{
	fShown = kinds;
	Invalidate();
}


// The tiles sit at the right: Browse (three tiles), a gap with a line, Show (four tiles).
BRect
HeaderView::_TileFrame(int32 index) const
{
	float width = 3 * kTileWidth + 2 * kTileGap + kGroupGap + 4 * kTileWidth + 3 * kTileGap;
	float left = Bounds().right - kMargin - width;
	if (index < 3)
		left += index * (kTileWidth + kTileGap);
	else {
		left += 3 * kTileWidth + 2 * kTileGap + kGroupGap
			+ (index - 3) * (kTileWidth + kTileGap);
	}
	return BRect(left, kTileTop, left + kTileWidth - 1, kTileTop + kTileHeight - 1);
}


// How much of the whole a tile stands for, 0 to 1, or -1 when it has no ring: Featured has none,
// All packages and the kinds show their share of every package and Installed of All packages.
float
HeaderView::_Share(int32 index) const
{
	if (index == 0)
		return -1;
	int32 count = index < 3 ? fSections[index] : fKinds[index - 3];
	int32 whole = index == 2 ? fSections[1] : fTotal;
	if (count < 0 || whole <= 0)
		return 0;
	return std::min(1.0f, static_cast<float>(count) / whole);
}


void
HeaderView::_DrawMark(BRect frame, rgb_color accent)
{
	SetHighColor(accent);
	FillRoundRect(frame, 12, 12);

	// a box seen from a corner
	SetHighColor(make_color(40, 30, 10));
	SetPenSize(2);
	SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
	BPoint center((frame.left + frame.right) / 2, (frame.top + frame.bottom) / 2 + 1);
	float side = 13;
	BPoint top(center.x, center.y - side);
	BPoint upperRight(center.x + side, center.y - side / 2);
	BPoint lowerRight(center.x + side, center.y + side / 2);
	BPoint bottom(center.x, center.y + side);
	BPoint lowerLeft(center.x - side, center.y + side / 2);
	BPoint upperLeft(center.x - side, center.y - side / 2);
	StrokeLine(top, upperRight);
	StrokeLine(upperRight, lowerRight);
	StrokeLine(lowerRight, bottom);
	StrokeLine(bottom, lowerLeft);
	StrokeLine(lowerLeft, upperLeft);
	StrokeLine(upperLeft, top);
	StrokeLine(upperLeft, center);
	StrokeLine(upperRight, center);
	StrokeLine(center, bottom);
	SetPenSize(1);
}


void
HeaderView::_DrawTile(BRect frame, int32 index, rgb_color background, rgb_color text,
	rgb_color accent, rgb_color dim)
{
	bool isKind = index >= 3;
	bool active = isKind ? (fShown & (1 << (index - 3))) != 0 : index == fSelected;

	SetHighColor(Surface(background, active ? 9 : 5));
	FillRoundRect(frame, 8, 8);
	SetHighColor(active ? accent : Surface(background, 12));
	StrokeRoundRect(frame, 8, 8);

	rgb_color numberColor = active ? text : dim;
	BPoint center((frame.left + frame.right) / 2, frame.top + 30);
	float share = _Share(index);
	if (share >= 0) {
		// a ring that shows the share of the whole
		SetPenSize(3);
		SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
		SetHighColor(text.red, text.green, text.blue, 24);
		StrokeEllipse(center, kRingRadius, kRingRadius);
		if (share > 0) {
			SetHighColor(active ? accent : tint_color(accent, B_DARKEN_2_TINT));
			if (share >= 1)
				StrokeEllipse(center, kRingRadius, kRingRadius);
			else
				StrokeArc(center, kRingRadius, kRingRadius, 90, -360.0f * share);
		}
		SetPenSize(1);
	} else if (active)
		numberColor = accent;

	// the number, made smaller when it would touch the ring
	char number[16];
	FormatCount(index < 3 ? fSections[index] : fKinds[index - 3], number, sizeof(number));
	BFont big(be_bold_font);
	big.SetSize(be_plain_font->Size() * 1.2f);
	if (big.StringWidth(number) > 2 * kRingRadius - 4)
		big.SetSize(big.Size() * (2 * kRingRadius - 4) / big.StringWidth(number));
	SetFont(&big);
	SetHighColor(numberColor);
	DrawString(number, BPoint(center.x - big.StringWidth(number) / 2, center.y + big.Size() / 3));

	// the label, on two lines when it is too wide
	BFont small(be_plain_font);
	small.SetSize(be_plain_font->Size() * 0.85f);
	SetFont(&small);
	SetHighColor(active ? text : dim);
	BString label(kLabels[index]);
	float room = frame.Width() - 8;
	BString first = label;
	BString second;
	if (small.StringWidth(label.String()) > room) {
		int32 space = label.FindLast(' ');
		while (space > 0 && small.StringWidth(BString(label).Truncate(space).String()) > room)
			space = label.FindLast(' ', space - 1);
		if (space > 0) {
			label.CopyInto(first, 0, space);
			label.CopyInto(second, space + 1, label.Length() - space - 1);
		}
	}
	float bottom = frame.bottom - 8;
	if (second.Length() > 0) {
		DrawString(first.String(), BPoint(center.x - small.StringWidth(first.String()) / 2,
			bottom - small.Size() * 1.2f));
		DrawString(second.String(), BPoint(center.x - small.StringWidth(second.String()) / 2,
			bottom));
	} else {
		DrawString(first.String(), BPoint(center.x - small.StringWidth(first.String()) / 2,
			bottom - small.Size() * 0.6f));
	}
}


void
HeaderView::Draw(BRect updateRect)
{
	rgb_color background = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	rgb_color dim = tint_color(text, background.Brightness() < 127 ? B_DARKEN_1_TINT
		: B_LIGHTEN_1_TINT);

	SetLowColor(background);
	FillRect(Bounds(), B_SOLID_LOW);
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);

	_DrawMark(BRect(kMargin, (kHeaderHeight - kMarkSize) / 2, kMargin + kMarkSize - 1,
		(kHeaderHeight + kMarkSize) / 2 - 1), accent);

	float textLeft = kMargin + kMarkSize + 14;
	float textRight = _TileFrame(0).left - 16;
	BFont title(be_bold_font);
	title.SetSize(be_plain_font->Size() * 1.7f);
	SetFont(&title);
	SetHighColor(text);
	DrawString("Depot", BPoint(textLeft, kHeaderHeight / 2 - 2));
	BFont small(be_plain_font);
	small.SetSize(be_plain_font->Size() * 0.9f);
	SetFont(&small);
	SetHighColor(dim);
	BString subtitle = fSubtitle;
	small.TruncateString(&subtitle, B_TRUNCATE_END, textRight - textLeft);
	DrawString(subtitle.String(), BPoint(textLeft, kHeaderHeight / 2 + 18));

	// the group names above the tiles, and the line between the groups
	SetFont(&small);
	SetHighColor(dim);
	BRect firstBrowse = _TileFrame(0);
	BRect firstShow = _TileFrame(3);
	DrawString("BROWSE", BPoint(firstBrowse.left, kTileTop - 8));
	DrawString("SHOW", BPoint(firstShow.left, kTileTop - 8));
	SetHighColor(Surface(background, 12));
	float lineX = (_TileFrame(2).right + firstShow.left) / 2;
	StrokeLine(BPoint(lineX, kTileTop), BPoint(lineX, kTileTop + kTileHeight - 1));

	for (int32 i = 0; i < kTileCount; i++)
		_DrawTile(_TileFrame(i), i, background, text, accent, dim);

	SetHighColor(Surface(background, 12));
	StrokeLine(BPoint(Bounds().left, Bounds().bottom), BPoint(Bounds().right, Bounds().bottom));
}


void
HeaderView::MouseDown(BPoint where)
{
	for (int32 i = 0; i < kTileCount; i++) {
		if (!_TileFrame(i).Contains(where))
			continue;
		BMessage message(i < 3 ? kMsgSection : kMsgShowKind);
		message.AddInt32(i < 3 ? "section" : "kind", i < 3 ? i : i - 3);
		Window()->PostMessage(&message);
		return;
	}
}
