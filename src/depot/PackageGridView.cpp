/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "PackageGridView.h"

#include <algorithm>
#include <stdio.h>

#include <Bitmap.h>
#include <Font.h>
#include <Message.h>
#include <ScrollBar.h>
#include <Window.h>

#include "DepotDefs.h"
#include "DepotDrawing.h"
#include "DetailStrip.h"
#include "IconArchive.h"
#include "PackageCatalog.h"


static const float kMargin = 16;
static const float kGap = 12;
static const float kCardMinWidth = 320;
static const float kCardHeight = 88;
static const float kCardRadius = 8;
static const float kTileSize = 52;
static const float kTileRadius = 6;
static const int32 kIconSize = 40;


PackageGridView::PackageGridView()
	:
	BView("grid", B_WILL_DRAW | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE | B_NAVIGABLE),
	fCatalog(NULL),
	fIcons(NULL),
	fInstalled(NULL),
	fSelected(-1),
	fMoving(false),
	fOverlay(NULL)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
}


PackageGridView::~PackageGridView()
{
	_ClearIcons();
}


void
PackageGridView::SetSource(const PackageCatalog* catalog, const IconArchive* icons,
	const std::set<BString>* installed)
{
	_ClearIcons();
	fCatalog = catalog;
	fIcons = icons;
	fInstalled = installed;
	fResults.clear();
	fSelected = -1;
}


void
PackageGridView::SetOverlay(BView* overlay)
{
	fOverlay = overlay;
	AddChild(fOverlay);
	PlaceOverlay();
}


// A child of a scrolled view moves with the content, so it is put back at the bottom of what is
// seen after each scroll and resize.
void
PackageGridView::PlaceOverlay()
{
	if (fOverlay == NULL)
		return;
	BRect bounds = Bounds();
	BRect frame = fOverlay->Frame();
	fOverlay->MoveTo(bounds.left, bounds.bottom - frame.Height());
	fOverlay->ResizeTo(bounds.Width(), frame.Height());
}


void
PackageGridView::SetResults(const std::vector<int32>& results)
{
	fResults = results;
	// the pick stays when the package is still listed, and is the first card otherwise
	if (_SelectedSlot() < 0)
		fSelected = fResults.empty() ? -1 : fResults[0];
	fMoving = true;
	ScrollTo(0, 0);
	_Layout();
	fMoving = false;
	Invalidate();
	if (Window() != NULL) {
		// not a pick of the user: the details stay as they are, folded or not
		BMessage message(kMsgSelect);
		message.AddInt32("package", fSelected);
		message.AddBool("user", false);
		Window()->PostMessage(&message);
	}
}


void
PackageGridView::SetMessage(const char* text)
{
	fMessage = text;
	Invalidate();
}


int32
PackageGridView::Selected() const
{
	return fSelected;
}


void
PackageGridView::AttachedToWindow()
{
	_Layout();
}


void
PackageGridView::FrameResized(float width, float height)
{
	_Layout();
	PlaceOverlay();
}


int32
PackageGridView::_Columns() const
{
	return std::max(static_cast<int32>(1),
		static_cast<int32>((Bounds().Width() - 2 * kMargin + kGap) / (kCardMinWidth + kGap)));
}


float
PackageGridView::_CardWidth() const
{
	int32 columns = _Columns();
	return (Bounds().Width() - 2 * kMargin - kGap * (columns - 1)) / columns;
}


BRect
PackageGridView::_CardFrame(int32 slot) const
{
	int32 columns = _Columns();
	float left = kMargin + (slot % columns) * (_CardWidth() + kGap);
	float top = kMargin + (slot / columns) * (kCardHeight + kGap);
	return BRect(left, top, left + _CardWidth() - 1, top + kCardHeight - 1);
}


int32
PackageGridView::_SlotAt(BPoint where) const
{
	for (int32 slot = 0; slot < static_cast<int32>(fResults.size()); slot++) {
		if (_CardFrame(slot).Contains(where))
			return slot;
	}
	return -1;
}


int32
PackageGridView::_SelectedSlot() const
{
	for (int32 slot = 0; slot < static_cast<int32>(fResults.size()); slot++) {
		if (fResults[slot] == fSelected)
			return slot;
	}
	return -1;
}


