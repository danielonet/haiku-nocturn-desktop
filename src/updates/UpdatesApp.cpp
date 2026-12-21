/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "UpdatesApp.h"

#include <Application.h>

#include "UpdatesWindow.h"


static const char* const kSignature = "application/x-vnd.Nocturne-Updates";


UpdatesApp::UpdatesApp()
	:
	BApplication(kSignature)
{
}


void
UpdatesApp::ReadyToRun()
{
	Nocturne::Log::Info("ready");
	(new UpdatesWindow())->Show();
}
