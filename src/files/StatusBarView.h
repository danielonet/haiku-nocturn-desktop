/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef STATUS_BAR_VIEW_H
#define STATUS_BAR_VIEW_H


#include <String.h>
#include <View.h>

#include "NocturneLog.h"


// The line under the files: what is shown and selected on the left, the free space on the right.
class StatusBarView : public BView {
public:
								StatusBarView();

	virtual	void				Draw(BRect updateRect);

			void				SetTexts(const char* left, const char* right);

private:
			BString				fLeft;
			BString				fRight;
};


#endif	// STATUS_BAR_VIEW_H
