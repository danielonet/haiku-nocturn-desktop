/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NocturneDrawing.h"

#include <InterfaceDefs.h>


namespace Nocturne {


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


rgb_color
CardColor()
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	float amount = panel.IsLight() ? 0.6f : 0.06f;
	rgb_color card;
	card.red = static_cast<uint8>(panel.red + (255 - panel.red) * amount);
	card.green = static_cast<uint8>(panel.green + (255 - panel.green) * amount);
	card.blue = static_cast<uint8>(panel.blue + (255 - panel.blue) * amount);
	card.alpha = 255;
	return card;
}


}	// namespace Nocturne
