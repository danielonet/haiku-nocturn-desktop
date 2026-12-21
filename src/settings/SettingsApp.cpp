/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "SettingsApp.h"

#include <Application.h>
#include <Message.h>
#include <Messenger.h>
#include <SupportDefs.h>

#include "NocturneSettings.h"
#include "SettingsActions.h"
#include "SettingsDefs.h"
#include "WelcomeWindow.h"


SettingsApp::SettingsApp()
	:
	BApplication(kSignature),
	fWindow(NULL)
{
}


void
SettingsApp::ReadyToRun()
{
	Nocturne::Log::Info("ready");
	fWindow = new SettingsWindow();
	fWindow->Show();
	if (fPage.Length() > 0)
		_ShowPage();

	// Nocturne is not switched on yet: show the welcome
	Nocturne::Settings appearance("appearance");
	appearance.Load();
	if (appearance.Get("look", "").Length() == 0)
		(new WelcomeWindow(BMessenger(this)))->Show();
}


void
SettingsApp::MessageReceived(BMessage* message)
{
	if (message->what == kMsgTurnOn) {
		RunNocturneTool("nocturne_activate", ">/dev/null 2>&1 &");
		return;
	}
	BApplication::MessageReceived(message);
}


void
SettingsApp::ArgvReceived(int32 argc, char** argv)
{
	if (argc < 2)
		return;
	// the last argument is the page, whether or not the roster added the program name
	fPage = argv[argc - 1];
	if (fWindow != NULL)
		_ShowPage();
}


void
SettingsApp::_ShowPage()
{
	BMessage message(kMsgShowPage);
	message.AddString("page", fPage.String());
	fWindow->PostMessage(&message);
}
