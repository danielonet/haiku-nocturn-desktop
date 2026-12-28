/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Builds the windows of Settings off screen, lets them draw and quits them (needs the window
// server).

#include "OptionalAppsWindow.h"
#include "SettingsWindow.h"
#include "WelcomeWindow.h"

#include "NocturneWindowTest.h"


int
main()
{
	NocturneWindowTest::WindowTestApplication application;
	NocturneWindowTest::ShowAndQuit(new SettingsWindow(), "SettingsWindow");
	NocturneWindowTest::ShowAndQuit(new WelcomeWindow(BMessenger()), "WelcomeWindow");
	NocturneWindowTest::ShowAndQuit(new OptionalAppsWindow(BMessenger()), "OptionalAppsWindow");
	return NocturneWindowTest::Finish();
}
