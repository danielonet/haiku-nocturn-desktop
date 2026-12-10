/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_TERMINAL_H
#define NOCTURNE_TERMINAL_H


// Terminal follows the Nocturne palette and the font set. Terminal reads its look from
// ~/config/settings/Terminal/Default when it starts, so windows that are already open keep the
// look they had. Only the colors and the font are written; every other key is left alone.

#include <SupportDefs.h>

#include "NocturnePalette.h"

namespace Nocturne {

// Writes the colors of the Nocturne Dark or Nocturne Sepia theme, the accent as cursor and
// selection, and the fixed font of the saved font set.
status_t ApplyTerminalLook(PaletteKind kind, int32 accentIndex);

// Changes the font, when the Nocturne look is on.
status_t ApplyTerminalFont(int32 fontSetIndex);

// Removes the colors and the font that Nocturne wrote, so Terminal falls back to Haiku's own.
status_t RestoreTerminalLook();

}	// namespace Nocturne


#endif	// NOCTURNE_TERMINAL_H
