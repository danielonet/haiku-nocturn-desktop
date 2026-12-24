/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef FOLDER_GUARD_APP_H
#define FOLDER_GUARD_APP_H


#include <Application.h>
#include <MessageRunner.h>

#include "NocturneLog.h"


// Keeps Tracker from showing folders: a folder window of Tracker is closed and the folder is shown
// in Nocturne Files. Tracker keeps the desktop and the Trash, which are not folder windows.
class FolderGuardApp : public BApplication {
public:
	NOCTURNE_GUARDED_DISPATCH(BApplication, "FolderGuardApp")
								FolderGuardApp();

	virtual	void				ReadyToRun();
	virtual	void				MessageReceived(BMessage* message);

private:
			void				_Check();
			bool				_Redirect(int32 index, const char* path);

			BMessageRunner*		fRunner;
};


#endif	// FOLDER_GUARD_APP_H
