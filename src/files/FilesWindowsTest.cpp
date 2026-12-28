/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Builds the windows of Files off screen, lets them draw and quits them (needs the window
// server).

#include "FilesWindow.h"

#include "NocturneWindowTest.h"


int
main()
{
	NocturneWindowTest::WindowTestApplication application;
	NocturneWindowTest::ShowAndQuit(new FilesWindow("/boot/home"), "FilesWindow");
	return NocturneWindowTest::Finish();
}
