/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Builds the windows of Keymap off screen, lets them draw and quits them (needs the window
// server).

#include "KeymapWindow.h"

#include "NocturneWindowTest.h"


int
main()
{
	NocturneWindowTest::WindowTestApplication application;
	NocturneWindowTest::ShowAndQuit(new KeymapWindow(), "KeymapWindow");
	return NocturneWindowTest::Finish();
}
