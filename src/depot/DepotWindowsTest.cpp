/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Builds the windows of Depot off screen, lets them draw and quits them (needs the window
// server).

#include "DepotWindow.h"
#include "InstallDetailsWindow.h"

#include "NocturneWindowTest.h"


int
main()
{
	NocturneWindowTest::WindowTestApplication application;
	NocturneWindowTest::ShowAndQuit(new DepotWindow(), "DepotWindow");
	NocturneWindowTest::ShowAndQuit(new InstallDetailsWindow(BRect(100, 100, 560, 420)),
		"InstallDetailsWindow");
	return NocturneWindowTest::Finish();
}
