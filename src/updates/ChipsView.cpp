/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "ChipsView.h"

#include <Message.h>
#include <String.h>
#include <View.h>
#include <Window.h>

#include "NocturneUpdates.h"
#include "UpdatesDefs.h"
#include "UpdatesDrawing.h"
#include "UpdatesLabels.h"


using namespace Nocturne;


ChipsView::ChipsView()
	:
	BView("chips", B_WILL_DRAW),
	fCurrent(kFilterAll)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetExplicitMinSize(BSize(420, 34));
	SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, 34));
	SetExplicitPreferredSize(BSize(B_SIZE_UNSET, 34));
	SetCounts(0, NULL);
}


void
ChipsView::SetCounts(int32 total, const int32* perKind)
{
	// the order of the design, which is not the order of the kinds
	const int32 order[kUpdateOther + 1] = {kUpdateSystem, kUpdateApplication, kUpdateTool,
		kUpdateLibrary, kUpdateOther};
	fChips.clear();
	Chip all = {kFilterAll, BString("All Updates (") << total << ")", BRect()};
	fChips.push_back(all);
	for (int32 i = 0; i <= kUpdateOther; i++) {
		Chip chip = {order[i], BString(TabName(order[i])) << " ("
			<< (perKind != NULL ? perKind[order[i]] : 0) << ")", BRect()};
		fChips.push_back(chip);
	}
	Invalidate();
}


int32
ChipsView::Current() const
{
	return fCurrent;
}


void
ChipsView::Draw(BRect updateRect)
{
	rgb_color background = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	SetLowColor(background);
	FillRect(Bounds(), B_SOLID_LOW);
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);

	font_height height;
	be_plain_font->GetHeight(&height);

	float x = kMargin;
	for (size_t i = 0; i < fChips.size(); i++) {
		float width = be_plain_font->StringWidth(fChips[i].label.String()) + 26;
		fChips[i].frame = BRect(x, 3, x + width, 29);
		x += width + 6;

		BRect frame = fChips[i].frame;
		bool active = fChips[i].filter == fCurrent;
		SetHighColor(active ? Surface(background, 0.16f) : Surface(background, 0.05f));
		FillRoundRect(frame, kButtonRadius + 2, kButtonRadius + 2);
		SetHighColor(active ? mix_color(background, accent, 150) : Surface(background, 0.12f));
		StrokeRoundRect(frame, kButtonRadius + 2, kButtonRadius + 2);
		SetHighColor(text);
		DrawString(fChips[i].label.String(),
			BPoint(frame.left + 13, 16 + (height.ascent - height.descent) / 2));
	}
}


void
ChipsView::MouseDown(BPoint where)
{
	for (size_t i = 0; i < fChips.size(); i++) {
		if (!fChips[i].frame.Contains(where))
			continue;
		fCurrent = fChips[i].filter;
		Invalidate();
		BMessage message(kMsgFilter);
		message.AddInt32("filter", fCurrent);
		Window()->PostMessage(&message);
		return;
	}
}
