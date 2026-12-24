/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "ImagePreviewView.h"

#include <algorithm>

#include <Font.h>
#include <TranslationUtils.h>

#include "NocturneDrawing.h"
#include "NocturneFormat.h"

using Nocturne::MixColor;


// Pictures larger than this are not decoded for a preview: the window would stop for seconds.
static const off_t kLargestPicture = 48LL * 1024 * 1024;
static const float kMargin = 16;
static const float kCaptionHeight = 74;


ImagePreviewView::ImagePreviewView()
	:
	BView("picture preview", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fBitmap(NULL)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


ImagePreviewView::~ImagePreviewView()
{
	delete fBitmap;
}


void
ImagePreviewView::Clear()
{
	delete fBitmap;
	fBitmap = NULL;
	fName = "";
	fInfo = "";
	fProblem = "";
	Invalidate();
}


void
ImagePreviewView::SetItem(const FileItem& item)
{
	Clear();
	fName = item.name;
	if (item.size > kLargestPicture) {
		fProblem = "Too large to preview";
		fInfo = Nocturne::FormatBytes(static_cast<double>(item.size)).String();
		return;
	}

	fBitmap = BTranslationUtils::GetBitmap(&item.ref);
	if (fBitmap == NULL) {
		fProblem = "This picture cannot be shown";
		fInfo = Nocturne::FormatBytes(static_cast<double>(item.size)).String();
		return;
	}
	BRect bounds = fBitmap->Bounds();
	fInfo << static_cast<int32>(bounds.Width() + 1) << " x "
		<< static_cast<int32>(bounds.Height() + 1) << "  -  "
		<< Nocturne::FormatBytes(static_cast<double>(item.size));
}


void
ImagePreviewView::Draw(BRect updateRect)
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	BRect bounds = Bounds();

	SetHighColor(panel);
	FillRect(updateRect);
	SetHighColor(MixColor(panel, text, 18));
	StrokeLine(BPoint(bounds.left, bounds.top), BPoint(bounds.left, bounds.bottom));

	BRect area(bounds.left + kMargin, bounds.top + kMargin, bounds.right - kMargin,
		bounds.bottom - kCaptionHeight);
	if (fBitmap != NULL && area.IsValid()) {
		BRect source = fBitmap->Bounds();
		float scale = std::min(area.Width() / (source.Width() + 1),
			area.Height() / (source.Height() + 1));
		// small pictures are shown as they are, not blown up
		scale = std::min(scale, 1.0f);
		float width = (source.Width() + 1) * scale;
		float height = (source.Height() + 1) * scale;
		BRect target(0, 0, width - 1, height - 1);
		target.OffsetTo(area.left + floorf((area.Width() + 1 - width) / 2),
			area.top + floorf((area.Height() + 1 - height) / 2));

		// a pale ground under pictures with see-through parts
		SetHighColor(MixColor(panel, text, 10));
		FillRoundRect(target.InsetByCopy(-3, -3), 4, 4);
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		DrawBitmap(fBitmap, source, target, B_FILTER_BITMAP_BILINEAR);
		SetDrawingMode(B_OP_COPY);
	} else if (fProblem.Length() > 0) {
		SetHighColor(MixColor(text, panel, 55));
		float width = StringWidth(fProblem.String());
		DrawString(fProblem.String(), BPoint(area.left + floorf((area.Width() - width) / 2),
			area.top + area.Height() / 2));
	}

	// the name and what is known about the picture
	font_height height;
	be_plain_font->GetHeight(&height);
	BFont bold(be_bold_font);
	float top = bounds.bottom - kCaptionHeight + 26;
	SetFont(&bold);
	SetHighColor(text);
	BString name(fName);
	TruncateString(&name, B_TRUNCATE_MIDDLE, bounds.Width() - 2 * kMargin);
	DrawString(name.String(), BPoint(bounds.left + kMargin, top));
	SetFont(be_plain_font);
	SetHighColor(MixColor(text, panel, 55));
	BString info(fInfo);
	TruncateString(&info, B_TRUNCATE_END, bounds.Width() - 2 * kMargin);
	DrawString(info.String(), BPoint(bounds.left + kMargin, top + height.ascent
		+ height.descent + 6));
}
