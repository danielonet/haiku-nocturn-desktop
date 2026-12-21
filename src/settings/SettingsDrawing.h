/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef SETTINGS_DRAWING_H
#define SETTINGS_DRAWING_H


#include <GraphicsDefs.h>
#include <Rect.h>
#include <SupportDefs.h>
#include <View.h>


// The small picture in front of a page name in the list.
void DrawPageGlyph(BView* view, int32 page, BRect box, rgb_color color);


#endif	// SETTINGS_DRAWING_H
