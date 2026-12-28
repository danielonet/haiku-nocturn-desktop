/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Builds the windows of Network off screen, lets them draw and quits them (needs the window
// server).

#include "InterfaceWindow.h"
#include "NetworkWindow.h"
#include "WifiWindow.h"

#include "NocturneWindowTest.h"


int
main()
{
	NocturneWindowTest::WindowTestApplication application;
	NocturneWindowTest::ShowAndQuit(new NetworkWindow(0), "NetworkWindow page 0");
	NocturneWindowTest::ShowAndQuit(new NetworkWindow(1), "NetworkWindow page 1");
	NocturneWindowTest::ShowAndQuit(new NetworkWindow(2), "NetworkWindow page 2");
	NocturneWindowTest::ShowAndQuit(new InterfaceWindow(BMessenger()), "InterfaceWindow");
	NocturneWindowTest::ShowAndQuit(new WifiWindow(BMessenger()), "WifiWindow");
	return NocturneWindowTest::Finish();
}
