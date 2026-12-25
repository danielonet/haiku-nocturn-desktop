/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "DetailStrip.h"

#include <algorithm>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include <Bitmap.h>
#include <Button.h>
#include <Font.h>
#include <ScrollView.h>
#include <TextView.h>
#include <Window.h>

#include "DepotDefs.h"
#include "DepotDrawing.h"
#include "IconArchive.h"
#include "PackageCatalog.h"
#include "PackageFilter.h"


static const float kStripHeight = kDetailOpenHeight;
static const float kFoldedHeight = kDetailFoldedHeight;
// the corner that folds the strip, and the icon of the slim line
static const float kFoldSize = 28;
static const float kFoldedIconSize = 28;
static const float kTileSize = 72;
static const float kTileRadius = 8;
static const int32 kIconSize = 52;
static const float kPadding = 18;
// where the description starts, below the top of the tile
static const float kDescriptionTop = 50;
static const float kFactsWidth = 250;
static const float kFactLabelWidth = 72;
static const float kFactHeight = 17;
static const float kRatingWidth = 150;
// the facts and the rating are left out when the strip is narrower than this
static const float kNarrowWidth = 620;


DetailStrip::DetailStrip(BRect frame)
	:
	BView(frame, "detail", B_FOLLOW_NONE,
		B_WILL_DRAW | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE),
	fCatalog(NULL),
	fIcons(NULL),
	fInstalled(NULL),
	fPackage(-1),
	fIcon(NULL),
	fFolded(true),
	fBusy(false),
	fRemoving(false),
	fInstall(NULL),
	fDetails(NULL),
	fDescription(NULL),
	fDescriptionScroll(NULL)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);

	// installing comes with the next step; the button is here so the strip is as designed
	fInstall = new BButton("install", "Install", new BMessage(kMsgInstall));
	fInstall->SetEnabled(false);
	AddChild(fInstall);
	fDetails = new BButton("details", "Details", new BMessage(kMsgDetails));
	fDetails->SetEnabled(false);
	AddChild(fDetails);

	// the description has a scroll bar of its own for when it is longer than the room
	fDescription = new BTextView("description", B_WILL_DRAW | B_FRAME_EVENTS);
	fDescription->MakeEditable(false);
	fDescription->SetWordWrap(true);
	fDescription->SetInsets(0, 0, 0, 0);
	fDescriptionScroll = new BScrollView("descriptionScroll", fDescription, 0, false, true,
		B_NO_BORDER);
	AddChild(fDescriptionScroll);
	// it starts as the slim line
	fDescriptionScroll->Hide();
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
	UpdateInstallButton();
	fDescription->SetText(fPackage >= 0 && fCatalog != NULL
		? fCatalog->PackageAt(fPackage).description.String() : "");
	fDescription->ScrollTo(0, 0);
	Invalidate();
}


int32
DetailStrip::PackageIndex() const
{
	return fPackage;
}


void
DetailStrip::SetBusy(bool busy, bool removing)
{
	fBusy = busy;
	fRemoving = removing;
	UpdateInstallButton();
}


// On when a package is picked and nothing is being installed or removed: Install for one that is
// not installed, Uninstall for one that is.
void
DetailStrip::UpdateInstallButton()
{
	bool installed = fPackage >= 0 && fCatalog != NULL && fInstalled != NULL
		&& fInstalled->count(fCatalog->PackageAt(fPackage).name) != 0;
	const char* label = "Install";
	if (fBusy)
		label = fRemoving ? "Removing" B_UTF8_ELLIPSIS : "Installing" B_UTF8_ELLIPSIS;
	else if (installed)
		label = "Uninstall";
	fInstall->SetLabel(label);
	fInstall->SetMessage(new BMessage(installed ? kMsgUninstall : kMsgInstall));
	fInstall->SetEnabled(fPackage >= 0 && !fBusy);
	fDetails->SetEnabled(fBusy);
	_PlaceChildren();
	Invalidate();
}


void
DetailStrip::SetFolded(bool folded)
{
	if (folded == fFolded)
		return;
	fFolded = folded;
	// the bottom edge stays where it is, the top moves
	float bottom = Parent() != NULL ? Parent()->Bounds().bottom : Frame().bottom;
	float height = Height();
	if (fFolded)
		fDescriptionScroll->Hide();
	else
		fDescriptionScroll->Show();
	ResizeTo(Frame().Width(), height - 1);
	MoveTo(Frame().left, bottom - height + 1);
	_PlaceChildren();
	Invalidate();
}


