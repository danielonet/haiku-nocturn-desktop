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
#include <Bitmap.h>
#include <Box.h>
#include <Button.h>
#include <Font.h>
#include <Rect.h>
#include <Screen.h>
#include <String.h>
#include <StringView.h>
#include <TextControl.h>
#include <TextView.h>
#include <View.h>
#include <Window.h>

#include "GlassPanel.h"


static const float kPasswordGlassMargin = 0;
static const float kPasswordPadding = 30;
static const float kPasswordWidth = 460;


// The title is a little larger than the labels.
static BFont
PasswordTitleFont()
{
	BFont font(be_bold_font);
	font.SetSize(be_bold_font->Size() + 4);
	return font;
}


// The font of the label, the field and the button.
static BFont
PasswordFont()
{
	BFont font(be_plain_font);
	font.SetSize(be_plain_font->Size() + 2);
	return font;
}


// The words the dialog shows as plain text and where they go. They are drawn into the backdrop
// and not as views: a view paints a solid rectangle behind its text, which shows on glass.
struct PasswordLayout {
	BString title;
	BString label;
	BPoint titleAt;
	BPoint labelAt;
		// baseline starts
};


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
MakePasswordBackdrop(const BBitmap* photo, BRect frame, rgb_color tint,
	const PasswordLayout& layout)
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

	// the words go on top, into a bitmap that has a view to draw with
	BBitmap* backdrop = new BBitmap(bounds, B_RGB32, true);
	BView* view = new BView(bounds, "words", B_FOLLOW_NONE, B_WILL_DRAW);
	backdrop->AddChild(view);
	backdrop->Lock();
	view->DrawBitmap(sharp, B_ORIGIN);
	view->SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
	BFont titleFont = PasswordTitleFont();
	view->SetFont(&titleFont);
	view->DrawString(layout.title.String(), layout.titleAt);
	BFont font = PasswordFont();
	view->SetFont(&font);
	view->DrawString(layout.label.String(), layout.labelAt);
	view->Sync();
	backdrop->Unlock();
	delete sharp;
	return backdrop;
}


// The average color of the glass along the edge of an area, which is where a control's rounded
// corners meet its background.
static rgb_color
EdgeColor(const BBitmap* backdrop, BRect area)
{
	area = area & backdrop->Bounds();
	int32 total[3] = {0, 0, 0};
	int32 count = 0;
	const uint8* bits = static_cast<const uint8*>(backdrop->Bits());
	int32 left = static_cast<int32>(area.left);
	int32 right = static_cast<int32>(area.right);
	int32 top = static_cast<int32>(area.top);
	int32 bottom = static_cast<int32>(area.bottom);
	for (int32 y = top; y <= bottom; y++) {
		for (int32 x = left; x <= right; x++) {
			if (x != left && x != right && y != top && y != bottom)
				continue;
			const uint8* pixel = bits + y * backdrop->BytesPerRow() + x * 4;
			for (int32 channel = 0; channel < 3; channel++)
				total[channel] += pixel[channel];
			count++;
		}
	}
	rgb_color color = {0, 0, 0, 255};
	if (count > 0) {
		color.blue = total[0] / count;
		color.green = total[1] / count;
		color.red = total[2] / count;
	}
	return color;
}


// Lets the glass show through the dialog's views. A view that only draws text stops painting a
// background of its own. The controls draw their rounded edges over a background color, and
// with none they fill the corners with a gray, so they get the color of the glass behind them.
// The text field keeps its input color.
static void
ClearPasswordBackgrounds(BView* view, const BBitmap* backdrop)
{
	if (dynamic_cast<BTextView*>(view) != NULL)
		return;
	if (dynamic_cast<BTextControl*>(view) != NULL || dynamic_cast<BButton*>(view) != NULL) {
		rgb_color glass = EdgeColor(backdrop, view->Frame());
		view->SetViewColor(glass);
		view->SetLowColor(glass);
	} else
		view->SetViewColor(B_TRANSPARENT_COLOR);
	for (int32 i = 0; i < view->CountChildren(); i++)
		ClearPasswordBackgrounds(view->ChildAt(i), backdrop);
}


