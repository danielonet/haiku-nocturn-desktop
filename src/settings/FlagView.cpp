/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "FlagView.h"

#include <Bitmap.h>
#include <InterfaceDefs.h>
#include <LocaleRoster.h>
#include <View.h>


FlagView::FlagView()
	:
	BView("flag", B_WILL_DRAW),
	fFlag(NULL)
{
	SetExplicitMinSize(BSize(18, 18));
	SetExplicitMaxSize(BSize(18, 18));
	SetExplicitPreferredSize(BSize(18, 18));
}


FlagView::~FlagView()
{
	delete fFlag;
}


void
FlagView::SetCountry(const char* code)
{
	delete fFlag;
	fFlag = NULL;
	if (code[0] != '\0') {
		BBitmap* flag = new BBitmap(BRect(0, 0, 15, 15), B_RGBA32);
		if (BLocaleRoster::Default()->GetFlagIconForCountry(flag, code) == B_OK)
			fFlag = flag;
		else
			delete flag;
	}
	Invalidate();
}


void
FlagView::Draw(BRect updateRect)
{
	SetHighUIColor(B_PANEL_BACKGROUND_COLOR);
	FillRect(Bounds());
	if (fFlag != NULL) {
		SetDrawingMode(B_OP_ALPHA);
		DrawBitmap(fFlag, BPoint(1, 1));
		SetDrawingMode(B_OP_COPY);
	}
}
