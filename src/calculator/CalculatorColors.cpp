/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "CalculatorColors.h"


// The glass of the display: cream, from the design's text color and amber, the same cream as
// the gauges of the player.
rgb_color
GlassColor()
{
	return make_color(0xee, 0xe0, 0xb3);
}


rgb_color
InkColor()
{
	return make_color(0x2a, 0x20, 0x10);
}
