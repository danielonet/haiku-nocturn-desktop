/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef DIVIDER_VIEW_H
#define DIVIDER_VIEW_H


#include <View.h>


class DividerView : public BView {
public:
	DividerView(bool vertical);
	virtual BSize MinSize();
	virtual BSize MaxSize();
	virtual void Draw(BRect);

private:
	bool fVertical;
};


#endif	// DIVIDER_VIEW_H
