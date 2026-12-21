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
#include <vector>

#include <Bitmap.h>
#include <Rect.h>
#include <Screen.h>
#include <View.h>
#include <Window.h>


static const float kGlassOpacity = 0.7f;
static const int32 kGlassBlurRadius = 7;
static const float kGlassRadius = 14;
static const float kGlassCaptureHeight = 560;


// One pass of a box blur over the pixels, along a row or along a column.
static void
BlurPass(const uint8* from, uint8* to, int32 width, int32 height, int32 rowBytes, bool horizontal)
{
	int32 length = horizontal ? width : height;
	int32 lines = horizontal ? height : width;
	int32 step = horizontal ? 4 : rowBytes;
	int32 lineStep = horizontal ? rowBytes : 4;
	for (int32 line = 0; line < lines; line++) {
		const uint8* in = from + line * lineStep;
		uint8* out = to + line * lineStep;
		for (int32 channel = 0; channel < 3; channel++) {
			int32 sum = 0;
			for (int32 i = -kGlassBlurRadius; i <= kGlassBlurRadius; i++)
				sum += in[std::max<int32>(0, std::min(i, length - 1)) * step + channel];
			for (int32 i = 0; i < length; i++) {
				out[i * step + channel] = sum / (2 * kGlassBlurRadius + 1);
				sum -= in[std::max<int32>(0, i - kGlassBlurRadius) * step + channel];
				sum += in[std::min(length - 1, i + kGlassBlurRadius + 1) * step + channel];
			}
		}
	}
}


// Frosted glass: the copy of the desktop is blurred, so what is behind the panel is a soft
// color and not a second page of text.
static void
BlurBackdrop(BBitmap* bitmap)
{
	int32 width = static_cast<int32>(bitmap->Bounds().Width()) + 1;
	int32 height = static_cast<int32>(bitmap->Bounds().Height()) + 1;
	int32 rowBytes = bitmap->BytesPerRow();
	uint8* bits = static_cast<uint8*>(bitmap->Bits());
	std::vector<uint8> scratch(rowBytes * height);
	for (int32 round = 0; round < 2; round++) {
		BlurPass(bits, &scratch[0], width, height, rowBytes, true);
		BlurPass(&scratch[0], bits, width, height, rowBytes, false);
	}
}


// The screen behind a panel that is about to open: its left edge and top, the given width, and
// room for the panel to grow downwards. NULL when the screen cannot be read.
static BBitmap*
CaptureGlassBackdrop(BRect frame, float width, float height = kGlassCaptureHeight)
{
	BScreen screen;
	BRect area(frame.left, frame.top, frame.left + width - 1,
		std::min(frame.top + height, screen.Frame().bottom));
	BBitmap* backdrop = new BBitmap(BRect(0, 0, area.Width(), area.Height()), B_RGB32);
	if (screen.ReadBitmap(backdrop, false, &area) != B_OK) {
		delete backdrop;
		return NULL;
	}
	BlurBackdrop(backdrop);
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


// The glass under a child view of a panel window: the part of the copy of the desktop behind the
// view, the panel color over it and the rounded edge of the whole window. Every view that
// paints a part of the panel draws this first, so each one repaints cleanly by itself. The
// view is left in alpha mode.
static void
DrawGlassBase(BView* view, const BBitmap* backdrop, rgb_color tint)
{
	BRect bounds = view->Bounds();
	// the window's frame in this view's coordinates
	BRect window
		= view->ConvertFromScreen(view->Window()->ConvertToScreen(view->Window()->Bounds()));
	view->SetDrawingMode(B_OP_COPY);
	if (backdrop != NULL) {
		BRect source = bounds.OffsetByCopy(-window.left, -window.top);
		source.right = std::min(source.right, backdrop->Bounds().right);
		source.bottom = std::min(source.bottom, backdrop->Bounds().bottom);
		BRect target(bounds.left, bounds.top, bounds.left + source.Width(),
			bounds.top + source.Height());
		view->DrawBitmap(backdrop, source, target);
	}
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	tint.alpha = static_cast<uint8>(255 * (backdrop != NULL ? kGlassOpacity : 1.0f));
	view->SetHighColor(tint);
	view->FillRoundRect(window, kGlassRadius, kGlassRadius);
	window.InsetBy(0.5f, 0.5f);
	view->SetHighColor(255, 255, 255, 46);
	view->StrokeRoundRect(window, kGlassRadius, kGlassRadius);
}


#endif	// GLASS_PANEL_H
