/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "HeaderView.h"

#include <algorithm>

#include <Button.h>
#include <Font.h>
#include <String.h>
#include <View.h>

#include "UpdatesDefs.h"
#include "UpdatesDrawing.h"


using namespace Nocturne;


HeaderView::HeaderView(BButton* check)
	:
	BView("header", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fCheck(check),
	fProgress(-1),
	fTotal(0)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetExplicitMinSize(BSize(700, kHeaderHeight));
	SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, kHeaderHeight));
	SetExplicitPreferredSize(BSize(B_SIZE_UNSET, kHeaderHeight));
	for (int32 kind = 0; kind <= kUpdateOther; kind++)
		fPerKind[kind] = 0;
	AddChild(fCheck);
}


void
HeaderView::SetText(const char* title, const char* subtitle, float progress)
{
	fTitle = title;
	fSubtitle = subtitle;
	fProgress = progress;
	Invalidate();
}


void
HeaderView::SetCounts(int32 total, const int32* perKind)
{
	fTotal = total;
	for (int32 kind = 0; kind <= kUpdateOther; kind++)
		fPerKind[kind] = perKind[kind];
	Invalidate();
}


void
HeaderView::AttachedToWindow()
{
	fCheck->ResizeToPreferred();
	fCheck->MoveTo(kMargin + 62, 68);
}


void
HeaderView::Draw(BRect updateRect)
{
	rgb_color background = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	rgb_color dim = tint_color(text, IsDark(background) ? B_DARKEN_1_TINT : B_LIGHTEN_1_TINT);

	SetLowColor(background);
	FillRect(Bounds(), B_SOLID_LOW);
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);

	// the mark: an amber rounded square with an arrow going down into a tray
	BRect tile(kMargin, kMargin, kMargin + 48, kMargin + 48);
	SetHighColor(accent);
	FillRoundRect(tile, 10, 10);
	SetHighColor(make_color(40, 30, 10));
	float centerX = (tile.left + tile.right) / 2;
	FillRect(BRect(centerX - 3, tile.top + 9, centerX + 3, tile.top + 24));
	FillTriangle(BPoint(centerX - 11, tile.top + 22), BPoint(centerX + 11, tile.top + 22),
		BPoint(centerX, tile.top + 34));
	FillRect(BRect(centerX - 12, tile.top + 37, centerX + 12, tile.top + 39));

	BFont font(be_bold_font);
	font.SetSize(be_plain_font->Size() * 1.7f);
	SetFont(&font);
	SetHighColor(text);
	DrawString(fTitle.String(), BPoint(kMargin + 62, kMargin + 22));

	SetFont(be_plain_font);
	SetHighColor(dim);
	DrawString(fSubtitle.String(), BPoint(kMargin + 62, kMargin + 42));

	_DrawTiles(background, text, accent, dim);

	if (fProgress >= 0) {
		// the bar of the design: a dark rounded track with an amber fill
		BRect track(kMargin, Bounds().bottom - 9, Bounds().right - kMargin,
			Bounds().bottom - 3);
		SetHighColor(text.red, text.green, text.blue, 14);
		FillRoundRect(track, 3, 3);
		float width = std::max(track.Height(), track.Width() * std::min(fProgress, 1.0f));
		SetHighColor(accent);
		FillRoundRect(BRect(track.left, track.top, track.left + width, track.bottom), 3, 3);
	}
}


void
HeaderView::_DrawTiles(rgb_color background, rgb_color text, rgb_color accent, rgb_color dim)
{
	const float tileWidth = 74;
	const float tileHeight = 80;
	const float gap = 8;
	float left = Bounds().right - kMargin - 6 * tileWidth - 5 * gap;
	BFont small(be_plain_font);
	small.SetSize(be_plain_font->Size() * 0.9f);
	BFont big(be_bold_font);
	big.SetSize(be_plain_font->Size() * 1.5f);

	const char* const labels[6] = {"Total", "Apps", "System", "Tools", "Libraries", "Other"};
	const int32 kinds[6] = {-1, kUpdateApplication, kUpdateSystem, kUpdateTool,
		kUpdateLibrary, kUpdateOther};
	for (int32 i = 0; i < 6; i++) {
		BRect frame(left, kMargin, left + tileWidth, kMargin + tileHeight);
		left += tileWidth + gap;
		SetHighColor(Surface(background, 0.05f));
		FillRoundRect(frame, kCardRadius, kCardRadius);
		SetHighColor(Surface(background, 0.12f));
		StrokeRoundRect(frame, kCardRadius, kCardRadius);

		int32 count = kinds[i] < 0 ? fTotal : fPerKind[kinds[i]];
		BString number;
		number << count;
		BPoint center((frame.left + frame.right) / 2, frame.top + 30);
		if (kinds[i] >= 0) {
			// a ring that shows the share of the whole
			SetPenSize(3);
			SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
			SetHighColor(text.red, text.green, text.blue, 24);
			StrokeEllipse(center, 19, 19);
			if (count > 0 && fTotal > 0) {
				SetHighColor(accent);
				if (count >= fTotal)
					StrokeEllipse(center, 19, 19);
				else
					StrokeArc(center, 19, 19, 90, -360.0f * count / fTotal);
			}
			SetPenSize(1);
		}
		SetFont(&big);
		SetHighColor(kinds[i] < 0 ? accent : text);
		DrawString(number.String(), BPoint(center.x - big.StringWidth(number.String()) / 2,
			center.y + 6));
		SetFont(&small);
		SetHighColor(dim);
		DrawString(labels[i], BPoint(center.x - small.StringWidth(labels[i]) / 2,
			frame.bottom - 9));
	}
}
