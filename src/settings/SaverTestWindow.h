/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef SAVER_TEST_WINDOW_H
#define SAVER_TEST_WINDOW_H


#include <ScreenSaver.h>
#include <Window.h>

#include "NocturneLog.h"


class SaverTestWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "SaverTestWindow")
	SaverTestWindow(BScreenSaver* saver, image_id image);
	virtual ~SaverTestWindow();
	// Loads the installed saver add-on. Returns NULL when it is not installed.
	static SaverTestWindow* Create();

private:
	BScreenSaver*	fSaver;
	image_id		fImage;
};


#endif	// SAVER_TEST_WINDOW_H
