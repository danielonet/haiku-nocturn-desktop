/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef INSTALL_DETAILS_WINDOW_H
#define INSTALL_DETAILS_WINDOW_H


#include <vector>

#include <ListView.h>
#include <Message.h>
#include <ScrollView.h>
#include <StatusBar.h>
#include <String.h>
#include <StringView.h>
#include <TextView.h>
#include <Window.h>

#include "InstallProgress.h"
#include "NocturneLog.h"


// The message that tells the window how things stand, see AddState().
static const uint32 kMsgDetailsState = 'dpds';


// The details of an install or a removal: the step it is at, a progress bar, what pkgman prints
// and the files of the package, each in a list that scrolls. DepotWindow keeps the window up to
// date with kMsgDetailsState messages: the state of the job and, when the window is opened in
// the middle of it, all the lines and files so far.
class InstallDetailsWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "InstallDetailsWindow")
								InstallDetailsWindow(BRect parentFrame, bool withFiles = true);

	virtual	void				MessageReceived(BMessage* message);

	// The message that tells a window how things stand: "title", "phase", "fraction", "failed",
	// and the "line" and "file" strings to add. "reset" empties the lists first.
	static	void				AddState(BMessage* message, const InstallProgress& progress);

private:
			void				_Apply(BMessage* message);

			BStringView*		fPhase;
			BStatusBar*			fBar;
			BTextView*			fOutput;
			BStringView*		fFilesTitle;
			BListView*			fFiles;
			BScrollView*		fFilesScroll;
			BString				fPackage;
			bool				fRemoving;
			int32				fFileCount;
};


#endif	// INSTALL_DETAILS_WINDOW_H
