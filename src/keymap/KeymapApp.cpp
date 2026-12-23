/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "KeymapApp.h"

#include "KeymapWindow.h"


static const char* const kSignature = "application/x-vnd.Nocturne-Keymap";


KeymapApp::KeymapApp()
	:
	BApplication(kSignature)
{
}


void
KeymapApp::ReadyToRun()
{
	Nocturne::Log::Info("ready");
	(new KeymapWindow())->Show();
}
