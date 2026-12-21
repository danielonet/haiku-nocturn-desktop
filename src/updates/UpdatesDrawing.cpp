/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "UpdatesDrawing.h"

#include <vector>

#include <Font.h>
#include <String.h>


// A color a little way toward white on a dark panel and toward black on a light one; the system
// tints are too strong for the surface of a card.
rgb_color
Surface(rgb_color background, float amount)
{
	uint8 target = background.Brightness() < 127 ? 255 : 0;
	rgb_color color = background;
	color.red = static_cast<uint8>(background.red + (target - background.red) * amount);
	color.green = static_cast<uint8>(background.green + (target - background.green) * amount);
	color.blue = static_cast<uint8>(background.blue + (target - background.blue) * amount);
	return color;
}


bool
IsDark(rgb_color color)
{
	return color.Brightness() < 127;
}


// Splits text into at most maxLines lines that fit width; the last one ends in an ellipsis when
// there is more.
void
WrapText(const BFont& font, const BString& text, float width, int32 maxLines,
	std::vector<BString>& lines)
{
	lines.clear();
	BString current;
	int32 position = 0;
	while (position < text.Length()) {
		int32 space = text.FindFirst(' ', position);
		if (space < 0)
			space = text.Length();
		BString word;
		text.CopyInto(word, position, space - position);
		position = space + 1;

		BString attempt = current;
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
			BString rest = current;
			if (position < text.Length()) {
				rest << " ";
				BString tail;
				text.CopyInto(tail, position, text.Length() - position);
				rest << tail;
			}
			font.TruncateString(&rest, B_TRUNCATE_END, width);
			lines.push_back(rest);
			return;
		}
	}
	if (current.Length() > 0)
		lines.push_back(current);
}
