/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "CardsView.h"

#include <algorithm>
#include <string.h>
#include <vector>

#include <Bitmap.h>
#include <Font.h>
#include <Message.h>
#include <ScrollBar.h>
#include <String.h>
#include <View.h>
#include <Window.h>

#include "CardOrder.h"
#include "UpdatesDrawing.h"
#include "UpdatesIcons.h"
#include "UpdatesLabels.h"


using namespace Nocturne;


CardsView::CardsView()
	:
	BView("cards", B_WILL_DRAW | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE),
	fFilter(kFilterAll),
	fSort(kSortPriority),
	fRestartOnly(false)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
}


CardsView::~CardsView()
{
	_Clear();
}


void
CardsView::SetItems(const std::vector<UpdateItem>& items)
{
	_Clear();
	for (size_t i = 0; i < items.size(); i++) {
		Card* card = new Card;
		card->item = items[i];
		card->icon = LoadIcon(items[i]);
		card->state = kCardIdle;
		card->selected = true;
		fCards.push_back(card);
	}
	_Layout();
}


void
CardsView::SetFilter(int32 filter)
{
	fFilter = filter;
	ScrollTo(0, 0);
	_Layout();
}


void
CardsView::SetSearch(const char* search)
{
	fSearch = search;
	ScrollTo(0, 0);
	_Layout();
}


void
CardsView::SetSort(int32 sort)
{
	fSort = sort;
	_Layout();
}


void
CardsView::SetRestartOnly(bool only)
{
	fRestartOnly = only;
	ScrollTo(0, 0);
	_Layout();
}


int32
CardsView::Filter() const
{
	return fFilter;
}


std::vector<Card*>&
CardsView::Cards()
{
	return fCards;
}


Card*
CardsView::Find(const BString& name)
{
	for (size_t i = 0; i < fCards.size(); i++) {
		if (fCards[i]->item.name == name)
			return fCards[i];
	}
	return NULL;
}


void
CardsView::FrameResized(float width, float height)
{
	_Layout();
}


void
CardsView::AttachedToWindow()
{
	_Layout();
}


void
CardsView::Draw(BRect updateRect)
{
	rgb_color background = ui_color(B_PANEL_BACKGROUND_COLOR);
	SetLowColor(background);
	FillRect(updateRect, B_SOLID_LOW);
	for (size_t i = 0; i < fVisible.size(); i++) {
		BRect frame = _CardFrame(i);
		if (frame.Intersects(updateRect))
			_DrawCard(*fCards[fVisible[i]], frame);
	}
}


void
CardsView::MouseDown(BPoint where)
{
	for (size_t i = 0; i < fVisible.size(); i++) {
		Card* card = fCards[fVisible[i]];
		if (card->state != kCardIdle && card->state != kCardFailed)
			continue;
		BRect frame = _CardFrame(i);
		if (_BoxFrame(frame).InsetByCopy(-4, -4).Contains(where)) {
			card->selected = !card->selected;
			Invalidate(frame);
			Window()->PostMessage(kMsgSelection);
			return;
		}
		if (_ButtonFrame(frame).Contains(where)) {
			BMessage message(kMsgUpdateOne);
			message.AddString("name", card->item.name);
			Window()->PostMessage(&message);
			return;
		}
	}
}


void
CardsView::_Clear()
{
	for (size_t i = 0; i < fCards.size(); i++) {
		delete fCards[i]->icon;
		delete fCards[i];
	}
	fCards.clear();
	fVisible.clear();
}


int32
CardsView::_Columns() const
{
	return std::max(static_cast<int32>(1),
		static_cast<int32>((Bounds().Width() - 2 * kMargin + kGap) / (kCardMinWidth + kGap)));
}


float
CardsView::_CardWidth() const
{
	int32 columns = _Columns();
	return (Bounds().Width() - 2 * kMargin - kGap * (columns - 1)) / columns;
}


