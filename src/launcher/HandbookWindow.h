/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef HANDBOOK_WINDOW_H
#define HANDBOOK_WINDOW_H


#include <vector>

#include <Button.h>
#include <String.h>
#include <Window.h>

#include "HandbookDocument.h"
#include "HandbookTextView.h"
#include "NocturneLog.h"


// A page of the Haiku User Guide in the design of the Nocturne theme, found by the launcher. The
// words that were searched for are marked. Links to other pages of the guide open in the same
// window, with Back and Forward.
class HandbookWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "HandbookWindow")

	// Shows the page in the window that is open, or in a new one.
	static	void				OpenPage(const char* path, const char* words);

	virtual	void				MessageReceived(BMessage* message);

private:
								HandbookWindow();

			void				_Load(const char* path, const char* words, bool record);
			void				_Render(const char* words);
			void				_Follow(const char* target);
			void				_Step(int32 direction);
			void				_UpdateButtons();

			HandbookTextView*	fText;
			BButton*			fBack;
			BButton*			fForward;
			std::vector<BString>	fHistory;
			int32				fIndex;
			HandbookDocument	fDocument;
};


#endif	// HANDBOOK_WINDOW_H
