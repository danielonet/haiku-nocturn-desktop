/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NetworkApp.h"

#include <string.h>

#include <Application.h>
#include <SupportDefs.h>

#include "NetworkDefs.h"


static const char* kSignature = "application/x-vnd.Nocturne-Network";


NetworkApp::NetworkApp(int32 page)
	:
	BApplication(kSignature),
	fPage(page),
	fWindow(NULL),
	fJoin(false)
{
}


void
NetworkApp::ReadyToRun()
{
	Nocturne::Log::Info("ready");
	fWindow = new NetworkWindow(fPage);
	fWindow->Show();
	if (fJoin)
		fWindow->PostMessage(kMsgWifiWindow);
}


void
NetworkApp::ArgvReceived(int32 argc, char** argv)
{
	for (int32 i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--join") != 0)
			continue;
		fPage = 1;
		fJoin = true;
		if (fWindow != NULL) {
			fWindow->PostMessage(kMsgWifiShow);
			fWindow->PostMessage(kMsgWifiWindow);
		}
	}
}
