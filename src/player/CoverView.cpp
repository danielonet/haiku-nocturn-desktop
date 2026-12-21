/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "CoverView.h"

#include <algorithm>

#include <Bitmap.h>
#include <GradientLinear.h>
#include <GraphicsDefs.h>
#include <InterfaceDefs.h>
#include <MenuItem.h>
#include <Message.h>
#include <PopUpMenu.h>
#include <String.h>
#include <SupportDefs.h>
#include <View.h>
#include <Window.h>

#include "NocturneDrawing.h"
#include "PlayerDefs.h"


using namespace Nocturne;


CoverView::CoverView()
	:
	BView("cover", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fBitmap(NULL),
	fSearching(false),
	fOnline(true)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


CoverView::~CoverView()
{
	delete fBitmap;
}


BSize
CoverView::MinSize()
{
	return BSize(kCoverSize, kCoverSize);
}


BSize
CoverView::MaxSize()
{
	return MinSize();
}


void
CoverView::SetBitmap(BBitmap* bitmap)
{
	delete fBitmap;
	fBitmap = bitmap;
	Invalidate();
}


void
CoverView::SetSearching(bool searching)
{
	fSearching = searching;
	Invalidate();
}


void
CoverView::SetOnline(bool online)
{
	fOnline = online;
}


void
CoverView::Draw(BRect)
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	SetHighColor(panel);
	FillRect(Bounds());
	BRect bounds = Bounds().InsetBySelf(0.5f, 0.5f);

	if (fBitmap != NULL) {
		// the picture keeps its proportions inside the square
		BRect source = fBitmap->Bounds();
		float scale = std::min(bounds.Width() / source.Width(),
			bounds.Height() / source.Height());
		BRect target(0, 0, source.Width() * scale, source.Height() * scale);
		target.OffsetTo(bounds.left + (bounds.Width() - target.Width()) / 2,
			bounds.top + (bounds.Height() - target.Height()) / 2);
		DrawBitmap(fBitmap, source, target, B_FILTER_BITMAP_BILINEAR);
		SetHighColor(MixColor(panel, text, 25));
		StrokeRect(target);
		return;
	}

	BGradientLinear gradient(bounds.LeftTop(), bounds.RightBottom());
	gradient.AddColor(make_color(0x3b, 0x2a, 0x63), 0);
	gradient.AddColor(ui_color(B_CONTROL_HIGHLIGHT_COLOR), 255);
	SetDrawingMode(B_OP_ALPHA);
	FillRoundRect(bounds, 8, 8, gradient);

	// the placeholder: a note's head and stem
	float middle = bounds.Width() / 2;
	SetHighColor(make_color(0x14, 0x16, 0x1b, 150));
	FillEllipse(BPoint(middle - 10, middle + 26), 18, 14);
	FillRect(BRect(middle + 3, middle - 44, middle + 11, middle + 26));
	FillRect(BRect(middle + 3, middle - 44, middle + 36, middle - 30));

	BString note;
	if (fSearching)
		note = "Looking for the cover...";
	else if (!fOnline)
		note = "No cover in the folder";
	if (note.Length() > 0) {
		SetHighColor(make_color(0xf5, 0xf5, 0xe9, 230));
		DrawString(note, BPoint(middle - StringWidth(note) / 2, bounds.bottom - 12));
	}
	SetDrawingMode(B_OP_COPY);
}


void
CoverView::MouseDown(BPoint where)
{
	uint32 buttons = 0;
	Window()->CurrentMessage()->FindInt32("buttons", reinterpret_cast<int32*>(&buttons));
	if ((buttons & B_SECONDARY_MOUSE_BUTTON) == 0)
		return;

	BPopUpMenu* menu = new BPopUpMenu("cover menu", false, false);
	BMenuItem* online = new BMenuItem("Look for covers on the net",
		new BMessage(kMsgCoverOnline));
	online->SetMarked(fOnline);
	menu->AddItem(online);
	menu->AddItem(new BMenuItem("Look for this cover again", new BMessage(kMsgCoverRetry)));
	menu->SetTargetForItems(Window());
	menu->Go(ConvertToScreen(where), true, false, true);
}
