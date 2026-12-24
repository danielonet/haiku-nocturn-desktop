/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Folder Guard: a program without a window that sends the folders Tracker opens to
// Nocturne Files. Nocturne Start runs it at login.


#include "FolderGuardApp.h"
#include "NocturneLog.h"


int
main()
{
	Nocturne::Log::Start("NocturneFolderGuard");
	try {
		FolderGuardApp app;
		app.Run();
	} catch (...) {
		Nocturne::Log::Exception("main");
		return 1;
	}
	Nocturne::Log::Stop();
	return 0;
}
