/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */



// Nocturne Disk Usage: what takes up room on a disk, as a ring chart and a list of the largest
// folders, with a panel about the folder or file that was clicked.


#include "DiskUsageApp.h"

#include "NocturneLog.h"


int
main()
{
	Nocturne::Log::Start("NocturneDiskUsage");
	try {
		DiskUsageApp app;
		app.Run();
	} catch (...) {
		Nocturne::Log::Exception("main");
		return 1;
	}
	Nocturne::Log::Stop();
	return 0;
}
