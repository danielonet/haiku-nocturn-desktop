/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Watchdog: a program without a window that watches the dock, the top bar and the other
// programs that make the desktop, and starts them again when one is gone. Nocturne Start runs it
// at login.


#include "NocturneLog.h"
#include "WatchdogApp.h"


int
main()
{
	Nocturne::Log::Start("NocturneWatchdog");
	try {
		WatchdogApp app;
		app.Run();
	} catch (...) {
		Nocturne::Log::Exception("main");
		return 1;
	}
	Nocturne::Log::Stop();
	return 0;
}
