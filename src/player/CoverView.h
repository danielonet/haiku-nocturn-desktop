/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef COVER_VIEW_H
#define COVER_VIEW_H


#include <Bitmap.h>
#include <View.h>


class CoverView : public BView {
public:
	CoverView();
	virtual ~CoverView();
	virtual BSize MinSize();
	virtual BSize MaxSize();
	// Takes the bitmap, or NULL for the placeholder.
	void SetBitmap(BBitmap* bitmap);
	void SetSearching(bool searching);
	void SetOnline(bool online);
	virtual void Draw(BRect);
	virtual void MouseDown(BPoint where);

private:
	BBitmap* fBitmap;
	bool fSearching;
	bool fOnline;
};


#endif	// COVER_VIEW_H
