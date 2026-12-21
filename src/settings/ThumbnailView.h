/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef THUMBNAIL_VIEW_H
#define THUMBNAIL_VIEW_H


#include <Bitmap.h>
#include <View.h>


class ThumbnailView : public BView {
public:
	ThumbnailView();
	virtual ~ThumbnailView();
	void SetPath(const char* path);
	virtual void Draw(BRect updateRect);

private:
	BBitmap*	fPicture;
};


#endif	// THUMBNAIL_VIEW_H