void
PackageGridView::_Select(int32 slot)
{
	if (slot < 0 || slot >= static_cast<int32>(fResults.size()))
		return;
	int32 old = _SelectedSlot();
	fSelected = fResults[slot];
	if (old >= 0)
		Invalidate(_CardFrame(old).InsetByCopy(-3, -3));
	Invalidate(_CardFrame(slot).InsetByCopy(-3, -3));

	// bring the card into view
	BRect frame = _CardFrame(slot);
	BRect visible = Bounds();
	// the open strip floats over the bottom of the view
	visible.bottom -= kDetailOpenHeight;
	fMoving = true;
	if (frame.top < visible.top)
		ScrollTo(0, frame.top - kMargin);
	else if (frame.bottom > visible.bottom)
		ScrollTo(0, frame.bottom - visible.Height() + kMargin);
	fMoving = false;

	BMessage message(kMsgSelect);
	message.AddInt32("package", fSelected);
	message.AddBool("user", true);
	Window()->PostMessage(&message);
}


// Scrolling by the wheel or the scroll bar folds the details strip, so the cards get the room.
void
PackageGridView::ScrollTo(BPoint where)
{
	BPoint before = Bounds().LeftTop();
	BView::ScrollTo(where);
	// scrolling copies the pixels, with the strip that floats over them: draw it all again
	PlaceOverlay();
	Invalidate();
	if (!fMoving && Window() != NULL && Bounds().LeftTop() != before)
		Window()->PostMessage(kMsgFold);
}


void
PackageGridView::_Layout()
{
	BScrollBar* bar = ScrollBar(B_VERTICAL);
	if (bar == NULL)
		return;
	// the bar may move the view when the range gets smaller: that is not the user
	fMoving = true;
	int32 columns = _Columns();
	int32 rows = (static_cast<int32>(fResults.size()) + columns - 1) / columns;
	// room under the last row for the strip that floats over the bottom
	float content = rows > 0 ? 2 * kMargin + rows * kCardHeight + (rows - 1) * kGap
		+ kDetailOpenHeight : 0;
	float height = Bounds().Height();
	float range = std::max(0.0f, content - height);
	bar->SetRange(0, range);
	if (content > 0)
		bar->SetProportion(std::min(1.0f, height / content));
	bar->SetSteps(kCardHeight / 2, height - kCardHeight);
	fMoving = false;
}


BBitmap*
PackageGridView::_IconFor(int32 packageIndex)
{
	if (fIcons == NULL || fCatalog == NULL)
		return NULL;
	std::map<int32, BBitmap*>::iterator found = fIconCache.find(packageIndex);
	if (found != fIconCache.end())
		return found->second;
	BBitmap* icon = fIcons->CreateIcon(fCatalog->PackageAt(packageIndex).name.String(),
		kIconSize);
	fIconCache[packageIndex] = icon;
	return icon;
}


void
PackageGridView::_ClearIcons()
{
	for (std::map<int32, BBitmap*>::iterator it = fIconCache.begin(); it != fIconCache.end();
			++it)
		delete it->second;
	fIconCache.clear();
}


void
PackageGridView::Draw(BRect updateRect)
{
	rgb_color background = ui_color(B_PANEL_BACKGROUND_COLOR);
	SetLowColor(background);
	FillRect(updateRect, B_SOLID_LOW);

	if (fResults.empty()) {
		if (fMessage.Length() > 0) {
			SetHighColor(tint_color(ui_color(B_PANEL_TEXT_COLOR), B_DARKEN_1_TINT));
			float width = be_plain_font->StringWidth(fMessage.String());
			DrawString(fMessage.String(), BPoint((Bounds().Width() - width) / 2,
				Bounds().Height() / 3));
		}
		return;
	}
	for (int32 slot = 0; slot < static_cast<int32>(fResults.size()); slot++) {
		BRect frame = _CardFrame(slot);
		if (frame.Intersects(updateRect))
			_DrawCard(slot, frame);
	}
}


