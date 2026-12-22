/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "UnlockPainter.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>

#include <InterfaceDefs.h>
#include <Shape.h>
#include <View.h>

#include "GlassPanel.h"
#include "NocturneDrawing.h"


using namespace Nocturne;


static const float kPanelOpacity = 0.8f;
static const float kPanelRadius = 5;
static const float kPanelBorder = 2;
static const float kBorderOpacity = 0.45f;
static const float kFieldRadius = 4;
static const float kGlowSize = 8;
static const float kGlowOpacity = 0.45f;

static const char* kPoem[kUnlockPoemLines] = {
	"Darkness holds the screen,",
	"A secret word brings the dawn\xE2\x80\x94",
	"Press unlock to wake.",
};


// #pragma mark - pixels


// The distance from a point to the edge of a rounded rectangle, negative inside.
static float
RoundedRectDistance(float x, float y, BRect rect, float radius)
{
	float halfWidth = (rect.Width() + 1) / 2;
	float halfHeight = (rect.Height() + 1) / 2;
	float qx = fabsf(x - rect.left - halfWidth) - (halfWidth - radius);
	float qy = fabsf(y - rect.top - halfHeight) - (halfHeight - radius);
	float outside = hypotf(std::max(qx, 0.0f), std::max(qy, 0.0f));
	return outside + std::min(std::max(qx, qy), 0.0f) - radius;
}


static float
Clamp(float value)
{
	return std::max(0.0f, std::min(1.0f, value));
}


static void
BlendPixel(uint8* pixel, rgb_color color, float amount)
{
	const uint8 channels[3] = {color.blue, color.green, color.red};
	for (int32 i = 0; i < 3; i++)
		pixel[i] = static_cast<uint8>(pixel[i] + (channels[i] - pixel[i]) * amount + 0.5f);
}


static void
CopyPhoto(const BBitmap* photo, BRect frame, BBitmap* into)
{
	memset(into->Bits(), 0, into->BitsLength());
	if (photo == NULL)
		return;
	BRect area = frame & photo->Bounds();
	if (!area.IsValid())
		return;

	int32 bytes = (static_cast<int32>(area.Width()) + 1) * 4;
	int32 height = static_cast<int32>(area.Height()) + 1;
	const uint8* from = static_cast<const uint8*>(photo->Bits())
		+ static_cast<int32>(area.top) * photo->BytesPerRow() + static_cast<int32>(area.left) * 4;
	uint8* to = static_cast<uint8*>(into->Bits())
		+ static_cast<int32>(area.top - frame.top) * into->BytesPerRow()
		+ static_cast<int32>(area.left - frame.left) * 4;
	for (int32 y = 0; y < height; y++) {
		memcpy(to, from, bytes);
		from += photo->BytesPerRow();
		to += into->BytesPerRow();
	}
}


BBitmap*
MakeUnlockGlass(const BBitmap* photo, BRect frame, const UnlockLayout& layout)
{
	BBitmap* glass = new BBitmap(layout.window, B_RGB32);
	CopyPhoto(photo, frame, glass);
	BBitmap blurred(layout.window, B_RGB32);
	memcpy(blurred.Bits(), glass->Bits(), std::min(blurred.BitsLength(), glass->BitsLength()));
	BlurBackdrop(&blurred);

	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	int32 width = static_cast<int32>(layout.window.Width()) + 1;
	int32 height = static_cast<int32>(layout.window.Height()) + 1;
	for (int32 y = 0; y < height; y++) {
		uint8* row = static_cast<uint8*>(glass->Bits()) + y * glass->BytesPerRow();
		const uint8* blurredRow
			= static_cast<const uint8*>(blurred.Bits()) + y * blurred.BytesPerRow();
		for (int32 x = 0; x < width; x++) {
			float distance
				= RoundedRectDistance(x + 0.5f, y + 0.5f, layout.panel, kPanelRadius);
			float cover = Clamp(0.5f - distance);
			if (cover <= 0)
				continue;

			uint8* pixel = row + x * 4;
			rgb_color frosted = {blurredRow[x * 4 + 2], blurredRow[x * 4 + 1], blurredRow[x * 4],
				255};
			BlendPixel(pixel, frosted, cover);
			BlendPixel(pixel, panel, cover * kPanelOpacity);
			float border = cover * Clamp(distance + kPanelBorder + 0.5f);
			BlendPixel(pixel, accent, border * kBorderOpacity);

			// the glow around the password field
			float fieldDistance
				= RoundedRectDistance(x + 0.5f, y + 0.5f, layout.field, kFieldRadius);
			if (fieldDistance < kGlowSize) {
				float glow = 1 - std::max(fieldDistance, 0.0f) / kGlowSize;
				BlendPixel(pixel, accent, glow * glow * kGlowOpacity);
			}
		}
	}
	return glass;
}


