/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "ThumbnailView.h"

#include <algorithm>

#include <Bitmap.h>
#include <InterfaceDefs.h>
#include <TranslationUtils.h>
#include <View.h>


ThumbnailView::ThumbnailView()
	:
	BView("thumbnail", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fPicture(NULL)
{
	SetExplicitMinSize(BSize(200, 120));
	SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, 120));
	SetExplicitPreferredSize(BSize(330, 120));
}


ThumbnailView::~ThumbnailView()
{
	delete fPicture;
}


void
ThumbnailView::SetPath(const char* path)
{
	delete fPicture;
	fPicture = NULL;
	BBitmap* original = BTranslationUtils::GetBitmap(path);
	if (original != NULL) {
		// the originals are as large as a screen: four of them would be a lot of memory
		BRect source = original->Bounds();
		float scale = std::min(1.0f, 480.0f / (source.Width() + 1));
		BRect size(0, 0, floorf(source.Width() * scale), floorf(source.Height() * scale));
		BBitmap* small = new BBitmap(size, B_BITMAP_ACCEPTS_VIEWS, B_RGB32);
		if (small->IsValid()) {
			BView drawing(size, "scale", B_FOLLOW_NONE, 0);
			small->AddChild(&drawing);
			small->Lock();
			drawing.DrawBitmap(original, source, size, B_FILTER_BITMAP_BILINEAR);
			drawing.Sync();
			small->Unlock();
			small->RemoveChild(&drawing);
			fPicture = small;
		} else
			delete small;
		delete original;
	}
	Invalidate();
}


void
ThumbnailView::Draw(BRect updateRect)
{
	BRect bounds = Bounds();
	SetHighUIColor(B_PANEL_BACKGROUND_COLOR);
	FillRect(bounds);
	if (fPicture != NULL) {
		BRect source = fPicture->Bounds();
		float scale = std::max(bounds.Width() / source.Width(),
			bounds.Height() / source.Height());
		float width = bounds.Width() / scale;
		float height = bounds.Height() / scale;
		float left = source.left + (source.Width() - width) / 2;
		float top = source.top + (source.Height() - height) / 2;
		DrawBitmap(fPicture, BRect(left, top, left + width, top + height), bounds,
			B_FILTER_BITMAP_BILINEAR);
	}
	SetHighColor(
		mix_color(ui_color(B_PANEL_BACKGROUND_COLOR), ui_color(B_PANEL_TEXT_COLOR), 40));
	StrokeRect(bounds);
}
