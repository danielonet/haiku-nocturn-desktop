/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef SETTINGS_APP_H
#define SETTINGS_APP_H


#include <Application.h>
#include <Message.h>
#include <SupportDefs.h>

#include "NocturneLog.h"
#include "SettingsWindow.h"


class SettingsApp : public BApplication {
public:
	NOCTURNE_GUARDED_DISPATCH(BApplication, "SettingsApp")
	SettingsApp();
	virtual void ReadyToRun();
	virtual void MessageReceived(BMessage* message);
	virtual void ArgvReceived(int32 argc, char** argv);

private:
	void _ShowPage();

	SettingsWindow* fWindow;
	BString fPage;
};


#endif	// SETTINGS_APP_H