BRect
CardsView::_CardFrame(int32 index) const
{
	int32 columns = _Columns();
	float width = _CardWidth();
	float left = kMargin + (index % columns) * (width + kGap);
	float top = kMargin + (index / columns) * (kCardHeight + kGap);
	return BRect(left, top, left + width - 1, top + kCardHeight - 1);
}


BRect
CardsView::_BoxFrame(BRect card) const
{
	return BRect(card.left + 12, card.top + 20, card.left + 28, card.top + 36);
}


BRect
CardsView::_ButtonFrame(BRect card) const
{
	return BRect(card.right - 12 - 92, card.bottom - 32, card.right - 12, card.bottom - 10);
}


bool
CardsView::_Matches(const Card& card) const
{
	if (fFilter != kFilterAll && card.item.kind != fFilter)
		return false;
	if (fRestartOnly && !card.item.needsRestart)
		return false;
	if (fSearch.Length() == 0)
		return true;
	return card.item.name.IFindFirst(fSearch) >= 0
		|| card.item.summary.IFindFirst(fSearch) >= 0;
}


void
CardsView::_Layout()
{
	fVisible.clear();
	for (size_t i = 0; i < fCards.size(); i++) {
		if (_Matches(*fCards[i]))
			fVisible.push_back(i);
	}
	std::stable_sort(fVisible.begin(), fVisible.end(), CardOrder(fCards, fSort));

	int32 columns = _Columns();
	int32 rows = (static_cast<int32>(fVisible.size()) + columns - 1) / columns;
	float content = 2 * kMargin + rows * (kCardHeight + kGap) - kGap;
	BScrollBar* bar = ScrollBar(B_VERTICAL);
	if (bar != NULL) {
		float range = std::max(0.0f, content - Bounds().Height());
		bar->SetRange(0, range);
		bar->SetProportion(content > 0 ? Bounds().Height() / content : 1);
		bar->SetSteps(24, Bounds().Height() - 24);
	}
	Invalidate();
}


float
CardsView::_DrawPill(float right, float top, const char* label, rgb_color color, const BFont& font)
{
	float width = font.StringWidth(label) + 16;
	BRect pill(right - width, top, right, top + 18);
	SetFont(&font);
	SetHighColor(color.red, color.green, color.blue, 40);
	FillRoundRect(pill, 9, 9);
	SetHighColor(color.red, color.green, color.blue, 110);
	StrokeRoundRect(pill, 9, 9);
	SetHighColor(color);
	font_height height;
	font.GetHeight(&height);
	DrawString(label, BPoint(pill.left + 8, top + 9 + (height.ascent - height.descent) / 2));
	return pill.left;
}


