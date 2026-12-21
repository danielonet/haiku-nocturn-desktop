/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef VITALS_DRAWING_H
#define VITALS_DRAWING_H


#include <GraphicsDefs.h>
#include <Rect.h>

#include "History.h"


class BView;


void DrawSeries(BView* view, BRect rect, const History& history, rgb_color color,
	float maximum);
rgb_color CardColor();


#endif	// VITALS_DRAWING_H
