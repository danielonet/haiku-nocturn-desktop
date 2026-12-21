/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "LauncherApp.h"

#include <string.h>

#include <Application.h>
#include <SupportDefs.h>


LauncherApp::LauncherApp()
	:
	BApplication(kSignature),
	fWindow(NULL),
	fHidden(false)
{
}


bool
LauncherApp::QuitRequested()
{
	return true;
}


void
LauncherApp::ArgvReceived(int argc, char** argv)
{
	// --hidden: start in the background (used at login)
	for (int32 i = 1; i < argc; i++)
		if (strcmp(argv[i], "--hidden") == 0) {
			fHidden = true;
			return;
		}
	_Toggle();
}


void
LauncherApp::ReadyToRun()
{
	Nocturne::Log::Info("ready");
	fWindow = new LauncherWindow();
	fWindow->Show(); // starts the window thread, visible
	if (fWindow->Lock()) {
		fWindow->Toggle(); // hides it...
		if (!fHidden)
			fWindow->Toggle(); // ...and shows it again, fresh
		fWindow->Unlock();
	}
}


void
LauncherApp::RefsReceived(BMessage*)
{
	_Toggle();
}


void
LauncherApp::MessageReceived(BMessage* m)
{
	if (m->what == 'togl')
		_Toggle();
	else
		BApplication::MessageReceived(m);
}


void
LauncherApp::_Toggle()
{
	if (fWindow != NULL && fWindow->Lock()) {
		fWindow->Toggle();
		fWindow->Unlock();
	}
}
