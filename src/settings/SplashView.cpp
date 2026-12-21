/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "SplashView.h"

#include <Bitmap.h>
#include <View.h>


SplashView::SplashView(BBitmap* picture)
	:
	BView("splash", B_WILL_DRAW),
	fPicture(picture)
{
	SetExplicitMinSize(BSize(560, 315));
	SetExplicitMaxSize(BSize(560, 315));
	SetExplicitPreferredSize(BSize(560, 315));
}


SplashView::~SplashView()
{
	delete fPicture;
}


void
SplashView::Draw(BRect)
{
	SetHighColor(8, 10, 22);
	FillRect(Bounds());
	if (fPicture != NULL)
		DrawBitmap(fPicture, fPicture->Bounds(), Bounds(), B_FILTER_BITMAP_BILINEAR);
}
