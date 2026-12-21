/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef ICON_VIEW_H
#define ICON_VIEW_H


#include <Bitmap.h>
#include <SupportDefs.h>
#include <View.h>


class IconView : public BView {
public:
	IconView(const entry_ref& ref, int32 size = 24);
	virtual ~IconView();
	virtual void Draw(BRect updateRect);

private:
	BBitmap*	fIcon;
};


#endif	// ICON_VIEW_H
