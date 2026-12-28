/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Builds the windows of Vitals off screen, lets them draw and quits them (needs the window
// server).

#include "VitalsWindow.h"

#include "NocturneWindowTest.h"


int
main()
{
	NocturneWindowTest::WindowTestApplication application;
	NocturneWindowTest::ShowAndQuit(new VitalsWindow(0), "VitalsWindow page 0");
	NocturneWindowTest::ShowAndQuit(new VitalsWindow(1), "VitalsWindow page 1");
	NocturneWindowTest::ShowAndQuit(new VitalsWindow(2), "VitalsWindow page 2");
	return NocturneWindowTest::Finish();
}
