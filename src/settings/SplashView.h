/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef SPLASH_VIEW_H
#define SPLASH_VIEW_H


#include <Bitmap.h>
#include <View.h>


class SplashView : public BView {
public:
	SplashView(BBitmap* picture);
	virtual ~SplashView();
	virtual void Draw(BRect);

private:
	BBitmap*	fPicture;
};


#endif	// SPLASH_VIEW_H
