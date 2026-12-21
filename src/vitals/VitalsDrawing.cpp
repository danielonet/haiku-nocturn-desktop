/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "VitalsDrawing.h"

#include <algorithm>

#include <View.h>

#include "VitalsDefs.h"


// Draws one history as a filled line graph, newest sample at the right edge.
void
DrawSeries(BView* view, BRect rect, const History& history, rgb_color color, float maximum)
{
	int32 count = history.Count();
	if (count < 2 || maximum <= 0)
		return;
	float step = rect.Width() / (kHistoryLength - 1);
	float left = rect.right - step * (count - 1);
	BPoint points[kHistoryLength + 2];
	int32 used = 0;
	points[used++] = BPoint(left, rect.bottom);
	for (int32 i = 0; i < count; i++) {
		float value = std::min(history.At(i) / maximum, 1.0f);
		points[used++] = BPoint(left + step * i, rect.bottom - value * rect.Height());
	}
	points[used++] = BPoint(rect.right, rect.bottom);

	view->SetDrawingMode(B_OP_ALPHA);
	view->SetHighColor(color.red, color.green, color.blue, 70);
	view->FillPolygon(points, used);
	view->SetHighColor(color);
	view->SetPenSize(1.5);
	view->StrokePolygon(points + 1, used - 2, false);
	view->SetPenSize(1);
	view->SetDrawingMode(B_OP_COPY);
}


rgb_color
CardColor()
{
	// a little lighter than the window; tint_color() jumps too far on a dark window
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	float amount = panel.IsLight() ? 0.6f : 0.06f;
	rgb_color card;
	card.red = static_cast<uint8>(panel.red + (255 - panel.red) * amount);
	card.green = static_cast<uint8>(panel.green + (255 - panel.green) * amount);
	card.blue = static_cast<uint8>(panel.blue + (255 - panel.blue) * amount);
	card.alpha = 255;
	return card;
}
