/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Builds the windows of Updates off screen, lets them draw and quits them (needs the window
// server).

#include "UpdatesWindow.h"

#include "NocturneWindowTest.h"


int
main()
{
	NocturneWindowTest::WindowTestApplication application;
	NocturneWindowTest::ShowAndQuit(new UpdatesWindow(), "UpdatesWindow");
	return NocturneWindowTest::Finish();
}
