#include "NocturneFonts.h"

#include <Font.h>
#include <string.h>

// private font call, declared by Appearance the same way
extern void _set_system_font_(const char* which, font_family family,
	font_style style, float size);

namespace Nocturne {

const FontSet kFontSets[] = {
	{ "Inter with JetBrains Mono (Nocturne default)", "Inter", "Regular",
		"Inter", "SemiBold", "JetBrains Mono", "Regular", "inter" },
	{ "IBM Plex Sans with IBM Plex Mono", "IBM Plex Sans", "Regular",
		"IBM Plex Sans", "Bold", "IBM Plex Mono", "Regular", "ibm_plex" },
	{ "DejaVu Sans with DejaVu Sans Mono", "DejaVu Sans", "Book",
		"DejaVu Sans", "Bold", "DejaVu Sans Mono", "Book", "dejavu" },
	{ "Noto Sans with Noto Sans Mono (Haiku default)", "Noto Sans", "Regular",
		"Noto Sans", "Bold", "Noto Sans Mono", "Regular", "noto" },
};
const int kFontSetCount = sizeof(kFontSets) / sizeof(kFontSets[0]);


static bool
HasStyle(const char* family, const char* style)
{
	int32 styles = count_font_styles((char*)family);
	for (int32 i = 0; i < styles; i++) {
		font_style name;
		uint32 flags;
		if (get_font_style((char*)family, i, &name, &flags) == B_OK
			&& strcmp(name, style) == 0)
			return true;
	}
	return false;
}


bool
FontSetAvailable(const FontSet& set)
{
	return HasStyle(set.plainFamily, set.plainStyle)
		&& HasStyle(set.boldFamily, set.boldStyle)
		&& HasStyle(set.fixedFamily, set.fixedStyle);
}


bool
ApplyFontSet(int index, float size)
{
	if (index < 0 || index >= kFontSetCount)
		return false;
	const FontSet& s = kFontSets[index];
	if (!FontSetAvailable(s))
		return false;
	_set_system_font_("plain", (char*)s.plainFamily, (char*)s.plainStyle, size);
	_set_system_font_("bold", (char*)s.boldFamily, (char*)s.boldStyle, size);
	_set_system_font_("fixed", (char*)s.fixedFamily, (char*)s.fixedStyle, size);
	_set_system_font_("menu", (char*)s.plainFamily, (char*)s.plainStyle, size);
	return true;
}



}	// namespace Nocturne
