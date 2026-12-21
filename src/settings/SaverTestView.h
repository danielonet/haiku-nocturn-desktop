/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef SAVER_TEST_VIEW_H
#define SAVER_TEST_VIEW_H


#include <ScreenSaver.h>
#include <SupportDefs.h>
#include <View.h>


class SaverTestView : public BView {
public:
	SaverTestView(BRect frame, BScreenSaver* saver);
	virtual void AttachedToWindow();
	virtual void DetachedFromWindow();
	virtual void Pulse();
	virtual void Draw(BRect);
	virtual void KeyDown(const char*, int32);
	virtual void MouseDown(BPoint);

private:
	BScreenSaver*	fSaver;
	int32			fFrame;
};


#endif	// SAVER_TEST_VIEW_H
