/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Builds the windows of Disk Usage off screen, lets them draw and quits them (needs the window
// server).

#include "DiskUsageWindow.h"

#include "NocturneWindowTest.h"


int
main()
{
	NocturneWindowTest::WindowTestApplication application;
	NocturneWindowTest::ShowAndQuit(new DiskUsageWindow(), "DiskUsageWindow");
	return NocturneWindowTest::Finish();
}
