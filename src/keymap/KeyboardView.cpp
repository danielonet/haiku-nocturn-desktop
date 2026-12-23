/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "KeyboardView.h"

#include <ctype.h>
#include <math.h>
#include <string.h>

#include <algorithm>

#include <Font.h>
#include <InterfaceDefs.h>

#include "NocturneDrawing.h"


using Nocturne::MixColor;


static const float kUnit = 28;


static bool
IsLight(rgb_color color)
{
	return (color.red * 299 + color.green * 587 + color.blue * 114) / 1000 > 150;
}


KeyboardView::KeyboardView()
	:
	BView("keyboard", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fKeymap(NULL),
	fIso(false),
	fDeadKey(0),
	fModifiers(0)
{
	SetViewColor(B_TRANSPARENT_COLOR);
	memset(fDown, 0, sizeof(fDown));
	BuildKeyboardLayout(fIso, fKeys);
}


void
KeyboardView::GetPreferredSize(float* width, float* height)
{
	*width = kUnit * KeyboardLayoutWidth();
	*height = kUnit * KeyboardLayoutHeight();
}


void
KeyboardView::SetKeymap(const BKeymap* keymap)
{
	fKeymap = keymap;
	Invalidate();
}


void
KeyboardView::SetIso(bool iso)
{
	if (fIso == iso)
		return;
	fIso = iso;
	BuildKeyboardLayout(fIso, fKeys);
	Invalidate();
}


void
KeyboardView::SetDeadKey(uint8 deadKey)
{
	fDeadKey = deadKey;
	Invalidate();
}


void
KeyboardView::Poll()
{
	uint32 modifierState = modifiers();
	key_info info;
	bool changed = modifierState != fModifiers;
	fModifiers = modifierState;
	if (get_key_info(&info) == B_OK) {
		for (int32 code = 0; code < 128; code++) {
			bool down = (info.key_states[code >> 3] & (1 << (7 - (code & 7)))) != 0;
			if (down != fDown[code]) {
				fDown[code] = down;
				changed = true;
			}
		}
	}
	if (changed)
		Invalidate();
}


// The keys of the keypad give a cursor key while Num Lock is off, which has no character, so the
// picture shows the digit that is printed on them.
static const char*
KeypadDigit(uint32 code)
{
	switch (code) {
		case 0x37: return "7";
		case 0x38: return "8";
		case 0x39: return "9";
		case 0x48: return "4";
		case 0x49: return "5";
		case 0x4a: return "6";
		case 0x58: return "1";
		case 0x59: return "2";
		case 0x5a: return "3";
		case 0x64: return "0";
		case 0x65: return ".";
		default: return NULL;
	}
}


// What the key shows with the modifiers that are down: the characters the map gives it, in
// capitals for a letter, which is how a keyboard is drawn.
BString
KeyboardView::_LabelFor(uint32 code, bool* isDeadKey, bool* isSecondKey) const
{
	BString label;
	*isDeadKey = false;
	*isSecondKey = false;
	if (fKeymap == NULL)
		return label;

	bool enabled = false;
	*isDeadKey = fKeymap->DeadKey(code, fModifiers, &enabled) != 0;
	*isSecondKey = fDeadKey != 0 && fKeymap->IsDeadSecondKey(code, fModifiers, fDeadKey);

	char* chars = NULL;
	int32 length = 0;
	fKeymap->GetChars(code, fModifiers, fDeadKey, &chars, &length);
	if (chars != NULL && length > 0) {
		unsigned char first = static_cast<unsigned char>(chars[0]);
		bool plain = (fModifiers & (B_SHIFT_KEY | B_CAPS_LOCK | B_OPTION_KEY)) == 0;
		if (length == 1 && first > 0x20 && first < 0x7f)
			label << static_cast<char>(plain ? toupper(first) : first);
		else if (length > 1 && first >= 0xc2)
			label.SetTo(chars, length);
	}
	delete[] chars;
	if (label.Length() == 0 && KeypadDigit(code) != NULL)
		label = KeypadDigit(code);
	return label;
}


void
KeyboardView::_DrawArrow(BRect rect, ArrowDirection direction, rgb_color color)
{
	float size = floorf(std::min(rect.Width(), rect.Height()) * 0.22f);
	BPoint middle((rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2);
	BPoint a, b, c;
	switch (direction) {
		case kArrowUp:
			a = BPoint(middle.x, middle.y - size);
			b = BPoint(middle.x - size, middle.y + size * 0.6f);
			c = BPoint(middle.x + size, middle.y + size * 0.6f);
			break;
		case kArrowDown:
			a = BPoint(middle.x, middle.y + size);
			b = BPoint(middle.x - size, middle.y - size * 0.6f);
			c = BPoint(middle.x + size, middle.y - size * 0.6f);
			break;
		case kArrowLeft:
			a = BPoint(middle.x - size, middle.y);
			b = BPoint(middle.x + size * 0.6f, middle.y - size);
			c = BPoint(middle.x + size * 0.6f, middle.y + size);
			break;
		default:
			a = BPoint(middle.x + size, middle.y);
			b = BPoint(middle.x - size * 0.6f, middle.y - size);
			c = BPoint(middle.x - size * 0.6f, middle.y + size);
			break;
	}
	SetHighColor(color);
	FillTriangle(a, b, c);
}


void
KeyboardView::Draw(BRect update)
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	rgb_color onAccent = ui_color(B_CONTROL_MARK_COLOR);
	bool light = IsLight(panel);
	rgb_color white = make_color(255, 255, 255);
	rgb_color black = make_color(0, 0, 0);

	rgb_color keyFill = light ? MixColor(panel, white, 60) : MixColor(panel, text, 10);
	rgb_color keyEdge = light ? MixColor(panel, black, 24) : MixColor(panel, text, 24);
	rgb_color accentFill = MixColor(panel, accent, light ? 70 : 82);
	rgb_color deadColor = light ? MixColor(accent, black, 35) : accent;

	SetHighColor(panel);
	FillRect(Bounds());

	BRect bounds = Bounds();
	float unit = floorf(std::min(bounds.Width() / KeyboardLayoutWidth(),
		bounds.Height() / KeyboardLayoutHeight()));
	if (unit < 8)
		unit = 8;
	float left = floorf((bounds.Width() - unit * KeyboardLayoutWidth()) / 2);
	float top = floorf((bounds.Height() - unit * KeyboardLayoutHeight()) / 2);
	float gap = std::max(2.0f, floorf(unit * 0.08f));
	float radius = std::max(3.0f, floorf(unit * 0.14f));
	float depth = std::max(3.0f, floorf(unit * 0.12f));
	float side = std::max(1.0f, floorf(depth / 2));
	float bevel = std::max(1.0f, floorf(unit * 0.05f));

	BFont plain(be_plain_font);
	plain.SetSize(unit * 0.40f);
	BFont bold(be_bold_font);
	bold.SetSize(unit * 0.26f);
	font_height plainHeight;
	plain.GetHeight(&plainHeight);
	font_height boldHeight;
	bold.GetHeight(&boldHeight);

	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	for (size_t i = 0; i < fKeys.size(); i++) {
		const KeyCap& key = fKeys[i];
		BRect rect(left + key.left * unit + gap / 2, top + key.top * unit + gap / 2,
			left + (key.left + key.width) * unit - gap / 2 - 1,
			top + (key.top + key.height) * unit - gap / 2 - 1);
		if (!rect.Intersects(update))
			continue;

		bool modifierActive = fKeymap != NULL && (fKeymap->Modifier(key.code) & fModifiers) != 0;
		bool pressed = fDown[key.code & 0xff] || modifierActive;
		bool isDeadKey = false;
		bool isSecondKey = false;
		BString label;
		if (key.name == NULL)
			label = _LabelFor(key.code, &isDeadKey, &isSecondKey);

		rgb_color fill = key.accent ? accentFill : keyFill;
		rgb_color ink = text;
		if (pressed) {
			fill = accent;
			ink = onAccent;
		} else if (isDeadKey)
			ink = deadColor;

		// A tall key like on an IBM Model M: a dark skirt, a raised face
		// with a bevel, and a dished top. Pressing sinks the face.
		rgb_color skirt = MixColor(fill, black, light ? 30 : 60);
		rgb_color bevelLight = MixColor(fill, white, light ? 70 : 28);
		rgb_color bevelDark = MixColor(fill, black, light ? 22 : 45);
		rgb_color dish = MixColor(fill, black, light ? 7 : 14);

		SetHighColor(isSecondKey ? accent : keyEdge);
		FillRoundRect(rect, radius, radius);
		SetHighColor(skirt);
		FillRoundRect(rect.InsetByCopy(1, 1), radius - 1, radius - 1);

		BRect face(rect.left + 1, rect.top + 1, rect.right - 1 - side, rect.bottom - 1 - depth);
		if (pressed)
			face.OffsetBy(0, depth - 1);
		SetHighColor(bevelDark);
		FillRoundRect(face, radius, radius);
		BRect lit(face.left, face.top, face.right - 1, face.bottom - 1);
		SetHighColor(bevelLight);
		FillRoundRect(lit, radius, radius);
		BRect plate(face.left + 1, face.top + 1, face.right - 1, face.bottom - 1);
		SetHighColor(fill);
		FillRoundRect(plate, radius - 1, radius - 1);

		BRect inner = face.InsetByCopy(bevel + 1, bevel + 1);
		SetHighColor(bevelDark);
		FillRoundRect(inner, radius - 1, radius - 1);
		SetHighColor(bevelLight);
		FillRoundRect(BRect(inner.left + 1, inner.top + 1, inner.right, inner.bottom),
			radius - 1, radius - 1);
		SetHighColor(dish);
		FillRoundRect(BRect(inner.left + 1, inner.top + 1, inner.right - 1, inner.bottom - 1),
			radius - 1, radius - 1);
		if (pressed) {
			SetHighColor(fill);
			FillRoundRect(BRect(inner.left + 2, inner.top + 2, inner.right - 2, inner.bottom - 2),
				radius - 1, radius - 1);
		}
		rect = inner;

		SetHighColor(ink);
		ArrowDirection arrow = ArrowFor(key.code);
		if (arrow != kNoArrow) {
			_DrawArrow(rect, arrow, ink);
			continue;
		}
		if (key.name != NULL && key.name[0] != '\0') {
			SetFont(&bold);
			float width = bold.StringWidth(key.name);
			DrawString(key.name, BPoint(rect.left + floorf((rect.Width() - width) / 2),
				rect.top + floorf((rect.Height() + boldHeight.ascent - boldHeight.descent) / 2)));
		} else if (label.Length() > 0) {
			SetFont(&plain);
			float width = plain.StringWidth(label.String());
			DrawString(label.String(), BPoint(rect.left + floorf((rect.Width() - width) / 2),
				rect.top
					+ floorf((rect.Height() + plainHeight.ascent - plainHeight.descent) / 2)));
		}
	}
	SetDrawingMode(B_OP_COPY);
}
