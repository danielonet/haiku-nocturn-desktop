/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef KEYBOARD_VIEW_H
#define KEYBOARD_VIEW_H


#include <vector>

#include <Keymap.h>
#include <String.h>
#include <View.h>

#include "KeyboardLayout.h"


// A picture of the keyboard that shows what each key gives in the key map, with the modifier keys
// that are down now, and lights the keys as they are pressed. It takes its colors from the
// system colors, so it is light on a light palette (Sepia) and dark on the dark ones.
class KeyboardView : public BView {
public:
								KeyboardView();

	virtual	void				Draw(BRect update);
	virtual	void				GetPreferredSize(float* width, float* height);

			void				SetKeymap(const BKeymap* keymap);
			void				SetIso(bool iso);
			void				SetDeadKey(uint8 deadKey);

	// Looks at the keyboard and redraws when a key or a modifier changed.
			void				Poll();

private:
			BString				_LabelFor(uint32 code, bool* isDeadKey, bool* isSecondKey) const;
			void				_DrawArrow(BRect rect, ArrowDirection direction, rgb_color color);

			const BKeymap*		fKeymap;
			std::vector<KeyCap>	fKeys;
			bool				fIso;
			uint8				fDeadKey;
			uint32				fModifiers;
			bool				fDown[256];
};


#endif	// KEYBOARD_VIEW_H
