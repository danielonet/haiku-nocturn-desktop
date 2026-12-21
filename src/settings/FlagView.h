/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef FLAG_VIEW_H
#define FLAG_VIEW_H


#include <Bitmap.h>
#include <View.h>


class FlagView : public BView {
public:
	FlagView();
	virtual ~FlagView();
	void SetCountry(const char* code);
	virtual void Draw(BRect updateRect);

private:
	BBitmap*	fFlag;
};


#endif	// FLAG_VIEW_H
