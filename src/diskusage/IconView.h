/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef ICON_VIEW_H
#define ICON_VIEW_H


#include <View.h>

#include "Scanner.h"


class BBitmap;


class IconView : public BView {
public:
	IconView();
	virtual ~IconView();
	void SetNode(const Node* node);
	virtual void Draw(BRect update);

private:
	BBitmap*	fIcon;
};


#endif	// ICON_VIEW_H
