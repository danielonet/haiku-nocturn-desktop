/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_PALETTE_H
#define NOCTURNE_PALETTE_H


// Nocturne palettes: the dark, sepia and dracula color sets from design/index.html,
// mapped to Haiku's system color roles.

#include <InterfaceDefs.h>
#include <String.h>

class BMessage;

namespace Nocturne {

enum PaletteKind {
	kDark = 0,
	kSepia = 1,
	kDracula = 2
};


// Colors the mockups name, independent of Haiku's roles.
struct Palette {
	rgb_color desktop, input, body, panel, header, raised, inactiveTab, hover, hairline, accent,
		accentText, onTab, selection, text, text2, text3, success, failure;
};


// The seven accent colors offered in Nocturne Settings.
extern const char* const kAccentNames[7];
int32 AccentIndexFor(const char* name);

Palette PaletteFor(PaletteKind kind, int32 accentIndex = 0);

// Fills a BMessage in the format set_ui_colors() takes.
void BuildUIColors(const Palette& p, BMessage* into);

// Applies a palette to the running system (app_server), live.
status_t ApplyPalette(PaletteKind kind, int32 accentIndex);

// Puts Haiku's own colors back, live.
status_t ApplyStockColors();

PaletteKind KindFromName(const char* name);
const char* NameForKind(PaletteKind kind);

rgb_color Hex(uint32 rgb);

}	// namespace Nocturne


#endif	// NOCTURNE_PALETTE_H
