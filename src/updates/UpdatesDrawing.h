/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef UPDATES_DRAWING_H
#define UPDATES_DRAWING_H


#include <vector>

#include <GraphicsDefs.h>
#include <String.h>


class BFont;


rgb_color Surface(rgb_color background, float amount);
bool IsDark(rgb_color color);
void WrapText(const BFont& font, const BString& text, float width, int32 maxLines,
	std::vector<BString>& lines);


#endif	// UPDATES_DRAWING_H
