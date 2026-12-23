/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "KeyboardLayout.h"


static const float kWidth = 22.5f;
static const float kHeight = 6.5f;

// the rows of the main block
static const float kRow1 = 1.5f;
static const float kRow2 = 2.5f;
static const float kRow3 = 3.5f;
static const float kRow4 = 4.5f;
static const float kRow5 = 5.5f;

// where the block of the navigation keys and the keypad begin
static const float kNavigation = 15.25f;
static const float kKeypad = 18.5f;


namespace {

class Builder {
public:
	Builder(std::vector<KeyCap>& keys)
		:
		fKeys(keys)
	{
	}

	void Add(uint32 code, float left, float top, float width = 1, float height = 1,
		const char* name = NULL, bool accent = false)
	{
		KeyCap key = {code, left, top, width, height, name, accent};
		fKeys.push_back(key);
	}

	// keys of the same row that run one after the other
	void Run(const uint32* codes, int32 count, float left, float top)
	{
		for (int32 i = 0; i < count; i++)
			Add(codes[i], left + i, top);
	}

private:
	std::vector<KeyCap>&	fKeys;
};

}	// namespace


void
BuildKeyboardLayout(bool iso, std::vector<KeyCap>& keys)
{
	keys.clear();
	Builder builder(keys);

	// function keys
	builder.Add(0x01, 0, 0, 1, 1, "ESC", true);
	for (uint32 i = 0; i < 12; i++) {
		static const float kStart[] = {2, 6.5f, 11};
		static const char* const kNames[] = {"F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9",
			"F10", "F11", "F12"};
		builder.Add(0x02 + i, kStart[i / 4] + (i % 4), 0, 1, 1, kNames[i]);
	}
	builder.Add(0x0e, kNavigation, 0, 1, 1, "PRT");
	builder.Add(0x0f, kNavigation + 1, 0, 1, 1, "SCR");
	builder.Add(0x10, kNavigation + 2, 0, 1, 1, "PAU");

	// the number row
	for (uint32 i = 0; i < 13; i++)
		builder.Add(0x11 + i, i, kRow1);
	builder.Add(0x1e, 13, kRow1, 2, 1, "BKSP", true);
	builder.Add(0x1f, kNavigation, kRow1, 1, 1, "INS");
	builder.Add(0x20, kNavigation + 1, kRow1, 1, 1, "HOME");
	builder.Add(0x21, kNavigation + 2, kRow1, 1, 1, "PGUP");
	builder.Add(0x22, kKeypad, kRow1, 1, 1, "NUM");
	builder.Add(0x23, kKeypad + 1, kRow1);
	builder.Add(0x24, kKeypad + 2, kRow1);
	builder.Add(0x25, kKeypad + 3, kRow1);

	// Tab and the top letter row
	builder.Add(0x26, 0, kRow2, 1.5f, 1, "TAB");
	for (uint32 i = 0; i < 12; i++)
		builder.Add(0x27 + i, 1.5f + i, kRow2);
	if (iso)
		builder.Add(0x47, 13.75f, kRow2, 1.25f, 2, "ENTER", true);
	else
		builder.Add(0x33, 13.5f, kRow2, 1.5f);
	builder.Add(0x34, kNavigation, kRow2, 1, 1, "DEL");
	builder.Add(0x35, kNavigation + 1, kRow2, 1, 1, "END");
	builder.Add(0x36, kNavigation + 2, kRow2, 1, 1, "PGDN");
	builder.Add(0x37, kKeypad, kRow2);
	builder.Add(0x38, kKeypad + 1, kRow2);
	builder.Add(0x39, kKeypad + 2, kRow2);
	builder.Add(0x3a, kKeypad + 3, kRow2, 1, 2);

	// Caps Lock and the home row
	builder.Add(0x3b, 0, kRow3, 1.75f, 1, "CAPS");
	for (uint32 i = 0; i < 11; i++)
		builder.Add(0x3c + i, 1.75f + i, kRow3);
	if (iso)
		builder.Add(0x33, 12.75f, kRow3);
	else
		builder.Add(0x47, 12.75f, kRow3, 2.25f, 1, "ENTER", true);
	builder.Add(0x48, kKeypad, kRow3);
	builder.Add(0x49, kKeypad + 1, kRow3);
	builder.Add(0x4a, kKeypad + 2, kRow3);

	// the bottom letter row
	if (iso) {
		builder.Add(0x4b, 0, kRow4, 1.25f, 1, "SHIFT");
		builder.Add(0x69, 1.25f, kRow4);
	} else
		builder.Add(0x4b, 0, kRow4, 2.25f, 1, "SHIFT");
	for (uint32 i = 0; i < 10; i++)
		builder.Add(0x4c + i, 2.25f + i, kRow4);
	builder.Add(0x56, 12.25f, kRow4, 2.75f, 1, "SHIFT");
	builder.Add(0x57, kNavigation + 1, kRow4, 1, 1, "", true);
	builder.Add(0x58, kKeypad, kRow4);
	builder.Add(0x59, kKeypad + 1, kRow4);
	builder.Add(0x5a, kKeypad + 2, kRow4);
	builder.Add(0x5b, kKeypad + 3, kRow4, 1, 2, "ENTER", true);

	// the keys around the space bar
	builder.Add(0x5c, 0, kRow5, 1.25f, 1, "CTRL");
	builder.Add(0x66, 1.25f, kRow5, 1.25f, 1, "OPT");
	builder.Add(0x5d, 2.5f, kRow5, 1.25f, 1, "CMD");
	builder.Add(0x5e, 3.75f, kRow5, 6.25f);
	builder.Add(0x67, 10, kRow5, 1.25f, 1, "CMD");
	builder.Add(0x5f, 11.25f, kRow5, 1.25f, 1, "OPT");
	builder.Add(0x68, 12.5f, kRow5, 1.25f, 1, "MENU");
	builder.Add(0x60, 13.75f, kRow5, 1.25f, 1, "CTRL");
	builder.Add(0x61, kNavigation, kRow5, 1, 1, "", true);
	builder.Add(0x62, kNavigation + 1, kRow5, 1, 1, "", true);
	builder.Add(0x63, kNavigation + 2, kRow5, 1, 1, "", true);
	builder.Add(0x64, kKeypad, kRow5, 2);
	builder.Add(0x65, kKeypad + 2, kRow5);
}


float
KeyboardLayoutWidth()
{
	return kWidth;
}


float
KeyboardLayoutHeight()
{
	return kHeight;
}


ArrowDirection
ArrowFor(uint32 code)
{
	switch (code) {
		case 0x57:
			return kArrowUp;
		case 0x62:
			return kArrowDown;
		case 0x61:
			return kArrowLeft;
		case 0x63:
			return kArrowRight;
		default:
			return kNoArrow;
	}
}
