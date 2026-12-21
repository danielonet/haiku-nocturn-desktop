/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NocturneDrawing.h"

#include <GradientLinear.h>
#include <InterfaceDefs.h>
#include <Shape.h>
#include <View.h>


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


void
DrawLeaf(BView* view, BPoint at, float size, rgb_color color)
{
	// The Nocturne leaf as in the icon set: a filled leaf with a light-to-dark
	// gradient, a vein and a short stem.
	float scale = size / 24.0f;
	BShape shape;
	shape.MoveTo(BPoint(at.x + 5 * scale, at.y + 20 * scale));
	shape.BezierTo(BPoint(at.x + 5 * scale, at.y + 11 * scale),
		BPoint(at.x + 11 * scale, at.y + 5 * scale), BPoint(at.x + 20 * scale, at.y + 4 * scale));
	shape.BezierTo(BPoint(at.x + 19 * scale, at.y + 13 * scale),
		BPoint(at.x + 13 * scale, at.y + 19 * scale), BPoint(at.x + 5 * scale, at.y + 20 * scale));
	shape.Close();

	BGradientLinear gradient;
	rgb_color light = color;
	light.red = color.red + (255 - color.red) * 6 / 10;
	light.green = color.green + (255 - color.green) * 6 / 10;
	light.blue = color.blue + (255 - color.blue) * 6 / 10;
	gradient.AddColor(light, 0);
	gradient.AddColor(color, 255);
	gradient.SetStart(BPoint(at.x + 20 * scale, at.y + 4 * scale));
	gradient.SetEnd(BPoint(at.x + 5 * scale, at.y + 20 * scale));

	view->SetViewColor(B_TRANSPARENT_COLOR);
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	view->MovePenTo(B_ORIGIN);
	view->FillShape(&shape, gradient);

	view->SetHighColor(tint_color(color, B_DARKEN_3_TINT));
	view->SetPenSize(1.4f * scale < 1 ? 1 : 1.4f * scale);
	view->StrokeLine(BPoint(at.x + 6 * scale, at.y + 19 * scale),
		BPoint(at.x + 16 * scale, at.y + 8 * scale));
	view->StrokeLine(BPoint(at.x + 6 * scale, at.y + 19 * scale),
		BPoint(at.x + 3 * scale, at.y + 22 * scale));
	view->SetDrawingMode(B_OP_COPY);
}

}	// namespace Nocturne
