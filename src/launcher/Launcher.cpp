/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Launcher: a 720px search box near the top of the screen. Results
// come from live BFS queries (apps, mail, people, files) plus a few built-in
// actions. Arrow keys move, Enter opens, Tab switches group, Esc closes.
// With nothing typed it shows the installed applications as a grid of named folders; typing
// narrows the folders to the ones that hold a matching application. A folder opens as the real
// folder of shortcuts in a Tracker window.
// Run it again (or bind it to a key in Shortcuts) to show or hide it.


#include "LauncherApp.h"
#include "LauncherDefs.h"
#include "NocturneLog.h"


int
main()
{
	Nocturne::Log::Start("NocturneLauncher");
	try {
		LauncherApp app;
		// One instance: a second run only shows or hides the first. The roster refuses the
		// second application (B_SINGLE_LAUNCH), so ask the running one instead of looking for it
		// before this application exists: when the roster itself starts the launcher, it has
		// already registered the signature, and the look-up would find the launcher being started.
		if (app.InitCheck() != B_OK) {
			BMessenger running(kSignature);
			if (running.IsValid())
				running.SendMessage('togl');
			Nocturne::Log::Stop();
			return 0;
		}
		app.Run();
	} catch (...) {
		Nocturne::Log::Exception("main");
		return 1;
	}
	Nocturne::Log::Stop();
	return 0;
}

