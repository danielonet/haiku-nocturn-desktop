/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Checks the parts of Keymap that need no window: the keys of the picture and the changes to the
// bytes of a key map. `make test`, then ./KeymapTest.


#include <set>
#include <vector>

#include "KeyboardLayout.h"
#include "KeymapBytes.h"
#include "NocturneTest.h"


static void
PutNumber(std::vector<char>& data, int32 index, uint32 value)
{
	for (int32 i = 0; i < 4; i++)
		data[index * 4 + i] = static_cast<char>(value >> (24 - 8 * i));
}


static std::vector<char>
HaikuKeymap()
{
	std::vector<char> data(14 * 4 + 12 * 128 * 4, 0);
	PutNumber(data, 0, 3);
	PutNumber(data, kCapsKey, 0x3b);
	PutNumber(data, kLeftShiftKey, 0x4b);
	PutNumber(data, kLeftCommandKey, 0x5d);
	PutNumber(data, kRightCommandKey, 0x67);
	PutNumber(data, kRightOptionKey, 0x5f);
	PutNumber(data, kLeftControlKey, 0x5c);
	PutNumber(data, kRightControlKey, 0x60);
	return data;
}


static void
TestLayout()
{
	for (int32 iso = 0; iso < 2; iso++) {
		std::vector<KeyCap> keys;
		BuildKeyboardLayout(iso != 0, keys);
		NOCTURNE_CHECK(static_cast<int32>(keys.size()) == (iso != 0 ? 105 : 104));

		// no key code twice, every key inside the picture, no two keys on top of each other
		std::set<uint32> codes;
		bool inside = true;
		bool apart = true;
		for (size_t i = 0; i < keys.size(); i++) {
			codes.insert(keys[i].code);
			if (keys[i].left < 0 || keys[i].top < 0
				|| keys[i].left + keys[i].width > KeyboardLayoutWidth() + 0.001f
				|| keys[i].top + keys[i].height > KeyboardLayoutHeight() + 0.001f) {
				inside = false;
			}
			for (size_t j = i + 1; j < keys.size(); j++) {
				bool across = keys[i].left < keys[j].left + keys[j].width - 0.001f
					&& keys[j].left < keys[i].left + keys[i].width - 0.001f;
				bool down = keys[i].top < keys[j].top + keys[j].height - 0.001f
					&& keys[j].top < keys[i].top + keys[i].height - 0.001f;
				if (across && down)
					apart = false;
			}
		}
		NOCTURNE_CHECK(static_cast<int32>(codes.size()) == static_cast<int32>(keys.size()));
		NOCTURNE_CHECK(inside);
		NOCTURNE_CHECK(apart);
		// the key between the left shift key and Z is only on the ISO keyboard
		NOCTURNE_CHECK((codes.count(0x69) != 0) == (iso != 0));
	}
	NOCTURNE_CHECK(ArrowFor(0x57) == kArrowUp);
	NOCTURNE_CHECK(ArrowFor(0x62) == kArrowDown);
	NOCTURNE_CHECK(ArrowFor(0x61) == kArrowLeft);
	NOCTURNE_CHECK(ArrowFor(0x63) == kArrowRight);
	NOCTURNE_CHECK(ArrowFor(0x47) == kNoArrow);
}


static void
TestBytes()
{
	std::vector<char> data = HaikuKeymap();
	NOCTURNE_CHECK(LooksLikeKeymap(data));
	NOCTURNE_CHECK(static_cast<int32>(ModifierKeyCode(data, kLeftCommandKey)) == 0x5d);
	NOCTURNE_CHECK(!ShortcutsSwapped(data));

	NOCTURNE_CHECK(SwapControlAndCommand(data));
	NOCTURNE_CHECK(static_cast<int32>(ModifierKeyCode(data, kLeftCommandKey)) == 0x5c);
	NOCTURNE_CHECK(static_cast<int32>(ModifierKeyCode(data, kRightCommandKey)) == 0x60);
	NOCTURNE_CHECK(static_cast<int32>(ModifierKeyCode(data, kLeftControlKey)) == 0x5d);
	NOCTURNE_CHECK(static_cast<int32>(ModifierKeyCode(data, kRightControlKey)) == 0x67);
	NOCTURNE_CHECK(ShortcutsSwapped(data));
	// the other keys are not touched
	NOCTURNE_CHECK(static_cast<int32>(ModifierKeyCode(data, kCapsKey)) == 0x3b);
	NOCTURNE_CHECK(static_cast<int32>(ModifierKeyCode(data, kLeftShiftKey)) == 0x4b);

	// the same call turns it back, to the same bytes
	NOCTURNE_CHECK(SwapControlAndCommand(data));
	NOCTURNE_CHECK(data == HaikuKeymap());

	std::vector<char> shortData(100, 0);
	NOCTURNE_CHECK(!LooksLikeKeymap(shortData));
	NOCTURNE_CHECK(!SwapControlAndCommand(shortData));
	NOCTURNE_CHECK(static_cast<int32>(ModifierKeyCode(shortData, kCapsKey)) == 0);
}


int
main()
{
	TestLayout();
	TestBytes();
	return NocturneTestResult();
}