float
DetailStrip::Height() const
{
	return fFolded ? kFoldedHeight : kStripHeight;
}


void
DetailStrip::MouseDown(BPoint where)
{
	// the slim line opens with a click; the open strip folds with the corner at the top right
	if (fFolded)
		SetFolded(false);
	else if (where.x >= Bounds().right - kFoldSize && where.y <= kFoldSize)
		SetFolded(true);
}


void
DetailStrip::AttachedToWindow()
{
	fInstall->SetTarget(Window());
	fDetails->SetTarget(Window());
	rgb_color background = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	BFont small(be_plain_font);
	small.SetSize(be_plain_font->Size() * 0.9f);
	rgb_color dim = tint_color(text, background.Brightness() < 127 ? B_DARKEN_1_TINT
		: B_LIGHTEN_1_TINT);
	fDescription->SetViewColor(Surface(background, 4));
	fDescription->SetLowColor(Surface(background, 4));
	fDescription->SetFontAndColor(&small, B_FONT_ALL, &dim);
	_PlaceChildren();
}


void
DetailStrip::FrameResized(float width, float height)
{
	_PlaceChildren();
}


float
DetailStrip::_ButtonsLeft() const
{
	return fDetails->Frame().left;
}


// The right edge of the name, the summary and the description: the facts and the rating take
// the room on the right, unless the strip is narrow.
float
DetailStrip::_TextRight() const
{
	float right = Bounds().right - kPadding;
	if (Bounds().Width() >= kNarrowWidth)
		right -= kRatingWidth + 16 + kFactsWidth + 16;
	return right;
}


void
DetailStrip::_PlaceChildren()
{
	fInstall->ResizeToPreferred();
	fDetails->ResizeToPreferred();
	// the Install button keeps its place at the right end; Details is next to it
	float buttonTop = fFolded ? (Bounds().Height() - fInstall->Bounds().Height()) / 2
		: Bounds().bottom - kPadding - fInstall->Bounds().Height();
	fInstall->MoveTo(Bounds().right - kPadding - fInstall->Bounds().Width(), buttonTop);
	fDetails->MoveTo(fInstall->Frame().left - 8 - fDetails->Bounds().Width(), buttonTop);
	if (fFolded)
		return;

	float left = kPadding + kTileSize + 16;
	float top = kPadding + kDescriptionTop;
	fDescriptionScroll->MoveTo(left, top);
	fDescriptionScroll->ResizeTo(std::max(40.0f, _TextRight() - left),
		std::max(20.0f, Bounds().bottom - kPadding - top));
}


// A line of the facts: the name of the fact dim, its value after it.
void
DetailStrip::_DrawFact(BPoint at, const char* label, const char* value, rgb_color dim,
	rgb_color text, const BFont& font)
{
	SetFont(&font);
	SetHighColor(dim);
	DrawString(label, at);
	SetHighColor(text);
	BString shown(value);
	font.TruncateString(&shown, B_TRUNCATE_END, kFactsWidth - kFactLabelWidth);
	DrawString(shown.String(), BPoint(at.x + kFactLabelWidth, at.y));
}