void
CardsView::_DrawCard(const Card& card, BRect frame)
{
	rgb_color background = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	bool dark = IsDark(background);
	rgb_color dim = tint_color(text, dark ? B_DARKEN_1_TINT : B_LIGHTEN_1_TINT);
	rgb_color surface = Surface(background, 0.05f);
	bool open = card.state == kCardIdle || card.state == kCardFailed;

	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	SetHighColor(surface);
	FillRoundRect(frame, kCardRadius, kCardRadius);
	SetHighColor(Surface(background, 0.12f));
	StrokeRoundRect(frame, kCardRadius, kCardRadius);

	BFont small(be_plain_font);
	small.SetSize(be_plain_font->Size() * 0.9f);

	if (open) {
		BRect box = _BoxFrame(frame);
		if (card.selected) {
			SetHighColor(accent);
			FillRoundRect(box, 3, 3);
			SetHighColor(make_color(40, 30, 10));
			SetPenSize(2);
			StrokeLine(BPoint(box.left + 4, box.top + 8), BPoint(box.left + 7, box.top + 11));
			StrokeLine(BPoint(box.left + 7, box.top + 11), BPoint(box.right - 3, box.top + 4));
			SetPenSize(1);
		} else {
			SetHighColor(dim);
			StrokeRoundRect(box, 3, 3);
		}
	}

	BRect tile(frame.left + 38, frame.top + 12, frame.left + 82, frame.top + 56);
	SetHighColor(Surface(surface, 0.08f));
	FillRoundRect(tile, kTileRadius, kTileRadius);
	if (card.icon != NULL)
		DrawBitmap(card.icon, BPoint(tile.left + 6, tile.top + 6));
	else {
		SetHighColor(dim);
		StrokeRoundRect(BRect(tile.left + 10, tile.top + 12, tile.right - 10,
			tile.bottom - 10), 2, 2);
	}

	// the label in the corner: a restart warning, or the kind of package
	float badgeLeft = frame.right - 12;
	if (card.item.needsRestart) {
		badgeLeft = _DrawPill(frame.right - 12, frame.top + 12, "Restart needed",
			ui_color(B_FAILURE_COLOR), small);
	} else if (strlen(BadgeName(card.item.kind)) > 0) {
		badgeLeft = _DrawPill(frame.right - 12, frame.top + 12, BadgeName(card.item.kind),
			dim, small);
	}

	float textLeft = tile.right + 10;
	float textWidth = badgeLeft - textLeft - 8;
	BFont bold(be_bold_font);
	SetFont(&bold);
	SetHighColor(text);
	BString name = card.item.name;
	bold.TruncateString(&name, B_TRUNCATE_END, textWidth);
	DrawString(name.String(), BPoint(textLeft, frame.top + 30));

	SetFont(&small);
	SetHighColor(dim);
	BString repository = card.item.repository;
	small.TruncateString(&repository, B_TRUNCATE_END, textWidth);
	DrawString(repository.String(), BPoint(textLeft, frame.top + 48));

	// the version change in a pill of its own
	BRect version(frame.left + 12, frame.top + 64, frame.right - 12, frame.top + 84);
	SetHighColor(Surface(surface, 0.08f));
	FillRoundRect(version, 10, 10);
	BString versions = card.item.oldVersion;
	versions << " \xe2\x86\x92 " << card.item.newVersion;
	small.TruncateString(&versions, B_TRUNCATE_MIDDLE, version.Width() - 20);
	SetHighColor(text);
	DrawString(versions.String(), BPoint(version.left + 10, version.top + 14));

	SetHighColor(dim);
	std::vector<BString> lines;
	WrapText(small, card.item.summary, frame.Width() - 24, 2, lines);
	for (size_t i = 0; i < lines.size(); i++)
		DrawString(lines[i].String(), BPoint(frame.left + 12, frame.top + 102 + i * 14));

	BRect button = _ButtonFrame(frame);
	SetFont(be_plain_font);
	font_height height;
	be_plain_font->GetHeight(&height);
	float baseline = button.top + (button.Height() + height.ascent - height.descent) / 2;
	const char* label = "Update";
	rgb_color labelColor = accent;
	bool drawButton = false;
	switch (card.state) {
		case kCardIdle:
			drawButton = true;
			break;
		case kCardFailed:
			label = "Retry";
			labelColor = ui_color(B_FAILURE_COLOR);
			drawButton = true;
			break;
		case kCardQueued:
			label = "Waiting" B_UTF8_ELLIPSIS;
			labelColor = dim;
			break;
		case kCardDownloaded:
			label = "Installing" B_UTF8_ELLIPSIS;
			labelColor = dim;
			break;
		case kCardInstalled:
			label = "Installed";
			labelColor = ui_color(B_SUCCESS_COLOR);
			break;
	}
	float labelWidth = be_plain_font->StringWidth(label);
	if (drawButton) {
		// the primary button: a faint amber fill and an amber outline
		SetHighColor(labelColor.red, labelColor.green, labelColor.blue, 30);
		FillRoundRect(button, kButtonRadius, kButtonRadius);
		SetHighColor(labelColor);
		StrokeRoundRect(button, kButtonRadius, kButtonRadius);
		DrawString(label, BPoint(button.left + (button.Width() - labelWidth) / 2, baseline));
	} else {
		SetHighColor(labelColor);
		DrawString(label, BPoint(button.right - labelWidth, baseline));
	}
}
