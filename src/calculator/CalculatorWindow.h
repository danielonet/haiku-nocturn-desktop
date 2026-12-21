/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef CALCULATOR_WINDOW_H
#define CALCULATOR_WINDOW_H


#include <StringView.h>
#include <Window.h>

#include "CalculatorEntry.h"
#include "CalculatorKeys.h"
#include "DisplayView.h"
#include "KeyView.h"
#include "NocturneLog.h"
#include "NocturneSettings.h"


class CalculatorWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "CalculatorWindow")
								CalculatorWindow();
	virtual						~CalculatorWindow();

	virtual	bool				QuitRequested();
	virtual	void				MessageReceived(BMessage* message);

private:
			void				_Press(int32 index);
			void				_Keep();
			void				_Update();
			void				_UpdateKeys();
			void				_Copy();
			void				_Paste();

			CalculatorEntry		fEntry;
			Nocturne::Settings	fSettings;
			DisplayView*		fDisplay;
			BStringView*		fStatus;
			KeyView*			fKeyViews[kKeyCount];
};


#endif	// CALCULATOR_WINDOW_H
