/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef KEYMAP_BYTES_H
#define KEYMAP_BYTES_H


#include <vector>

#include <SupportDefs.h>


// What a key map file holds that Nocturne Keymap changes itself, read and written without the
// system's key map classes so it can be checked on bytes. The file is Haiku's key_map structure,
// each number stored big endian: version, the keys of Caps Lock, Scroll Lock and Num Lock, of
// the shift, command, control and option keys, and the menu key.

enum KeymapModifierKey {
	kCapsKey = 1,
	kScrollKey,
	kNumKey,
	kLeftShiftKey,
	kRightShiftKey,
	kLeftCommandKey,
	kRightCommandKey,
	kLeftControlKey,
	kRightControlKey,
	kLeftOptionKey,
	kRightOptionKey,
	kMenuKey
};

// the key code stored for one of those keys, 0 when the data is too short
uint32 ModifierKeyCode(const std::vector<char>& data, KeymapModifierKey which);

// Swaps the Command keys with the Control keys, the "Windows/Linux mode" of the shortcuts. The
// same call turns it back. False when the data is too short to be a key map.
bool SwapControlAndCommand(std::vector<char>& data);

// True when the left Command key of the map has the code that Haiku gives the Control key.
bool ShortcutsSwapped(const std::vector<char>& data);

// Whether the data is long enough to be a key map.
bool LooksLikeKeymap(const std::vector<char>& data);


#endif	// KEYMAP_BYTES_H
