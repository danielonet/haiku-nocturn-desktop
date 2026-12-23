/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef DEPOT_DRAWING_H
#define DEPOT_DRAWING_H


#include <GraphicsDefs.h>
#include <Point.h>


class BView;


// A color a little way toward white on a dark background and toward black on a light one.
rgb_color Surface(rgb_color background, int32 percent);

// Five small stars at at, as many filled as the rating (0 to 5) says; the rest are outlines.
// Returns the width they take.
float DrawStars(BView* view, BPoint at, float rating, rgb_color filled, rgb_color outline);


#endif	// DEPOT_DRAWING_H
