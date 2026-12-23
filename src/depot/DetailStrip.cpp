/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "DetailStrip.h"

#include <stdio.h>

#include <Bitmap.h>
#include <Button.h>
#include <Font.h>

#include "DepotDrawing.h"
#include "IconArchive.h"
#include "PackageCatalog.h"
#include "PackageFilter.h"


static const float kStripHeight = 92;
static const float kTileSize = 60;
static const float kTileRadius = 6;
static const int32 kIconSize = 44;
static const float kPadding = 18;


DetailStrip::DetailStrip()
	:
	BView("detail", B_WILL_DRAW | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE),
	fCatalog(NULL),
	fIcons(NULL),
	fInstalled(NULL),
	fPackage(-1),
	fIcon(NULL),
	fInstall(NULL)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetExplicitMinSize(BSize(B_SIZE_UNSET, kStripHeight));
	SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, kStripHeight));
	SetExplicitPreferredSize(BSize(B_SIZE_UNSET, kStripHeight));

	// installing comes with the next step; the button is here so the strip is as designed
	fInstall = new BButton("install", "Install", NULL);
	fInstall->SetEnabled(false);
	AddChild(fInstall);
}


DetailStrip::~DetailStrip()
{
	delete fIcon;
}


void
DetailStrip::SetSource(const PackageCatalog* catalog, const IconArchive* icons,
	const std::set<BString>* installed)
{
	fCatalog = catalog;
	fIcons = icons;
	fInstalled = installed;
	Show(-1);
}


void
DetailStrip::Show(int32 packageIndex)
{
	fPackage = packageIndex;
	delete fIcon;
	fIcon = NULL;
	if (fPackage >= 0 && fCatalog != NULL && fIcons != NULL)
		fIcon = fIcons->CreateIcon(fCatalog->PackageAt(fPackage).name.String(), kIconSize);
	fInstall->SetEnabled(false);
	Invalidate();
}


void
DetailStrip::AttachedToWindow()
{
	_PlaceButton();
}


void
DetailStrip::FrameResized(float width, float height)
{
	_PlaceButton();
}


void
DetailStrip::_PlaceButton()
{
	fInstall->ResizeToPreferred();
	fInstall->MoveTo(Bounds().right - kPadding - fInstall->Bounds().Width(),
		(Bounds().Height() - fInstall->Bounds().Height()) / 2);
}


void
DetailStrip::Draw(BRect updateRect)
{
	rgb_color background = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	rgb_color dim = tint_color(text, background.Brightness() < 127 ? B_DARKEN_1_TINT
		: B_LIGHTEN_1_TINT);

	SetLowColor(Surface(background, 4));
	FillRect(updateRect, B_SOLID_LOW);
	SetHighColor(Surface(background, 12));
	StrokeLine(BPoint(0, 0), BPoint(Bounds().right, 0));

	if (fPackage < 0 || fCatalog == NULL)
		return;
	const DepotPackage& package = fCatalog->PackageAt(fPackage);

	BRect tile(kPadding, (Bounds().Height() + 1 - kTileSize) / 2, kPadding + kTileSize - 1, 0);
	tile.bottom = tile.top + kTileSize - 1;
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	SetHighColor(Surface(background, 12));
	FillRoundRect(tile, kTileRadius, kTileRadius);
	if (fIcon != NULL) {
		DrawBitmap(fIcon, BPoint(tile.left + (kTileSize - kIconSize) / 2,
			tile.top + (kTileSize - kIconSize) / 2));
	}

	float left = tile.right + 16;
	float right = fInstall->Frame().left - 16;
	BFont title(be_bold_font);
	title.SetSize(be_plain_font->Size() * 1.25f);
	SetFont(&title);
	SetHighColor(text);
	BString name = package.title;
	title.TruncateString(&name, B_TRUNCATE_END, right - left);
	DrawString(name.String(), BPoint(left, tile.top + 16));

	BFont small(be_plain_font);
	small.SetSize(be_plain_font->Size() * 0.9f);
	SetFont(&small);
	SetHighColor(dim);
	BString summary = package.summary;
	small.TruncateString(&summary, B_TRUNCATE_END, right - left);
	DrawString(summary.String(), BPoint(left, tile.top + 34));

	// version, size, category and rating, in the fixed face
	BFont fixed(be_fixed_font);
	fixed.SetSize(be_plain_font->Size() * 0.85f);
	SetFont(&fixed);
	BString facts(package.version);
	if (package.size > 0) {
		char size[32];
		if (package.size >= 1024 * 1024)
			snprintf(size, sizeof(size), "%.1f MiB", package.size / (1024.0 * 1024.0));
		else
			snprintf(size, sizeof(size), "%.0f KiB", package.size / 1024.0);
		facts << "   " << size;
	}
	if (package.category.Length() > 0)
		facts << "   " << CategoryTitle(package.category.String());
	DrawString(facts.String(), BPoint(left, tile.top + 54));

	if (package.ratingCount > 0) {
		float factsWidth = fixed.StringWidth(facts.String());
		float starsLeft = left + factsWidth + 16;
		DrawStars(this, BPoint(starsLeft, tile.top + 44), package.rating, accent, dim);
	}
}