rgb_color
EdgeColor(const BBitmap* bitmap, BRect area)
{
	area = area & bitmap->Bounds();
	int32 total[3] = {0, 0, 0};
	int32 count = 0;
	const uint8* bits = static_cast<const uint8*>(bitmap->Bits());
	int32 left = static_cast<int32>(area.left);
	int32 right = static_cast<int32>(area.right);
	int32 top = static_cast<int32>(area.top);
	int32 bottom = static_cast<int32>(area.bottom);
	for (int32 y = top; y <= bottom; y++) {
		for (int32 x = left; x <= right; x++) {
			if (x != left && x != right && y != top && y != bottom)
				continue;
			const uint8* pixel = bits + y * bitmap->BytesPerRow() + x * 4;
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


// #pragma mark - icons


// The icons are the ones of the design, drawn on a grid of 24 by 24. This is a point of that
// grid inside the frame of the icon.
static BPoint
GridPoint(BRect frame, float x, float y)
{
	float scale = (frame.Width() + 1) / 24;
	return BPoint(frame.left + x * scale, frame.top + y * scale);
}


static void
PrepareIcon(BView* view, BRect frame, rgb_color color, float penSize)
{
	view->SetHighColor(color);
	view->SetPenSize(std::max(1.0f, penSize * (frame.Width() + 1) / 24));
	view->SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
	view->MovePenTo(B_ORIGIN);
}


static void
DrawLockIcon(BView* view, BRect frame, rgb_color color)
{
	PrepareIcon(view, frame, color, 2.4f);
	BRect body(GridPoint(frame, 4, 10), GridPoint(frame, 20, 22));
	view->FillRoundRect(body, 2, 2);
	BShape shackle;
	shackle.MoveTo(GridPoint(frame, 7.5f, 10));
	shackle.LineTo(GridPoint(frame, 7.5f, 7));
	shackle.BezierTo(GridPoint(frame, 7.5f, 4.5f), GridPoint(frame, 9.5f, 3),
		GridPoint(frame, 12, 3));
	shackle.BezierTo(GridPoint(frame, 14.5f, 3), GridPoint(frame, 16.5f, 4.5f),
		GridPoint(frame, 16.5f, 7));
	shackle.LineTo(GridPoint(frame, 16.5f, 10));
	view->StrokeShape(&shackle);
}


static void
DrawCapsLockIcon(BView* view, BRect frame, rgb_color color)
{
	PrepareIcon(view, frame, color, 1.8f);
	BShape arrow;
	arrow.MoveTo(GridPoint(frame, 12, 4));
	arrow.LineTo(GridPoint(frame, 5, 11));
	arrow.LineTo(GridPoint(frame, 9, 11));
	arrow.LineTo(GridPoint(frame, 9, 16));
	arrow.LineTo(GridPoint(frame, 15, 16));
	arrow.LineTo(GridPoint(frame, 15, 11));
	arrow.LineTo(GridPoint(frame, 19, 11));
	arrow.Close();
	view->StrokeShape(&arrow);
	view->StrokeLine(GridPoint(frame, 9, 20), GridPoint(frame, 15, 20));
}


static void
DrawKeyboardIcon(BView* view, BRect frame, rgb_color color)
{
	PrepareIcon(view, frame, color, 1.6f);
	view->StrokeRect(BRect(GridPoint(frame, 2, 6), GridPoint(frame, 22, 18)));
	view->StrokeLine(GridPoint(frame, 9, 14), GridPoint(frame, 15, 14));
}


static void
DrawTagIcon(BView* view, BRect frame, rgb_color color)
{
	PrepareIcon(view, frame, color, 1.6f);
	BShape tag;
	tag.MoveTo(GridPoint(frame, 3, 12));
	tag.LineTo(GridPoint(frame, 3, 4));
	tag.LineTo(GridPoint(frame, 11, 4));
	tag.LineTo(GridPoint(frame, 21, 14));
	tag.LineTo(GridPoint(frame, 13, 22));
	tag.Close();
	view->StrokeShape(&tag);
	float radius = 1.2f * (frame.Width() + 1) / 24;
	view->StrokeEllipse(GridPoint(frame, 7.5f, 8.5f), radius, radius);
}


static void
DrawKeyIcon(BView* view, BRect frame, rgb_color color)
{
	PrepareIcon(view, frame, color, 1.8f);
	float radius = 5 * (frame.Width() + 1) / 24;
	view->StrokeEllipse(GridPoint(frame, 16, 8), radius, radius);
	view->StrokeLine(GridPoint(frame, 12.5f, 11.5f), GridPoint(frame, 3, 21));
	view->StrokeLine(GridPoint(frame, 3, 21), GridPoint(frame, 7, 21));
	view->StrokeLine(GridPoint(frame, 7, 17), GridPoint(frame, 9.5f, 19.5f));
}


static void
DrawEyeIcon(BView* view, BRect frame, rgb_color color)
{
	PrepareIcon(view, frame, color, 1.8f);
	BShape lid;
	lid.MoveTo(GridPoint(frame, 2, 12));
	lid.BezierTo(GridPoint(frame, 5, 6.5f), GridPoint(frame, 8.5f, 5), GridPoint(frame, 12, 5));
	lid.BezierTo(GridPoint(frame, 15.5f, 5), GridPoint(frame, 19, 6.5f),
		GridPoint(frame, 22, 12));
	lid.BezierTo(GridPoint(frame, 19, 17.5f), GridPoint(frame, 15.5f, 19),
		GridPoint(frame, 12, 19));
	lid.BezierTo(GridPoint(frame, 8.5f, 19), GridPoint(frame, 5, 17.5f),
		GridPoint(frame, 2, 12));
	lid.Close();
	view->StrokeShape(&lid);
	float radius = 3 * (frame.Width() + 1) / 24;
	view->StrokeEllipse(GridPoint(frame, 12, 12), radius, radius);
}


// #pragma mark - bitmaps to draw in


static BView*
StartDrawing(BBitmap* bitmap)
{
	BView* view = new BView(bitmap->Bounds(), "canvas", B_FOLLOW_NONE, B_WILL_DRAW);
	bitmap->AddChild(view);
	bitmap->Lock();
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	return view;
}


static void
FinishDrawing(BBitmap* bitmap, BView* view)
{
	view->Sync();
	bitmap->Unlock();
}


// A copy of a drawing on a plain color, with the pixels of that color made transparent. The soft
// edges are already mixed with the color and stay solid, because a button draws its icon with
// B_OP_OVER, which only leaves out transparent pixels.
static BBitmap*
ClearBase(const BBitmap& drawing, rgb_color base)
{
	BBitmap* icon = new BBitmap(drawing.Bounds(), B_RGBA32);
	int32 width = static_cast<int32>(drawing.Bounds().Width()) + 1;
	int32 height = static_cast<int32>(drawing.Bounds().Height()) + 1;
	for (int32 y = 0; y < height; y++) {
		const uint8* from = static_cast<const uint8*>(drawing.Bits()) + y * drawing.BytesPerRow();
		uint8* to = static_cast<uint8*>(icon->Bits()) + y * icon->BytesPerRow();
		for (int32 x = 0; x < width; x++, from += 4, to += 4) {
			if (from[0] == base.blue && from[1] == base.green && from[2] == base.red) {
				memcpy(to, &B_TRANSPARENT_MAGIC_RGBA32, 4);
				continue;
			}
			memcpy(to, from, 3);
			to[3] = 255;
		}
	}
	return icon;
}


BBitmap*
MakeEyeIcon(float scale, rgb_color base, rgb_color color)
{
	float size = roundf(22 * scale);
	BRect bounds(0, 0, size - 1, size - 1);
	BBitmap drawing(bounds, B_RGB32, true);
	BView* view = StartDrawing(&drawing);
	view->SetHighColor(base);
	view->FillRect(bounds);
	DrawEyeIcon(view, bounds, color);
	FinishDrawing(&drawing, view);
	return ClearBase(drawing, base);
}


// A value between two others: the first for an amount of 0, the second for 1.
static float
Mix(float first, float second, float amount)
{
	return first + (second - first) * amount;
}


// A little grain that is the same at every start: the hash of the position, between -1 and 1.
static float
Grain(int32 x, int32 y)
{
	uint32 value = static_cast<uint32>(x) * 73856093u ^ static_cast<uint32>(y) * 19349663u;
	value ^= value >> 13;
	value *= 1274126177u;
	value ^= value >> 16;
	return static_cast<float>(value & 0xffff) / 32767.5f - 1;
}


// How much of the pixel at (x, y) is inside a rounded rectangle, 0 to 1.
static float
RoundedCoverage(int32 x, int32 y, int32 width, int32 height, float radius)
{
	float centerX = x + 0.5f;
	float centerY = y + 0.5f;
	float cornerX = std::min(centerX, width - centerX);
	float cornerY = std::min(centerY, height - centerY);
	if (cornerX >= radius || cornerY >= radius)
		return 1;

	float distance = sqrtf((radius - cornerX) * (radius - cornerX)
		+ (radius - cornerY) * (radius - cornerY));
	return std::max(0.0f, std::min(1.0f, radius - distance + 0.5f));
}


BBitmap*
MakeUnlockButtonFace(const char* text, float scale, int32 width, int32 height, rgb_color base,
	rgb_color color, rgb_color ink, bool pressed)
{
	BFont font = UnlockFont(kUnlockButtonSize * scale, true);
	font_height metrics;
	font.GetHeight(&metrics);
	float iconSize = roundf(18 * scale);
	float gap = roundf(8 * scale);
	float ascent = ceilf(metrics.ascent);
	float textHeight = ascent + ceilf(metrics.descent);
	float contentWidth = iconSize + gap + ceilf(font.StringWidth(text));

	// the key and the word go on the plain color first, so that the soft texture can be put
	// under them afterwards without losing the smooth edges of the letters
	BRect bounds(0, 0, width - 1, height - 1);
	BBitmap drawing(bounds, B_RGB32, true);
	BView* view = StartDrawing(&drawing);
	view->SetHighColor(color);
	view->FillRect(bounds);
	float left = floorf((width - contentWidth) / 2);
	float iconTop = floorf((height - iconSize) / 2);
	DrawKeyIcon(view, BRect(left, iconTop, left + iconSize - 1, iconTop + iconSize - 1), ink);
	view->SetFont(&font);
	view->SetLowColor(color);
	view->SetHighColor(ink);
	view->DrawString(text, BPoint(left + iconSize + gap,
		floorf((height - textHeight) / 2) + ascent));
	FinishDrawing(&drawing, view);

	BBitmap* face = new BBitmap(bounds, B_RGBA32);
	float radius = std::max(2.0f, roundf(4 * scale));
	float inkSpan = std::max(1.0f, static_cast<float>(abs(color.red - ink.red)
		+ abs(color.green - ink.green) + abs(color.blue - ink.blue)));
	for (int32 y = 0; y < height; y++) {
		const uint8* from = static_cast<const uint8*>(drawing.Bits()) + y * drawing.BytesPerRow();
		uint8* to = static_cast<uint8*>(face->Bits()) + y * face->BytesPerRow();

		// a light top and a darker bottom, the other way round while the button is held
		float down = height > 1 ? static_cast<float>(y) / (height - 1) : 0;
		if (pressed)
			down = 1 - down;
		float lighten = Mix(0.20f, 0.0f, down);
		float darken = Mix(0.0f, 0.16f, down);
		if (pressed)
			darken += 0.10f;

		for (int32 x = 0; x < width; x++, from += 4, to += 4) {
			float coverage = RoundedCoverage(x, y, width, height, radius);
			if (coverage <= 0) {
				memcpy(to, &B_TRANSPARENT_MAGIC_RGBA32, 4);
				continue;
			}

			// how much of this pixel is the word and the key: 0 on the plain color
			float strength = static_cast<float>(abs(color.red - from[2])
				+ abs(color.green - from[1]) + abs(color.blue - from[0])) / inkSpan;
			strength = std::min(1.0f, strength);

			// a bright line along the top edge and a dark one along the bottom
			float edge = 0;
			if (y == 0)
				edge = 0.28f;
			else if (y == height - 1)
				edge = -0.2f;
			float grain = Grain(x, y) * 0.035f;

			float channels[3] = { static_cast<float>(color.blue), static_cast<float>(color.green),
				static_cast<float>(color.red) };
			float inks[3]
				= { static_cast<float>(ink.blue), static_cast<float>(ink.green),
					static_cast<float>(ink.red) };
			float edges[3]
				= { static_cast<float>(base.blue), static_cast<float>(base.green),
					static_cast<float>(base.red) };
			for (int32 i = 0; i < 3; i++) {
				float value = Mix(channels[i], 255, lighten);
				value = Mix(value, 0, darken);
				if (edge > 0)
					value = Mix(value, 255, edge);
				else if (edge < 0)
					value = Mix(value, 0, -edge);
				value = value * (1 + grain);
				value = Mix(value, inks[i], strength);
				value = Mix(edges[i], value, coverage);
				to[i] = static_cast<uint8>(std::max(0.0f, std::min(255.0f, value + 0.5f)));
			}
			to[3] = 255;
		}
	}
	return face;
}


// #pragma mark - the backdrop


BFont
UnlockFont(float size, bool bold)
{
	BFont font(bold ? be_bold_font : be_plain_font);
	font.SetSize(size);
	return font;
}


static void
DrawText(BView* view, const char* text, BPoint at, const BFont& font, rgb_color color)
{
	view->SetFont(&font);
	view->SetHighColor(color);
	view->DrawString(text, at);
}


static void
DrawTab(BView* view, const UnlockLayout& layout, const UnlockTexts& texts, float scale)
{
	float radius = roundf(6 * scale);
	view->SetHighColor(ui_color(B_WINDOW_TAB_COLOR));
	view->FillRoundRect(layout.tab, radius, radius);
	// only the top corners are round
	BRect lower(layout.tab);
	lower.top += radius;
	view->FillRect(lower);

	rgb_color color = ui_color(B_WINDOW_TEXT_COLOR);
	DrawLockIcon(view, layout.tabIcon, color);
	DrawText(view, texts.title, layout.tabText, UnlockFont(kUnlockTabSize * scale, true), color);
}


// The poem is on the bare photo, which can be bright, so it gets a shadow.
static void
DrawPoem(BView* view, const UnlockLayout& layout, float scale)
{
	const rgb_color kShadow = {0, 0, 0, 170};
	const rgb_color kText = {200, 206, 216, 255};
		// the color of the saver's small texts
	BFont font = UnlockFont(kUnlockPoemSize * scale);
	font.SetFace(B_ITALIC_FACE);
	for (int32 i = 0; i < kUnlockPoemLines; i++) {
		BPoint at = layout.poem[i];
		at.x -= roundf(font.StringWidth(kPoem[i]) / 2);
		DrawText(view, kPoem[i], at + BPoint(1, 1), font, kShadow);
		DrawText(view, kPoem[i], at, font, kText);
	}
}


BBitmap*
MakeUnlockBackdrop(const BBitmap* glass, const UnlockLayout& layout, const UnlockTexts& texts,
	float scale, bool capsLock)
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color soft = MixColor(text, panel, 16);
	rgb_color softer = MixColor(text, panel, 32);

	BBitmap* backdrop = new BBitmap(layout.window, B_RGB32, true);
	BView* view = StartDrawing(backdrop);
	view->SetDrawingMode(B_OP_COPY);
	view->DrawBitmap(glass, B_ORIGIN);

	DrawLeaf(view, layout.leaf, layout.leafSize, ui_color(B_CONTROL_HIGHLIGHT_COLOR));
	view->SetDrawingMode(B_OP_ALPHA);
		// drawing the leaf puts back the copy mode
	DrawTab(view, layout, texts, scale);
	DrawText(view, texts.title, layout.title, UnlockFont(kUnlockTitleSize * scale, true), text);
	DrawText(view, texts.label, layout.label, UnlockFont(kUnlockLabelSize * scale), soft);

	BFont font = UnlockFont(kUnlockSmallSize * scale);
	if (capsLock) {
		rgb_color accent = ui_color(B_CONTROL_MARK_COLOR);
		DrawCapsLockIcon(view, layout.capsLockIcon, accent);
		DrawText(view, "Caps Lock is on", layout.capsLockText, font, accent);
	}

	if (!texts.keymap.IsEmpty()) {
		view->SetPenSize(1);
		view->SetHighColor(MixColor(panel, text, 15));
		BRect box = layout.keymap.InsetByCopy(0.5f, 0.5f);
		view->StrokeRoundRect(box, kFieldRadius, kFieldRadius);
		DrawKeyboardIcon(view, layout.keymapIcon, softer);
		BString keymap(texts.keymap);
		font.TruncateString(&keymap, B_TRUNCATE_END, layout.keymap.right - layout.keymapText.x);
		DrawText(view, keymap, layout.keymapText, font, soft);
	}

	if (!texts.owner.IsEmpty()) {
		DrawTagIcon(view, layout.ownerIcon, softer);
		BString owner(texts.owner);
		font.TruncateString(&owner, B_TRUNCATE_END, layout.ownerWidth);
		DrawText(view, owner, layout.ownerText, font, softer);
	}

	if (texts.poem)
		DrawPoem(view, layout, scale);
	FinishDrawing(backdrop, view);
	return backdrop;
}
