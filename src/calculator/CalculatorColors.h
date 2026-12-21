/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef CALCULATORCOLORS_H
#define CALCULATORCOLORS_H


#include <GraphicsDefs.h>


rgb_color MixColor(rgb_color first, rgb_color second, int32 percent);
rgb_color GlassColor();
rgb_color InkColor();


#endif	// CALCULATORCOLORS_H
