/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Builds the windows of the launcher off screen, lets them draw and quits them (needs the window
// server).

#include "HandbookWindow.h"
#include "LauncherWindow.h"

#include "NocturneWindowTest.h"


int
main()
{
	NocturneWindowTest::WindowTestApplication application;
	NocturneWindowTest::ShowAndQuit(new LauncherWindow(), "LauncherWindow");

	// the handbook window is made by OpenPage() and kept by the class, so it is looked for
	HandbookWindow::OpenPage("/boot/system/documentation/userguide/en/index.html", "");
	BWindow* handbook = NULL;
	if (be_app->Lock()) {
		handbook = be_app->WindowAt(be_app->CountWindows() - 1);
		be_app->Unlock();
	}
	NocturneWindowTest::ShowAndQuit(handbook, "HandbookWindow");
	return NocturneWindowTest::Finish();
}