// Gives the dialog the layout of a Nocturne panel: no inner box with a line around it, a plain
// title, and room around the controls. The controls are the ones the screen blanker made, moved
// out of its box, so what it reads from them and who they notify stays as it is. Done once; the
// window must be locked.
static void
ArrangePasswordWindow(BWindow* window, PasswordLayout* layout)
{
	BView* top = window->ChildAt(0);
	if (top == NULL)
		return;
	BBox* box = dynamic_cast<BBox*>(top->ChildAt(0));
	if (box == NULL)
		return;

	// newer versions of the dialog also have a warning about Caps Lock and the name of the keymap,
	// as string views without names, so they are told apart by their order
	BView* password = NULL;
	BView* unlock = NULL;
	BView* capsLock = NULL;
	BView* keymap = NULL;
	for (int32 i = 0; i < box->CountChildren(); i++) {
		BView* child = box->ChildAt(i);
		if (dynamic_cast<BTextControl*>(child) != NULL)
			password = child;
		else if (dynamic_cast<BButton*>(child) != NULL)
			unlock = child;
		else if (dynamic_cast<BStringView*>(child) != NULL)
			(capsLock == NULL ? capsLock : keymap) = child;
	}
	if (password == NULL || unlock == NULL)
		return;
	if (keymap == NULL)
		capsLock = NULL;

	BView* views[4] = {password, unlock, capsLock, keymap};
	for (int32 i = 0; i < 4; i++) {
		if (views[i] == NULL)
			continue;
		views[i]->RemoveSelf();
		top->AddChild(views[i]);
	}
	box->RemoveSelf();
	delete box;

	// The title and the label of the field are drawn into the backdrop, see PasswordLayout.
	BTextControl* control = static_cast<BTextControl*>(password);
	layout->title = "Unlock screen saver";
	layout->label = control->Label();
	control->SetLabel("");
	control->SetDivider(0);
	BFont font = PasswordFont();
	control->SetFont(&font);
	control->ResizeToPreferred();
	unlock->SetFont(&font);
	unlock->ResizeToPreferred();

	font_height titleMetrics;
	PasswordTitleFont().GetHeight(&titleMetrics);
	layout->titleAt = BPoint(kPasswordPadding, kPasswordPadding + ceilf(titleMetrics.ascent));
	float y = layout->titleAt.y + ceilf(titleMetrics.descent) + 26;

	float labelWidth = font.StringWidth(layout->label.String()) + 10;
	float fieldWidth = kPasswordWidth - 2 * kPasswordPadding;
	password->MoveTo(kPasswordPadding + labelWidth, y);
	password->ResizeTo(fieldWidth - labelWidth, password->Bounds().Height());
	font_height metrics;
	font.GetHeight(&metrics);

	// The text view inside the field was laid out for the old size, so it sits at the top of
	// the field. It fills the field now, with its line in the middle and room on the left.
	BTextView* textView = control->TextView();
	BRect inside = password->Bounds().InsetByCopy(2, 2);
	textView->MoveTo(inside.LeftTop());
	textView->ResizeTo(inside.Width(), inside.Height());
	float lineHeight = ceilf(metrics.ascent + metrics.descent + metrics.leading);
	textView->SetInsets(8, floorf((inside.Height() + 1 - lineHeight) / 2), 8, 0);
	textView->SetText("");

	layout->labelAt = BPoint(kPasswordPadding,
		y + floorf((password->Bounds().Height() + 1 - (metrics.ascent + metrics.descent)) / 2)
			+ ceilf(metrics.ascent));
	y = password->Frame().bottom + 6;
	if (capsLock != NULL) {
		capsLock->MoveTo(kPasswordPadding, y);
		capsLock->ResizeTo(fieldWidth, capsLock->Bounds().Height());
		keymap->MoveTo(kPasswordPadding, y);
		y = std::max(capsLock->Frame().bottom, keymap->Frame().bottom);
	}
	y += 22;
	unlock->ResizeTo(unlock->Bounds().Width() + 36, unlock->Bounds().Height() + 4);
	unlock->MoveTo(kPasswordPadding + fieldWidth - unlock->Bounds().Width(), y);
	// taking the button out of its window made the window forget it as the default button,
	// which is what answers the Return key
	static_cast<BButton*>(unlock)->MakeDefault(true);
	password->MakeFocus(true);

	// The saver does not draw while the dialog is up, so nothing repaints what the window leaves
	// uncovered. The new frame contains the old one, and the window is moved before it is
	// resized so that at every step it covers the old frame or the new one.
	float width = kPasswordWidth;
	float height = unlock->Frame().bottom + kPasswordPadding + 1;
	BScreen screen(window);
	window->MoveTo(screen.Frame().left + floorf((screen.Frame().Width() - width) / 2),
		screen.Frame().top + floorf((screen.Frame().Height() - height) / 2));
	window->ResizeTo(width - 1, height - 1);
}


// Puts the backdrop into the dialog. The window must be locked.
static void
ApplyPasswordGlass(BWindow* window, const BBitmap* backdrop)
{
	BView* top = window->ChildAt(0);
	if (top == NULL || backdrop == NULL)
		return;
	ClearPasswordBackgrounds(top, backdrop);
	top->SetViewBitmap(backdrop, backdrop->Bounds(), top->Bounds(), B_FOLLOW_LEFT_TOP, 0);
	top->Invalidate();
}


// The unlock dialog of the screen blanker, or NULL while it does not exist or the application is
// busy. Windows of other programs are not reachable from here, so a title match inside this team
// is enough. When the user unlocks, the application thread holds its own lock while it stops the
// saver, which waits for the thread that calls this, so the lock is only tried for a moment.
static BWindow*
FindPasswordWindow()
{
	if (be_app == NULL || be_app->LockWithTimeout(50000) != B_OK)
		return NULL;
	BWindow* found = NULL;
	for (int32 i = 0; i < be_app->CountWindows(); i++) {
		BWindow* window = be_app->WindowAt(i);
		if (window != NULL && strcmp(window->Title(), "Enter password") == 0)
			found = window;
	}
	be_app->Unlock();
	return found;
}


#endif	// PASSWORD_GLASS_H
