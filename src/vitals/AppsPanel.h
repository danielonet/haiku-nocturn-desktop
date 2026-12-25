/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef APPS_PANEL_H
#define APPS_PANEL_H


#include <vector>

#include <Button.h>
#include <ListView.h>
#include <Message.h>
#include <String.h>
#include <StringView.h>
#include <View.h>

#include "InstalledApps.h"


// Under the list of the file systems: the applications that are installed on the one that is
// picked, with the size each takes on the disk, a way to uninstall one and a clean up of what
// the packages leave behind. Everything that takes time runs in a thread of its own.
class AppsPanel : public BView {
public:
								AppsPanel();

	virtual	void				AttachedToWindow();
	virtual	void				MessageReceived(BMessage* message);

	// The volume that is mounted at root. An empty root is no volume.
			void				SetVolume(const char* root, const char* name);

private:
			void				_Scanned(BMessage* message);
			void				_UpdateButtons();
			void				_Rescan();
			void				_Planned(BMessage* message);
			void				_CleanupPlanned(BMessage* message);
			void				_Status(const char* text);

			BStringView*		fTitle;
			BStringView*		fStatus;
			BListView*			fList;
			BButton*			fUninstall;
			BButton*			fCleanup;
			BString				fRoot;
			BString				fVolume;
			int32				fSerial;
			bool				fBusy;
			CleanupPlan			fPlan;
};


#endif	// APPS_PANEL_H
