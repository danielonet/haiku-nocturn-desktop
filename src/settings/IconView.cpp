/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "IconView.h"

#include <Bitmap.h>
#include <InterfaceDefs.h>
#include <NodeInfo.h>
#include <SupportDefs.h>
#include <View.h>


IconView::IconView(const entry_ref& ref, int32 size)
	:
	BView("icon", B_WILL_DRAW),
	fIcon(NULL)
{
	BBitmap* icon = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGBA32);
	if (BNodeInfo::GetTrackerIcon(&ref, icon, static_cast<icon_size>(size)) == B_OK)
		fIcon = icon;
	else
		delete icon;
	SetExplicitMinSize(BSize(size, size));
	SetExplicitMaxSize(BSize(size, size));
	SetExplicitPreferredSize(BSize(size, size));
}


IconView::~IconView()
{
	delete fIcon;
}


void
IconView::Draw(BRect updateRect)
{
	SetHighUIColor(B_PANEL_BACKGROUND_COLOR);
	FillRect(Bounds());
	if (fIcon != NULL) {
		SetDrawingMode(B_OP_ALPHA);
		DrawBitmap(fIcon, BPoint(0, 0));
		SetDrawingMode(B_OP_COPY);
	}
}
