/*
 * Copyright 2026, Nocturne. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "DiscoverPackagesView.h"

#include <algorithm>

#include <Bitmap.h>
#include <ControlLook.h>
#include <Font.h>
#include <ScrollBar.h>
#include <Window.h>

#include "BitmapHolder.h"
#include "HaikuDepotConstants.h"
#include "LocaleUtils.h"
#include "PackageUtils.h"
#include "RatingUtils.h"


static const float kPadding = 24;
static const float kGap = 14;
static const float kHeroIconTile = 96;
static const float kCardIconTile = 56;
static const float kMinimumCardWidth = 250;
static const float kCardHeight = 84;


DiscoverPackagesView::DiscoverPackagesView(Model& model)
	:
	BView("discover packages view", B_WILL_DRAW | B_FRAME_EVENTS),
	fModel(model),
	fSelectedIndex(-1),
	fTitleFont(be_bold_font),
	fHeroFont(be_bold_font),
	fSmallFont(be_plain_font),
	fHeroHeight(0),
	fCardWidth(kMinimumCardWidth),
	fCardHeight(kCardHeight),
	fColumns(1),
	fContentHeight(0)
{
	fHeroFont.SetSize(ceilf(be_plain_font->Size() * 2.0f));
	fSmallFont.SetSize(ceilf(be_plain_font->Size() * 0.9f));
	_UpdateMetrics();
}


DiscoverPackagesView::~DiscoverPackagesView()
{
}


void
DiscoverPackagesView::AttachedToWindow()
{
	BView::AttachedToWindow();
	SetViewUIColor(B_LIST_BACKGROUND_COLOR);
	SetLowUIColor(B_LIST_BACKGROUND_COLOR);
}


// The first package in the list is the hero, the rest are cards. Index 0 is the hero.
void
DiscoverPackagesView::_UpdateMetrics()
{
	float width = Bounds().Width();
	float room = width - 2 * kPadding;
	if (room < kMinimumCardWidth)
		room = kMinimumCardWidth;

	fColumns = static_cast<int32>((room + kGap) / (kMinimumCardWidth + kGap));
	if (fColumns < 1)
		fColumns = 1;
	fCardWidth = (room - (fColumns - 1) * kGap) / fColumns;

	int32 count = static_cast<int32>(fPackages.size());
	fHeroHeight = count > 0 ? 190 : 0;
	float height = kPadding;
	if (count > 0)
		height += fHeroHeight + kGap;
	if (count > 1) {
		int32 rows = (count - 1 + fColumns - 1) / fColumns;
		height += 28 + rows * (fCardHeight + kGap);
	}
	fContentHeight = height + kPadding - kGap;
}


void
DiscoverPackagesView::FrameResized(float width, float height)
{
	BView::FrameResized(width, height);
	_UpdateMetrics();
	BScrollBar* scrollBar = ScrollBar(B_VERTICAL);
	if (scrollBar != NULL)
		scrollBar->SetSteps(kCardHeight / 2, height);
	Invalidate();
}


BSize
DiscoverPackagesView::PreferredSize()
{
	return BSize(B_SIZE_UNLIMITED, fContentHeight);
}


void
DiscoverPackagesView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case B_COLORS_UPDATED:
			Invalidate();
			break;

		default:
			BView::MessageReceived(message);
			break;
	}
}


// #pragma mark - geometry


BRect
DiscoverPackagesView::_RectOfIndex(int32 index) const
{
	if (index < 0 || index >= static_cast<int32>(fPackages.size()))
		return BRect(0, 0, 0, 0);

	float left = kPadding;
	float width = Bounds().Width() - 2 * kPadding;
	if (index == 0)
		return BRect(left, kPadding, left + width, kPadding + fHeroHeight);

	int32 cell = index - 1;
	float top = kPadding + fHeroHeight + kGap + 28;
	top += (cell / fColumns) * (fCardHeight + kGap);
	left += (cell % fColumns) * (fCardWidth + kGap);
	return BRect(left, top, left + fCardWidth, top + fCardHeight);
}


int32
DiscoverPackagesView::_IndexOfPoint(BPoint where) const
{
	for (int32 i = 0; i < static_cast<int32>(fPackages.size()); i++) {
		if (_RectOfIndex(i).Contains(where))
			return i;
	}
	return -1;
}


// #pragma mark - events


void
DiscoverPackagesView::MouseDown(BPoint where)
{
	if (!Window()->IsActive() || IsHidden())
		return;
	_MessageSelectIndex(_IndexOfPoint(where));
	MakeFocus();
}


void
DiscoverPackagesView::KeyDown(const char* bytes, int32 numBytes)
{
	int32 count = static_cast<int32>(fPackages.size());
	int32 current = fSelectedIndex;
	switch (bytes[0]) {
		case B_RIGHT_ARROW:
			if (current >= 0 && current < count - 1)
				_MessageSelectIndex(current + 1);
			break;

		case B_LEFT_ARROW:
			if (current > 0)
				_MessageSelectIndex(current - 1);
			break;

		case B_DOWN_ARROW:
			if (current == 0 && count > 1)
				_MessageSelectIndex(1);
			else if (current > 0 && current + fColumns < count)
				_MessageSelectIndex(current + fColumns);
			break;

		case B_UP_ARROW:
			if (current > fColumns)
				_MessageSelectIndex(current - fColumns);
			else if (current > 0)
				_MessageSelectIndex(0);
			break;

		default:
			BView::KeyDown(bytes, numBytes);
			break;
	}
}


void
DiscoverPackagesView::_MessageSelectIndex(int32 index) const
{
	if (index >= 0 && index < static_cast<int32>(fPackages.size()))
		fModel.SetSelectedPackage(fPackages[index]);
}


// #pragma mark - the list of packages


bool
DiscoverPackagesView::_IsPackageBefore(const PackageInfoRef& packageA,
	const PackageInfoRef& packageB)
{
	uint32 prominenceA = 0;
	uint32 prominenceB = 0;

	PackageClassificationInfoRef classificationA = packageA->PackageClassificationInfo();
	PackageClassificationInfoRef classificationB = packageB->PackageClassificationInfo();
	if (classificationA.IsSet())
		prominenceA = classificationA->Prominence();
	if (classificationB.IsSet())
		prominenceB = classificationB->Prominence();

	int compare = static_cast<int>(prominenceA) - static_cast<int>(prominenceB);
	if (compare == 0) {
		BString titleA;
		BString titleB;
		PackageUtils::Title(packageA, titleA);
		PackageUtils::Title(packageB, titleB);
		compare = titleA.ICompare(titleB);
	}
	if (compare == 0)
		compare = packageA->Name().Compare(packageB->Name());
	return compare < 0;
}


int32
DiscoverPackagesView::_IndexOfPackage(const PackageInfoRef& package) const
{
	if (!package.IsSet())
		return -1;

	std::vector<PackageInfoRef>::const_iterator it
		= std::lower_bound(fPackages.begin(), fPackages.end(), package, &_IsPackageBefore);
	if (it == fPackages.end() || (*it)->Name() != package->Name())
		return -1;
	return it - fPackages.begin();
}


bool
DiscoverPackagesView::IsEmpty() const
{
	return fPackages.empty();
}


void
DiscoverPackagesView::_InvalidateFromIndex(int32 index)
{
	// a package moving in or out of the list moves everything behind it
	if (index != -1) {
		_UpdateMetrics();
		Invalidate();
	}
}


void
DiscoverPackagesView::RetainPackages(const std::vector<PackageInfoRef>& packages)
{
	PackageInfoRef selectedPackage;
	if (fSelectedIndex >= 0 && fSelectedIndex < static_cast<int32>(fPackages.size()))
		selectedPackage = fPackages[fSelectedIndex];

	bool same = packages.size() == fPackages.size();
	for (size_t i = 0; same && i < packages.size(); i++)
		same = packages[i] == fPackages[i];

	fPackages = packages;
	if (!same)
		_InvalidateFromIndex(0);
	SelectPackage(selectedPackage);
}


void
DiscoverPackagesView::AddRemovePackages(const std::vector<PackageInfoRef>& addedPackages,
	const std::vector<PackageInfoRef>& removedPackages)
{
	bool changed = false;

	for (size_t i = 0; i < addedPackages.size(); i++) {
		const PackageInfoRef& package = addedPackages[i];
		std::vector<PackageInfoRef>::iterator at
			= std::lower_bound(fPackages.begin(), fPackages.end(), package, &_IsPackageBefore);
		if (at != fPackages.end() && package->Name() == (*at)->Name())
			continue;
		int32 index = at - fPackages.begin();
		if (fSelectedIndex >= index)
			fSelectedIndex++;
		fPackages.insert(at, package);
		changed = true;
	}

	for (size_t i = 0; i < removedPackages.size(); i++) {
		int32 index = _IndexOfPackage(removedPackages[i]);
		if (index < 0)
			continue;
		if (fSelectedIndex == index)
			fSelectedIndex = -1;
		else if (fSelectedIndex > index)
			fSelectedIndex--;
		fPackages.erase(fPackages.begin() + index);
		changed = true;
	}

	if (changed)
		_InvalidateFromIndex(0);
}


void
DiscoverPackagesView::Clear()
{
	fPackages.clear();
	fSelectedIndex = -1;
	_UpdateMetrics();
	Invalidate();
}


void
DiscoverPackagesView::HandlePackagesChanged(const std::vector<PackageInfoChangeEvent>& events)
{
	for (size_t i = 0; i < events.size(); i++) {
		const PackageInfoRef package = events[i].Package();
		if (!package.IsSet() || events[i].Changes() == 0)
			continue;
		int32 index = _IndexOfPackage(package);
		if (index >= 0) {
			fPackages[index] = package;
			Invalidate(_RectOfIndex(index));
		}
	}
}


// #pragma mark - selection


void
DiscoverPackagesView::SelectPackage(const PackageInfoRef& package)
{
	_SelectIndex(_IndexOfPackage(package));
}


float
DiscoverPackagesView::TopOfPackage(const PackageInfoRef& package)
{
	int32 index = _IndexOfPackage(package);
	if (index < 0)
		return B_SIZE_UNSET;
	return _RectOfIndex(index).top;
}


void
DiscoverPackagesView::_SelectIndex(int32 index)
{
	if (index == fSelectedIndex)
		return;

	int32 previous = fSelectedIndex;
	fSelectedIndex = index;
	if (fSelectedIndex >= 0)
		Invalidate(_RectOfIndex(fSelectedIndex).InsetByCopy(-3, -3));
	if (previous >= 0)
		Invalidate(_RectOfIndex(previous).InsetByCopy(-3, -3));
	_EnsureIndexVisible(index);
}


void
DiscoverPackagesView::_EnsureIndexVisible(int32 index)
{
	if (index < 0)
		return;

	BRect bounds = Bounds();
	BRect rect = _RectOfIndex(index);
	if (rect.top < bounds.top)
		ScrollTo(0, std::max(0.0f, rect.top - kGap));
	else if (rect.bottom > bounds.bottom)
		ScrollTo(0, rect.bottom + kGap - bounds.Height());
}


// #pragma mark - drawing


void
DiscoverPackagesView::Draw(BRect updateRect)
{
	SetDrawingMode(B_OP_COPY);
	SetHighUIColor(B_LIST_BACKGROUND_COLOR);
	FillRect(updateRect);

	int32 count = static_cast<int32>(fPackages.size());
	if (count == 0)
		return;

	_DrawHero(_RectOfIndex(0), fPackages[0], fSelectedIndex == 0);

	if (count > 1) {
		BRect first = _RectOfIndex(1);
		SetHighUIColor(B_LIST_ITEM_TEXT_COLOR);
		SetFont(&fTitleFont);
		DrawString("More featured packages", BPoint(kPadding, first.top - 10));
	}

	for (int32 i = 1; i < count; i++) {
		BRect rect = _RectOfIndex(i);
		if (rect.Intersects(updateRect))
			_DrawCard(rect, fPackages[i], i == fSelectedIndex);
	}
}


void
DiscoverPackagesView::_DrawText(const BString& text, BPoint where, float width, const BFont& font,
	rgb_color color)
{
	BString shown(text);
	font.TruncateString(&shown, B_TRUNCATE_END, width);
	SetDrawingMode(B_OP_COPY);
	SetHighColor(color);
	SetFont(&font);
	DrawString(shown, where);
}


void
DiscoverPackagesView::_DrawIcon(BRect rect, const PackageInfoRef& package)
{
	// the neutral tile under the icon, as in the dock
	SetHighColor(tint_color(ui_color(B_PANEL_BACKGROUND_COLOR), B_DARKEN_1_TINT));
	FillRoundRect(rect, 6, 6);

	PackageIconRepositoryRef repository = fModel.IconRepository();
	if (!repository.IsSet())
		return;

	float size = rect.Width() * 0.7f;
	BitmapHolderRef icon;
	if (repository->GetIcon(package->Name(), size, icon) != B_OK || !icon.IsSet())
		return;

	const BBitmap* bitmap = icon->Bitmap();
	if (bitmap == NULL || !bitmap->IsValid())
		return;

	BRect target(0, 0, size - 1, size - 1);
	target.OffsetTo(rect.left + (rect.Width() - size) / 2, rect.top + (rect.Height() - size) / 2);
	SetDrawingMode(B_OP_ALPHA);
	DrawBitmap(bitmap, bitmap->Bounds(), target, B_FILTER_BITMAP_BILINEAR);
	SetDrawingMode(B_OP_COPY);
}


void
DiscoverPackagesView::_DrawHero(BRect rect, const PackageInfoRef& package, bool selected)
{
	rgb_color textColor = ui_color(B_LIST_ITEM_TEXT_COLOR);
	rgb_color dimColor = tint_color(textColor, B_DISABLED_LABEL_TINT);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);

	SetHighColor(ui_color(B_PANEL_BACKGROUND_COLOR));
	FillRect(rect);
	SetHighColor(selected ? accent : ui_color(B_CONTROL_BORDER_COLOR));
	StrokeRect(rect);

	float left = rect.left + 28;
	float top = rect.top + 26;

	_DrawText("FEATURED", BPoint(left, top), rect.Width(), fSmallFont, accent);

	BRect tile(left, top + 14, left + kHeroIconTile - 1, top + 14 + kHeroIconTile - 1);
	_DrawIcon(tile, package);

	float textLeft = tile.right + 20;
	float textWidth = rect.right - textLeft - 28;
	font_height fontHeight;
	fHeroFont.GetHeight(&fontHeight);

	BString title;
	PackageUtils::TitleOrName(package, title);
	float baseline = tile.top + fontHeight.ascent + 4;
	_DrawText(title, BPoint(textLeft, baseline), textWidth, fHeroFont, textColor);

	BString summary;
	PackageUtils::Summary(package, summary);
	_DrawText(summary, BPoint(textLeft, baseline + 28), textWidth, fSmallFont, dimColor);

	BString meta = PackageUtils::PublisherName(package);
	PackageVersionRef version = PackageUtils::Version(package);
	if (version.IsSet()) {
		meta << "  \xC2\xB7  " << LocaleUtils::TimestampToDateString(version->CreateTimestamp());
	}
	_DrawText(meta, BPoint(textLeft, baseline + 50), textWidth, fSmallFont, dimColor);

	PackageUserRatingInfoRef ratingInfo = package->UserRatingInfo();
	if (ratingInfo.IsSet() && ratingInfo->Summary().IsSet())
		RatingUtils::Draw(this, BPoint(textLeft, baseline + 62),
			ratingInfo->Summary()->AverageRating());
}


void
DiscoverPackagesView::_DrawCard(BRect rect, const PackageInfoRef& package, bool selected)
{
	rgb_color textColor = ui_color(B_LIST_ITEM_TEXT_COLOR);
	rgb_color dimColor = tint_color(textColor, B_DISABLED_LABEL_TINT);

	SetHighColor(ui_color(B_PANEL_BACKGROUND_COLOR));
	FillRect(rect);
	SetHighColor(
		selected ? ui_color(B_CONTROL_HIGHLIGHT_COLOR) : ui_color(B_CONTROL_BORDER_COLOR));
	StrokeRect(rect);

	BRect tile(rect.left + 14, rect.top + 14, rect.left + 14 + kCardIconTile - 1,
		rect.top + 14 + kCardIconTile - 1);
	_DrawIcon(tile, package);

	float textLeft = tile.right + 12;
	float textWidth = rect.right - textLeft - 12;
	font_height fontHeight;
	fTitleFont.GetHeight(&fontHeight);

	BString title;
	PackageUtils::TitleOrName(package, title);
	float baseline = rect.top + 14 + fontHeight.ascent;
	_DrawText(title, BPoint(textLeft, baseline), textWidth, fTitleFont, textColor);

	BString summary;
	PackageUtils::Summary(package, summary);
	_DrawText(summary, BPoint(textLeft, baseline + 20), textWidth, fSmallFont, dimColor);

	PackageUserRatingInfoRef ratingInfo = package->UserRatingInfo();
	if (ratingInfo.IsSet() && ratingInfo->Summary().IsSet())
		RatingUtils::Draw(this, BPoint(textLeft, baseline + 28),
			ratingInfo->Summary()->AverageRating());
}
