/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef ICON_LAYOUT_H
#define ICON_LAYOUT_H


#include <vector>

#include <Point.h>
#include <Rect.h>


namespace Nocturne {


const float kIconMargin = 16;
const float kIconRowHeight = 76;
const float kIconColumnWidth = 136;
const float kIconWidth = 32;
const float kIconTopBarBottom = 30;


// Where the icons of the Desktop go: in columns down the left side of the screen, below the top
// bar, never under the dock. The dock is an invalid rectangle when there is none. Returns the
// place of the icon (the left edge of the icon, centered in its column) for each of "count"
// items, as many as fit on the screen; the list is shorter when the screen is full.
std::vector<BPoint> IconPositions(BRect screen, BRect dock, int32 count);

// The place for one icon in the bottom-left corner, clear of the dock in the middle.
BPoint CornerPosition(BRect screen);


}	// namespace Nocturne


#endif	// ICON_LAYOUT_H
