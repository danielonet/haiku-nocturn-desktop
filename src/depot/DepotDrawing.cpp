/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "DepotDrawing.h"

#include <math.h>

#include <Font.h>
#include <Polygon.h>
#include <View.h>

#include "NocturneDrawing.h"


static const float kStarSize = 11;
static const float kStarGap = 2;


rgb_color
Surface(rgb_color background, int32 percent)
{
	rgb_color target = background.Brightness() < 127 ? make_color(255, 255, 255)
		: make_color(0, 0, 0);
	return Nocturne::MixColor(background, target, percent);
}


float
DrawStars(BView* view, BPoint at, float rating, rgb_color filled, rgb_color outline)
{
	for (int32 star = 0; star < 5; star++) {
		float centerX = at.x + star * (kStarSize + kStarGap) + kStarSize / 2;
		float centerY = at.y + kStarSize / 2;
		BPoint points[10];
		for (int32 point = 0; point < 10; point++) {
			float radius = point % 2 == 0 ? kStarSize / 2 : kStarSize / 5;
			float angle = -M_PI / 2 + point * M_PI / 5;
			points[point].Set(centerX + radius * cosf(angle), centerY + radius * sinf(angle));
		}
		BPolygon polygon(points, 10);
		if (rating >= star + 0.75f) {
			view->SetHighColor(filled);
			view->FillPolygon(&polygon);
		} else {
			view->SetHighColor(outline);
			view->StrokePolygon(&polygon);
		}
	}
	return 5 * kStarSize + 4 * kStarGap;
}


void
WrapText(const BFont& font, const BString& text, float width, int32 maxLines,
	std::vector<BString>& lines)
{
	lines.clear();
	BString flat(text);
	flat.ReplaceAll("\n", " ");
	BString current;
	int32 position = 0;
	while (position < flat.Length()) {
		int32 space = flat.FindFirst(' ', position);
		if (space < 0)
			space = flat.Length();
		BString word;
		flat.CopyInto(word, position, space - position);
		position = space + 1;
		if (word.Length() == 0)
			continue;

		BString attempt(current);
		if (attempt.Length() > 0)
			attempt << " ";
		attempt << word;
		if (font.StringWidth(attempt.String()) <= width || current.Length() == 0) {
			current = attempt;
			continue;
		}
		lines.push_back(current);
		current = word;
		if (static_cast<int32>(lines.size()) == maxLines - 1) {
			// the rest goes on the last line and is cut there
			BString rest(current);
			if (position < flat.Length()) {
				BString tail;
				flat.CopyInto(tail, position, flat.Length() - position);
				rest << " " << tail;
			}
			font.TruncateString(&rest, B_TRUNCATE_END, width);
			lines.push_back(rest);
			return;
		}
	}
	if (current.Length() > 0)
		lines.push_back(current);
}