void
PackageGridView::_DrawCard(int32 slot, BRect frame)
{
	const DepotPackage& package = fCatalog->PackageAt(fResults[slot]);
	rgb_color background = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	rgb_color dim = tint_color(text, background.Brightness() < 127 ? B_DARKEN_1_TINT
		: B_LIGHTEN_1_TINT);
	bool selected = fResults[slot] == fSelected;
	bool installed = fInstalled != NULL && fInstalled->count(package.name) != 0;

	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	SetHighColor(Surface(background, selected ? 8 : 5));
	FillRoundRect(frame, kCardRadius, kCardRadius);
	if (selected) {
		SetHighColor(accent);
		SetPenSize(2);
		StrokeRoundRect(frame.InsetByCopy(1, 1), kCardRadius, kCardRadius);
		SetPenSize(1);
	} else {
		SetHighColor(Surface(background, 12));
		StrokeRoundRect(frame, kCardRadius, kCardRadius);
	}

	BRect tile(frame.left + 16, frame.top + (frame.Height() + 1 - kTileSize) / 2,
		frame.left + 15 + kTileSize, 0);
	tile.bottom = tile.top + kTileSize - 1;
	SetHighColor(Surface(background, 12));
	FillRoundRect(tile, kTileRadius, kTileRadius);
	BBitmap* icon = _IconFor(fResults[slot]);
	if (icon != NULL) {
		DrawBitmap(icon, BPoint(tile.left + (kTileSize - kIconSize) / 2,
			tile.top + (kTileSize - kIconSize) / 2));
	} else {
		// a letter stands in for a package without an icon
		BFont large(be_bold_font);
		large.SetSize(be_plain_font->Size() * 1.6f);
		SetFont(&large);
		SetHighColor(accent);
		BString letter;
		letter.SetTo(package.title.String(), 1);
		letter.ToUpper();
		font_height height;
		large.GetHeight(&height);
		DrawString(letter.String(), BPoint(tile.left + (kTileSize - large.StringWidth(
			letter.String())) / 2, tile.top + (kTileSize + height.ascent - height.descent) / 2));
	}

	float textLeft = tile.right + 14;
	float textWidth = frame.right - textLeft - 14;
	BFont small(be_plain_font);
	small.SetSize(be_plain_font->Size() * 0.9f);

	if (installed) {
		const char* label = "Installed";
		float width = small.StringWidth(label);
		SetFont(&small);
		SetHighColor(ui_color(B_SUCCESS_COLOR));
		DrawString(label, BPoint(frame.right - 14 - width, frame.top + 24));
		textWidth -= width + 8;
	}

	SetFont(be_bold_font);
	SetHighColor(text);
	BString title = package.title;
	be_bold_font->TruncateString(&title, B_TRUNCATE_END, textWidth);
	DrawString(title.String(), BPoint(textLeft, frame.top + 28));

	SetFont(&small);
	SetHighColor(dim);
	BString summary = package.summary;
	small.TruncateString(&summary, B_TRUNCATE_END, frame.right - textLeft - 14);
	DrawString(summary.String(), BPoint(textLeft, frame.top + 47));

	if (package.ratingCount > 0) {
		float width = DrawStars(this, BPoint(textLeft, frame.top + 56), package.rating, accent,
			dim);
		BFont fixed(be_fixed_font);
		fixed.SetSize(be_plain_font->Size() * 0.85f);
		SetFont(&fixed);
		SetHighColor(dim);
		char rating[32];
		snprintf(rating, sizeof(rating), "%.1f (%d)", package.rating,
			static_cast<int>(package.ratingCount));
		DrawString(rating, BPoint(textLeft + width + 8, frame.top + 66));
	} else {
		SetHighColor(dim);
		SetFont(&small);
		DrawString("No ratings yet", BPoint(textLeft, frame.top + 66));
	}
	SetFont(be_plain_font);
}


void
PackageGridView::MouseDown(BPoint where)
{
	MakeFocus(true);
	_Select(_SlotAt(where));
}


void
PackageGridView::KeyDown(const char* bytes, int32 numBytes)
{
	int32 slot = _SelectedSlot();
	if (slot < 0 || numBytes < 1) {
		BView::KeyDown(bytes, numBytes);
		return;
	}
	int32 columns = _Columns();
	switch (bytes[0]) {
		case B_LEFT_ARROW:
			_Select(slot - 1);
			break;

		case B_RIGHT_ARROW:
			_Select(slot + 1);
			break;

		case B_UP_ARROW:
			_Select(slot - columns);
			break;

		case B_DOWN_ARROW:
			_Select(slot + columns);
			break;

		default:
			BView::KeyDown(bytes, numBytes);
			break;
	}
}
