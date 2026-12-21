/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_DRAWING_H
#define NOCTURNE_DRAWING_H


#include <GraphicsDefs.h>


namespace Nocturne {

// "percent" of the way from "first" to "second", 0 to 100
rgb_color MixColor(rgb_color first, rgb_color second, int32 percent);

// The surface of a card: a little lighter than the window on a dark one, and darker on a light
// one. tint_color() jumps too far on a dark window.
rgb_color CardColor();

}	// namespace Nocturne


#endif	// NOCTURNE_DRAWING_H
