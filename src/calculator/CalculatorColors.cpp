/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "CalculatorColors.h"


rgb_color
MixColor(rgb_color first, rgb_color second, int32 percent)
{
	rgb_color color;
	color.red = static_cast<uint8>(first.red + (second.red - first.red) * percent / 100);
	color.green = static_cast<uint8>(first.green + (second.green - first.green) * percent / 100);
	color.blue = static_cast<uint8>(first.blue + (second.blue - first.blue) * percent / 100);
	color.alpha = 255;
	return color;
}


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
