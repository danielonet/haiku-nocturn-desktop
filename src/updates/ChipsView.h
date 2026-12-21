/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef CHIPS_VIEW_H
#define CHIPS_VIEW_H


#include <vector>

#include <String.h>
#include <View.h>


class ChipsView : public BView {
public:
	ChipsView();
	void SetCounts(int32 total, const int32* perKind);
	int32 Current() const;
	virtual void Draw(BRect updateRect);
	virtual void MouseDown(BPoint where);

private:
	struct Chip {
		int32 filter;
		BString label;
		BRect frame;
	};

	std::vector<Chip> fChips;
	int32 fCurrent;
};


#endif	// CHIPS_VIEW_H
