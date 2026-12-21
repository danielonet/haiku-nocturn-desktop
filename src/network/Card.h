/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef CARD_H
#define CARD_H


#include <vector>

#include <GraphicsDefs.h>
#include <String.h>


// One card: a title with a status dot, a subtitle and rows of label and value.
struct Card {
	BString title;
	BString subtitle;
	rgb_color status;
	std::vector<BString> labels;
	std::vector<BString> values;

	void
	Add(const char* label, const BString& value)
	{
		if (value.Length() == 0)
			return;
		labels.push_back(BString(label));
		values.push_back(value);
	}
};


#endif	// CARD_H
