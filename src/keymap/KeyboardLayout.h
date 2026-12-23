/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef KEYBOARD_LAYOUT_H
#define KEYBOARD_LAYOUT_H


#include <vector>

#include <SupportDefs.h>


// One key of the picture of the keyboard. The position and the size are in key widths, from the
// top left of the picture.
struct KeyCap {
	uint32		code;
	float		left;
	float		top;
	float		width;
	float		height;
	// the label of a key that has no character, NULL for a key that shows what the map gives it
	const char*	name;
	// keys that are drawn in the accent color: Escape, Backspace, Enter and the arrows
	bool		accent;
};


enum ArrowDirection {
	kNoArrow = 0,
	kArrowUp,
	kArrowDown,
	kArrowLeft,
	kArrowRight
};


// The keys of a keyboard with the key codes Haiku gives them. The ISO picture has the extra
// key next to the left shift key and the tall Enter.
void BuildKeyboardLayout(bool iso, std::vector<KeyCap>& keys);

// The size of the whole picture, in key widths.
float KeyboardLayoutWidth();
float KeyboardLayoutHeight();

// Which arrow a key draws instead of a label, kNoArrow for the other keys.
ArrowDirection ArrowFor(uint32 code);


#endif	// KEYBOARD_LAYOUT_H
