/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "VitalsApp.h"

#include <Application.h>

#include "VitalsWindow.h"


static const char* kSignature = "application/x-vnd.Nocturne-Vitals";


VitalsApp::VitalsApp(int32 page)
	:
	BApplication(kSignature),
	fPage(page)
{
}


void
VitalsApp::ReadyToRun()
{
	Nocturne::Log::Info("ready");
	(new VitalsWindow(fPage))->Show();
}
