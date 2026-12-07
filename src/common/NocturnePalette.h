// Nocturne palettes: the dark and sepia color sets from design/index.html,
// mapped to Haiku's system color roles.
#ifndef NOCTURNE_PALETTE_H
#define NOCTURNE_PALETTE_H

#include <InterfaceDefs.h>
#include <String.h>

class BMessage;

namespace Nocturne {

enum PaletteKind { kDark = 0, kSepia = 1 };

// Colors the mockups name, independent of Haiku's roles.
struct Palette {
	rgb_color desktop, input, body, panel, header, raised, inactiveTab,
		hover, hairline, accent, accentText, onTab, selection, text,
		text2, text3, success, failure;
};

// The seven accent colors offered in Nocturne Settings.
extern const char* const kAccentNames[7];
int AccentIndexFor(const char* name);

Palette PaletteFor(PaletteKind kind, int accentIndex = 0);

// Fills a BMessage in the format set_ui_colors() takes.
void BuildUIColors(const Palette& p, BMessage* into);

// Applies a palette to the running system (app_server), live.
status_t ApplyPalette(PaletteKind kind, int accentIndex);

PaletteKind KindFromName(const char* name);
const char* NameForKind(PaletteKind kind);

rgb_color Hex(uint32 rgb);

}	// namespace Nocturne

#endif
