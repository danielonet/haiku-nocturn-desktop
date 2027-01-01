/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Builds the windows of the dock and the top bar off screen, lets them draw and quits them
// (needs the window server).

#include "DockWindow.h"
#include "PrinterPopover.h"
#include "TopBarWindow.h"

#include "NocturneWindowTest.h"


int
main()
{
	NocturneWindowTest::WindowTestApplication application;
	NocturneWindowTest::ShowAndQuit(new DockWindow(), "DockWindow");
	NocturneWindowTest::ShowAndQuit(new TopBarWindow(), "TopBarWindow");
	NocturneWindowTest::ShowAndQuit(new PrinterPopover(BPoint(0, 35)), "PrinterPopover");
	return NocturneWindowTest::Finish();
}
