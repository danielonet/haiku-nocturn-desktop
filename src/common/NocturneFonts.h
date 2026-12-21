/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_FONTS_H
#define NOCTURNE_FONTS_H


#include <SupportDefs.h>

// Font sets: Inter with JetBrains Mono (Nocturne default), IBM Plex, DejaVu
// and Haiku's own Noto. A set fills Haiku's plain, bold, fixed and menu fonts.

namespace Nocturne {

struct FontSet {
	const char* name;
	const char* plainFamily;
	const char* plainStyle;
	const char* boldFamily;
	const char* boldStyle;
	const char* fixedFamily;
	const char* fixedStyle;
	const char* package;
};


extern const FontSet kFontSets[];
extern const int32 kFontSetCount;

bool FontSetAvailable(const FontSet& set);

// Returns false, and changes nothing, when a font of the set is missing.
bool ApplyFontSet(int32 index, float size);

}	// namespace Nocturne


#endif	// NOCTURNE_FONTS_H
