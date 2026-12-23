/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "DepotApp.h"

#include "DepotWindow.h"


static const char* const kSignature = "application/x-vnd.Nocturne-Depot";


DepotApp::DepotApp()
	:
	BApplication(kSignature)
{
}


void
DepotApp::ReadyToRun()
{
	Nocturne::Log::Info("ready");
	(new DepotWindow())->Show();
}
