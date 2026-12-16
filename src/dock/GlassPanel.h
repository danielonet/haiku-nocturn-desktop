/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef GLASS_PANEL_H
#define GLASS_PANEL_H


// The glass look of the panels that open from the top bar. app_server has no transparency
// between windows, so a panel copies the pixels behind it before it is shown and draws its
// tinted body over that copy, the way the dock does.

#include <algorithm>

#include <Bitmap.h>
#include <Rect.h>
#include <Screen.h>
#include <View.h>


static const float kGlassOpacity = 0.62f;
static const float kGlassRadius = 14;
static const float kGlassCaptureHeight = 560;


// The screen behind a panel that is about to open: its left edge and top, the given width, and
// room for the panel to grow downwards. NULL when the screen cannot be read.
static BBitmap*
CaptureGlassBackdrop(BRect frame, float width)
{
	BScreen screen;
	BRect area(frame.left, frame.top, frame.left + width - 1,
		std::min(frame.top + kGlassCaptureHeight, screen.Frame().bottom));
	BBitmap* backdrop = new BBitmap(BRect(0, 0, area.Width(), area.Height()), B_RGB32);
	if (screen.ReadBitmap(backdrop, false, &area) != B_OK) {
		delete backdrop;
		return NULL;
	}
	return backdrop;
}


// The body of a glass panel: the copy of the desktop, the panel color over it, a rounded edge.
// The view is left in alpha mode for the rest of its drawing.
static void
DrawGlassPanel(BView* view, const BBitmap* backdrop, rgb_color tint)
{
	BRect bounds = view->Bounds();
	view->SetDrawingMode(B_OP_COPY);
	if (backdrop != NULL) {
		BRect source(0, 0, std::min(bounds.Width(), backdrop->Bounds().Width()),
			std::min(bounds.Height(), backdrop->Bounds().Height()));
		view->DrawBitmap(backdrop, source, source);
	}
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	tint.alpha = static_cast<uint8>(255 * (backdrop != NULL ? kGlassOpacity : 1.0f));
	view->SetHighColor(tint);
	view->FillRoundRect(bounds, kGlassRadius, kGlassRadius);
	bounds.InsetBy(0.5f, 0.5f);
	view->SetHighColor(255, 255, 255, 46);
	view->StrokeRoundRect(bounds, kGlassRadius, kGlassRadius);
}


#endif	// GLASS_PANEL_H
