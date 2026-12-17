/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef PASSWORD_GLASS_H
#define PASSWORD_GLASS_H


// The glass look for the screen saver's unlock dialog. Haiku's screen blanker creates the
// dialog (PasswordWindow) in its own team, the same team that loads the saver, and the saver
// stops drawing while the dialog is up. So the saver watches for that window and gives it a
// background made from the photo behind it: a blurred copy, the panel color and a rounded
// edge. The copy outside the rounded corners is the sharp photo, so the corners do not show.

#include <math.h>
#include <string.h>

#include <algorithm>
#include <vector>

#include <Application.h>
#include <AutoLocker.h>
#include <Bitmap.h>
#include <Box.h>
#include <Rect.h>
#include <TextControl.h>
#include <TextView.h>
#include <View.h>
#include <Window.h>

#include "GlassPanel.h"


static const float kPasswordGlassMargin = 6;


// The distance from a point to the edge of a rounded rectangle, negative inside.
static float
RoundedRectDistance(float x, float y, float halfWidth, float halfHeight, float radius)
{
	float qx = fabsf(x) - (halfWidth - radius);
	float qy = fabsf(y) - (halfHeight - radius);
	float outside = sqrtf(std::max(qx, 0.0f) * std::max(qx, 0.0f)
		+ std::max(qy, 0.0f) * std::max(qy, 0.0f));
	return outside + std::min(std::max(qx, qy), 0.0f) - radius;
}


// The background of the dialog: the part of the photo behind its frame, with the frosted panel
// over the middle. NULL when the photo does not cover the frame.
static BBitmap*
MakePasswordBackdrop(const BBitmap* photo, BRect frame, rgb_color tint)
{
	if (photo == NULL || !photo->Bounds().Contains(frame.LeftTop())
		|| !photo->Bounds().Contains(frame.RightBottom()))
		return NULL;

	int32 width = static_cast<int32>(frame.Width()) + 1;
	int32 height = static_cast<int32>(frame.Height()) + 1;
	BRect bounds(0, 0, width - 1, height - 1);
	BBitmap* sharp = new BBitmap(bounds, B_RGB32);
	BBitmap* blurred = new BBitmap(bounds, B_RGB32);
	const uint8* source = static_cast<const uint8*>(photo->Bits());
	int32 sourceRowBytes = photo->BytesPerRow();
	for (int32 y = 0; y < height; y++) {
		memcpy(static_cast<uint8*>(sharp->Bits()) + y * sharp->BytesPerRow(),
			source + (static_cast<int32>(frame.top) + y) * sourceRowBytes
				+ static_cast<int32>(frame.left) * 4,
			width * 4);
	}
	blurred->ImportBits(sharp);
	BlurBackdrop(blurred);

	float halfWidth = (width - 2 * kPasswordGlassMargin) / 2;
	float halfHeight = (height - 2 * kPasswordGlassMargin) / 2;
	for (int32 y = 0; y < height; y++) {
		uint8* sharpRow = static_cast<uint8*>(sharp->Bits()) + y * sharp->BytesPerRow();
		const uint8* blurredRow
			= static_cast<const uint8*>(blurred->Bits()) + y * blurred->BytesPerRow();
		for (int32 x = 0; x < width; x++) {
			float distance = RoundedRectDistance(x + 0.5f - width / 2.0f, y + 0.5f - height / 2.0f,
				halfWidth, halfHeight, kGlassRadius);
			float cover = std::max(0.0f, std::min(1.0f, 0.5f - distance));
			float edge = std::max(0.0f, 1.0f - fabsf(distance + 0.5f)) * 46.0f / 255.0f;
			const uint8 panel[3] = {tint.blue, tint.green, tint.red};
			for (int32 channel = 0; channel < 3; channel++) {
				float glass = blurredRow[x * 4 + channel] * (1 - kGlassOpacity)
					+ panel[channel] * kGlassOpacity;
				float value = sharpRow[x * 4 + channel] * (1 - cover) + glass * cover;
				value = value * (1 - edge) + 255 * edge;
				sharpRow[x * 4 + channel] = static_cast<uint8>(std::min(255.0f, value));
			}
		}
	}
	delete blurred;
	return sharp;
}


// Lets the glass show through the dialog's views: the views stop painting a background of their
// own, except the text field, which keeps its input color. The dialog never sets a text color
// on its password control, so its label is drawn in the default black, which is unreadable on
// a dark panel.
static void
ClearPasswordBackgrounds(BView* view)
{
	if (dynamic_cast<BTextView*>(view) == NULL)
		view->SetViewColor(B_TRANSPARENT_COLOR);
	if (dynamic_cast<BTextControl*>(view) != NULL)
		view->SetHighUIColor(B_PANEL_TEXT_COLOR);
	for (int32 i = 0; i < view->CountChildren(); i++)
		ClearPasswordBackgrounds(view->ChildAt(i));
}


// Puts the backdrop into the dialog. The window must be locked.
static void
ApplyPasswordGlass(BWindow* window, const BBitmap* backdrop)
{
	BView* top = window->ChildAt(0);
	if (top == NULL || backdrop == NULL)
		return;
	ClearPasswordBackgrounds(top);
	top->SetViewBitmap(backdrop, backdrop->Bounds(), top->Bounds(), B_FOLLOW_LEFT_TOP, 0);
	top->Invalidate();
}


// The unlock dialog of the screen blanker, or NULL while it does not exist. Windows of other
// programs are not reachable from here, so a title match inside this team is enough.
static BWindow*
FindPasswordWindow()
{
	if (be_app == NULL)
		return NULL;
	AutoLocker<BLooper> locker(be_app);
	for (int32 i = 0; i < be_app->CountWindows(); i++) {
		BWindow* window = be_app->WindowAt(i);
		if (window != NULL && strcmp(window->Title(), "Enter password") == 0)
			return window;
	}
	return NULL;
}


#endif	// PASSWORD_GLASS_H
