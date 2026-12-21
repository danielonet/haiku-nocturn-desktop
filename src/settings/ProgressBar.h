/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef PROGRESS_BAR_H
#define PROGRESS_BAR_H


#include <View.h>


class ProgressBar : public BView {
public:
	ProgressBar();
	void SetTo(float percent);
	virtual void Draw(BRect updateRect);

private:
	float	fPercent;
};


#endif	// PROGRESS_BAR_H
