/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Dock and top bar. A 30px top bar (leaf menu, active app, workspaces,
// status, clock) and a floating, centered dock with a start button, pinned
// favorites, running apps, folders and Trash. Replaces the Deskbar; the
// Deskbar comes back when this app quits (Nocturne Settings does both).


#include "DockApp.h"
#include "DockDefs.h"
#include "NocturneLog.h"


int
main()
{
	// One instance only.
	if (BMessenger(kSignature).IsValid())
		return 0;
	Nocturne::Log::Start("NocturneDock");
	try {
		DockApp app;
		app.Run();
	} catch (...) {
		Nocturne::Log::Exception("main");
		return 1;
	}
	Nocturne::Log::Stop();
	return 0;
}

