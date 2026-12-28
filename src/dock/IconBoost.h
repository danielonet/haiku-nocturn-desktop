/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef ICON_BOOST_H
#define ICON_BOOST_H


// The pixel arithmetic of the lit icon under the mouse (DockIcons.cpp), apart from the bitmap.

#include <SupportDefs.h>


// Raises the color and the light of every pixel of a B_RGBA32 buffer (bytes blue, green, red,
// alpha) in place. The color moves away from the pixel's grey by `saturation` (1 keeps it), then
// everything is multiplied by `brightness` (1 keeps it), and each value stays in 0 to 255. A pixel
// with no opacity is left as it is, and so is the alpha of the others. A length that is not a
// multiple of four leaves the last bytes alone.
void BoostPixels(uint8* bits, int32 length, float saturation, float brightness);


#endif	// ICON_BOOST_H
