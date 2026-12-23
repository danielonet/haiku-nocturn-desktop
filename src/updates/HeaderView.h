/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef HEADER_VIEW_H
#define HEADER_VIEW_H


#include <Button.h>
#include <String.h>
#include <View.h>

#include "NocturneUpdates.h"


class BBitmap;


class HeaderView : public BView {
public:
	HeaderView(BButton* check);
	virtual ~HeaderView();
	void SetText(const char* title, const char* subtitle, float progress);
	void SetCounts(int32 total, const int32* perKind);
	virtual void AttachedToWindow();
	virtual void Draw(BRect updateRect);

private:
	void _DrawTiles(rgb_color background, rgb_color text, rgb_color accent, rgb_color dim);

	BBitmap* fIcon;
	BButton* fCheck;
	BString fTitle;
	BString fSubtitle;
	float fProgress;
	int32 fTotal;
	int32 fPerKind[Nocturne::kUpdateOther + 1];
};


#endif	// HEADER_VIEW_H
