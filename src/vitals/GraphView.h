/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef GRAPH_VIEW_H
#define GRAPH_VIEW_H


#include <String.h>
#include <View.h>

#include "History.h"


class GraphView : public BView {
public:
	GraphView(const char* name, rgb_color color, const History* primary,
		const History* secondary = NULL, float fixedMaximum = 0);
	void SetCaption(const BString& caption);
	void SetSecondaryColor(rgb_color color);
	virtual void Draw(BRect);

private:
	rgb_color fColor;
	rgb_color fSecondaryColor;
	const History* fPrimary;
	const History* fSecondary;
	float fMaximum;
	BString fCaption;
};


#endif	// GRAPH_VIEW_H
