/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "CardListView.h"

#include <algorithm>
#include <vector>

#include <GraphicsDefs.h>
#include <InterfaceDefs.h>
#include <ScrollBar.h>
#include <String.h>
#include <View.h>

#include "NocturneDrawing.h"


using namespace Nocturne;


CardListView::CardListView(const char* name)
	:
	BView(name, B_WILL_DRAW | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE),
	fHeight(0)
{
	SetViewColor(B_TRANSPARENT_COLOR);
	SetExplicitMinSize(BSize(300, 100));
	SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
}


void
CardListView::SetCards(const std::vector<Card>& cards)
{
	fCards = cards;
	fHeight = 0;
	for (size_t i = 0; i < fCards.size(); i++)
		fHeight += _CardHeight(fCards[i]) + kGap;
	_UpdateScrollBar();
	Invalidate();
}


void
CardListView::AttachedToWindow()
{
	_UpdateScrollBar();
}


void
CardListView::FrameResized(float, float)
{
	_UpdateScrollBar();
}


void
CardListView::Draw(BRect)
{
	BRect bounds = Bounds();
	SetHighColor(ui_color(B_PANEL_BACKGROUND_COLOR));
	FillRect(bounds);
	font_height height;
	be_plain_font->GetHeight(&height);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color dim = tint_color(text, text.IsLight() ? B_DARKEN_2_TINT : B_LIGHTEN_2_TINT);

	float y = 0;
	for (size_t i = 0; i < fCards.size(); i++) {
		const Card& card = fCards[i];
		float cardHeight = _CardHeight(card);
		BRect rect(1, y + 1, bounds.right - 1, y + cardHeight - 1);
		SetHighColor(CardColor());
		FillRoundRect(rect, 8, 8);
		SetHighColor(tint_color(CardColor(), B_DARKEN_2_TINT));
		StrokeRoundRect(rect, 8, 8);

		SetHighColor(card.status);
		FillEllipse(BPoint(rect.left + 20, rect.top + 22), 5, 5);
		SetHighColor(text);
		SetFont(be_bold_font);
		DrawString(card.title.String(), BPoint(rect.left + 34, rect.top + 18 + height.ascent / 2));
		SetFont(be_plain_font);
		SetHighColor(dim);
		DrawString(card.subtitle.String(),
			BPoint(rect.right - 14 - StringWidth(card.subtitle.String()),
				rect.top + 18 + height.ascent / 2));

		float rowTop = rect.top + 40;
		for (size_t row = 0; row < card.labels.size(); row++) {
			float baseline = rowTop + row * kRow + height.ascent;
			SetHighColor(dim);
			DrawString(card.labels[row].String(), BPoint(rect.left + 34, baseline));
			SetHighColor(text);
			BString value = card.values[row];
			TruncateString(&value, B_TRUNCATE_MIDDLE, rect.Width() - 160 - 14);
			DrawString(value.String(), BPoint(rect.left + 160, baseline));
		}
		y += cardHeight + kGap;
	}
	if (fCards.empty()) {
		SetHighColor(dim);
		DrawString("Nothing to show.", BPoint(12, 24));
	}
}


float
CardListView::_CardHeight(const Card& card) const
{
	return 40 + card.labels.size() * kRow + 12;
}


void
CardListView::_UpdateScrollBar()
{
	BScrollBar* bar = ScrollBar(B_VERTICAL);
	if (bar == NULL)
		return;
	float range = std::max(0.0f, fHeight - Bounds().Height());
	bar->SetRange(0, range);
	bar->SetProportion(fHeight > 0 ? std::min(1.0f, Bounds().Height() / fHeight) : 1);
	bar->SetSteps(kRow, Bounds().Height() - kRow);
}
