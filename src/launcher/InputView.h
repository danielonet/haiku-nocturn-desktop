/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef INPUT_VIEW_H
#define INPUT_VIEW_H


#include <SupportDefs.h>
#include <TextView.h>


class LauncherWindow;

class InputView : public BTextView {
public:
	InputView(BRect frame, LauncherWindow* owner);
	virtual void InsertText(

		const char* text, int32 length, int32 offset, const text_run_array* runs);
	virtual void DeleteText(int32 start, int32 finish);

private:
	LauncherWindow* fOwner;
};


#endif	// INPUT_VIEW_H
