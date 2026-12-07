// Font sets: Inter with JetBrains Mono (Nocturne default), IBM Plex, DejaVu
// and Haiku's own Noto. A set fills Haiku's plain, bold, fixed and menu fonts.
#ifndef NOCTURNE_FONTS_H
#define NOCTURNE_FONTS_H

namespace Nocturne {

struct FontSet {
	const char* name;
	const char *plainFamily, *plainStyle, *boldFamily, *boldStyle,
		*fixedFamily, *fixedStyle;
	const char* package;
};

extern const FontSet kFontSets[];
extern const int kFontSetCount;

bool FontSetAvailable(const FontSet& set);

// Returns false, and changes nothing, when a font of the set is missing.
bool ApplyFontSet(int index, float size);

}	// namespace Nocturne

#endif
