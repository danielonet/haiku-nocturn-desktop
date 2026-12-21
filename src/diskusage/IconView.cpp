/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "IconView.h"

#include <Bitmap.h>
#include <Mime.h>

#include "Views.h"


IconView::IconView()
	:
	BView("icon", B_WILL_DRAW),
	fIcon(NULL)
{
	SetExplicitMinSize(BSize(B_MINI_ICON - 1, B_MINI_ICON - 1));
	SetExplicitMaxSize(BSize(B_MINI_ICON - 1, B_MINI_ICON - 1));
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
}


IconView::~IconView()
{
	delete fIcon;
}


void
IconView::SetNode(const Node* node)
{
	delete fIcon;
	fIcon = NodeIcon(node, B_MINI_ICON);
	Invalidate();
}


void
IconView::Draw(BRect update)
{
	if (fIcon == NULL)
		return;
	SetDrawingMode(B_OP_ALPHA);
	DrawBitmap(fIcon, B_ORIGIN);
}
