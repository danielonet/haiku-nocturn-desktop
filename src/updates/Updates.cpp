/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Updates: the window behind the update mark in the top bar. It checks what has a newer
// version (see NocturneUpdates.h) and shows one card for each package with a check box, its icon,
// a summary and the version change. The window is wide: the counts on top, the tabs with a search
// box, a row for sorting, the cards, and a bar with what is selected. It installs the chosen
// packages, one or all of them, with "pkgman update -y".


#include "NocturneLog.h"
#include "UpdatesApp.h"


int
main()
{
	Nocturne::Log::Start("NocturneUpdates");
	try {
		UpdatesApp app;
		app.Run();
	} catch (...) {
		Nocturne::Log::Exception("main");
		return 1;
	}
	Nocturne::Log::Stop();
	return 0;
}
