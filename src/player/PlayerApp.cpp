/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "PlayerApp.h"

#include <Application.h>
#include <Message.h>


static const char* const kSignature = "application/x-vnd.Nocturne-Player";


PlayerApp::PlayerApp()
	:
	BApplication(kSignature),
	fWindow(NULL)
{
}


void
PlayerApp::ReadyToRun()
{
	Nocturne::Log::Info("ready");
	fWindow = new PlayerWindow();
	fWindow->Show();
}


void
PlayerApp::RefsReceived(BMessage* message)
{
	if (fWindow != NULL) {
		fWindow->PostMessage(message);
		fWindow->Activate();
	}
}