// The slim line: the icon, the name and the summary, an arrow that points up, and the button.
void
DetailStrip::_DrawFolded(const DepotPackage& package, rgb_color text, rgb_color dim)
{
	float middle = Bounds().Height() / 2;
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	if (fIcon != NULL) {
		DrawBitmap(fIcon, BRect(kPadding, middle - kFoldedIconSize / 2,
			kPadding + kFoldedIconSize - 1, middle + kFoldedIconSize / 2 - 1));
	}

	float left = kPadding + kFoldedIconSize + 12;
	float right = _ButtonsLeft() - 44;
	BFont title(be_bold_font);
	title.SetSize(be_plain_font->Size() * 1.1f);
	SetFont(&title);
	SetHighColor(text);
	BString name = package.title;
	title.TruncateString(&name, B_TRUNCATE_END, right - left);
	font_height height;
	title.GetHeight(&height);
	float baseline = middle + (height.ascent - height.descent) / 2;
	DrawString(name.String(), BPoint(left, baseline));

	float summaryLeft = left + title.StringWidth(name.String()) + 14;
	if (summaryLeft < right - 40) {
		BFont small(be_plain_font);
		small.SetSize(be_plain_font->Size() * 0.9f);
		SetFont(&small);
		SetHighColor(dim);
		BString summary = package.summary;
		small.TruncateString(&summary, B_TRUNCATE_END, right - summaryLeft);
		DrawString(summary.String(), BPoint(summaryLeft, baseline));
	}

	// the arrow that opens it again
	SetHighColor(dim);
	float arrowX = _ButtonsLeft() - 24;
	FillTriangle(BPoint(arrowX - 5, middle + 3), BPoint(arrowX + 5, middle + 3),
		BPoint(arrowX, middle - 3));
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
	if (fFolded) {
		_DrawFolded(package, text, dim);
		return;
	}
	bool narrow = Bounds().Width() < kNarrowWidth;

	BRect tile(kPadding, kPadding, kPadding + kTileSize - 1, kPadding + kTileSize - 1);
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	SetHighColor(Surface(background, 12));
	FillRoundRect(tile, kTileRadius, kTileRadius);
	if (fIcon != NULL) {
		DrawBitmap(fIcon, BPoint(tile.left + (kTileSize - kIconSize) / 2,
			tile.top + (kTileSize - kIconSize) / 2));
	}

	float left = tile.right + 16;
	float right = _TextRight();

	// the name, the summary and as much of the description as fits
	BFont title(be_bold_font);
	title.SetSize(be_plain_font->Size() * 1.35f);
	SetFont(&title);
	SetHighColor(text);
	BString name = package.title;
	title.TruncateString(&name, B_TRUNCATE_END, right - left);
	DrawString(name.String(), BPoint(left, tile.top + 18));

	BFont small(be_plain_font);
	small.SetSize(be_plain_font->Size() * 0.9f);
	SetFont(&small);
	SetHighColor(text);
	BString summary = package.summary;
	small.TruncateString(&summary, B_TRUNCATE_END, right - left);
	DrawString(summary.String(), BPoint(left, tile.top + 38));

	// the corner that folds the strip: an arrow that points down
	SetHighColor(dim);
	float arrowX = Bounds().right - kFoldSize / 2;
	FillTriangle(BPoint(arrowX - 5, 11), BPoint(arrowX + 5, 11), BPoint(arrowX, 17));

	if (narrow)
		return;

	// the facts, in the fixed face
	BFont fixed(be_fixed_font);
	fixed.SetSize(be_plain_font->Size() * 0.85f);
	float factsLeft = Bounds().right - kPadding - kRatingWidth - 16 - kFactsWidth;
	float top = tile.top + 12;
	char value[64];

	_DrawFact(BPoint(factsLeft, top), "Package", package.name.String(), dim, text, fixed);
	top += kFactHeight;
	_DrawFact(BPoint(factsLeft, top), "Version", package.version.String(), dim, text, fixed);
	top += kFactHeight;
	if (package.size >= 1024 * 1024)
		snprintf(value, sizeof(value), "%.1f MiB", package.size / (1024.0 * 1024.0));
	else if (package.size > 0)
		snprintf(value, sizeof(value), "%.0f KiB", package.size / 1024.0);
	else
		strcpy(value, "unknown");
	_DrawFact(BPoint(factsLeft, top), "Size", value, dim, text, fixed);
	top += kFactHeight;
	if (package.modified > 0) {
		time_t modified = static_cast<time_t>(package.modified);
		strftime(value, sizeof(value), "%d %b %Y", localtime(&modified));
	} else
		strcpy(value, "unknown");
	_DrawFact(BPoint(factsLeft, top), "Updated", value, dim, text, fixed);
	top += kFactHeight;
	const char* category = CategoryTitle(package.category.String());
	_DrawFact(BPoint(factsLeft, top), "Category", category[0] != '\0' ? category : "none", dim,
		text, fixed);
	top += kFactHeight;
	_DrawFact(BPoint(factsLeft, top), "Type", package.nativeDesktop ? "Native application"
		: KindTitle(package.kind), dim, text, fixed);
	top += kFactHeight;
	bool installed = fInstalled != NULL && fInstalled->count(package.name) != 0;
	_DrawFact(BPoint(factsLeft, top), "Status", installed ? "Installed" : "Not installed", dim,
		installed ? ui_color(B_SUCCESS_COLOR) : text, fixed);

	// the rating, and the button below it
	float ratingLeft = Bounds().right - kPadding - kRatingWidth;
	if (package.ratingCount > 0) {
		DrawStars(this, BPoint(ratingLeft, tile.top + 6), package.rating, accent, dim);
		snprintf(value, sizeof(value), "%.1f from %d rating%s", package.rating,
			static_cast<int>(package.ratingCount), package.ratingCount == 1 ? "" : "s");
	} else
		snprintf(value, sizeof(value), "No ratings yet");
	SetFont(&small);
	SetHighColor(dim);
	DrawString(value, BPoint(ratingLeft, tile.top + 38));
}
