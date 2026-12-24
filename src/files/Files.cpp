/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Files: the file manager of the Nocturne look. Disks and bookmarks on the left, the
// folder as a trail above the files, the files as icons or as a list, and a line with the number
// of items and the free space. Tracker still keeps the desktop and the Trash.


#include "FilesApp.h"
#include "NocturneLog.h"


int
main()
{
	Nocturne::Log::Start("NocturneFiles");
	try {
		FilesApp app;
		app.Run();
	} catch (...) {
		Nocturne::Log::Exception("main");
		return 1;
	}
	Nocturne::Log::Stop();
	return 0;
}
