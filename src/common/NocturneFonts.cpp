/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NocturneFonts.h"

#include <string.h>

#include <Font.h>

#include "NocturneTerminal.h"

// private font call, declared by Appearance the same way
extern void _set_system_font_(const char* which, font_family family, font_style style, float size);

namespace Nocturne {

const FontSet kFontSets[] = {
	{"Inter with JetBrains Mono (Nocturne default)", "Inter", "Regular", "Inter", "SemiBold",
		"JetBrains Mono", "Regular", "inter"},
	{"IBM Plex Sans with IBM Plex Mono", "IBM Plex Sans", "Regular", "IBM Plex Sans", "Bold",
		"IBM Plex Mono", "Regular", "ibm_plex"},
	{"DejaVu Sans with DejaVu Sans Mono", "DejaVu Sans", "Book", "DejaVu Sans", "Bold",
		"DejaVu Sans Mono", "Book", "dejavu"},
	{"Noto Sans with Noto Sans Mono (Haiku default)", "Noto Sans", "Regular", "Noto Sans", "Bold",
		"Noto Sans Mono", "Regular", "noto"},
};
const int32 kFontSetCount = sizeof(kFontSets) / sizeof(kFontSets[0]);

static bool
HasStyle(const char* family, const char* style)
{
	int32 styles = count_font_styles(const_cast<char*>(family));
	for (int32 i = 0; i < styles; i++) {
		font_style name;
		uint32 flags;
		if (get_font_style(const_cast<char*>(family), i, &name, &flags) == B_OK
			&& strcmp(name, style) == 0)
			return true;
	}
	return false;
}


bool
FontSetAvailable(const FontSet& set)
{
	return HasStyle(set.plainFamily, set.plainStyle) && HasStyle(set.boldFamily, set.boldStyle)
		&& HasStyle(set.fixedFamily, set.fixedStyle);
}


bool
ApplyFontSet(int32 index, float size)
{
	if (index < 0 || index >= kFontSetCount)
		return false;
	const FontSet& s = kFontSets[index];
	if (!FontSetAvailable(s))
		return false;
	_set_system_font_(
		"plain", const_cast<char*>(s.plainFamily), const_cast<char*>(s.plainStyle), size);
	_set_system_font_(
		"bold", const_cast<char*>(s.boldFamily), const_cast<char*>(s.boldStyle), size);
	_set_system_font_(
		"fixed", const_cast<char*>(s.fixedFamily), const_cast<char*>(s.fixedStyle), size);
	_set_system_font_(
		"menu", const_cast<char*>(s.plainFamily), const_cast<char*>(s.plainStyle), size);
	ApplyTerminalFont(index);
	return true;
}


}	// namespace Nocturne
