/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef LAUNCHER_APP_H
#define LAUNCHER_APP_H


#include <Application.h>

#include "LauncherWindow.h"
#include "NocturneLog.h"
#include "NocturneSettings.h"


class LauncherApp : public BApplication {
public:
	NOCTURNE_GUARDED_DISPATCH(BApplication, "LauncherApp")
	LauncherApp();
	// The window only hides when it is closed. A quit request for the application itself, from
	// Nocturne Settings or the uninstaller, really quits it.
	virtual bool QuitRequested();
	virtual void ArgvReceived(int argc, char** argv);
	virtual void ReadyToRun();
	virtual void RefsReceived(BMessage*);
	virtual void MessageReceived(BMessage* m);

private:
	void _Toggle();

	LauncherWindow* fWindow;
	bool fHidden;
};


#endif	// LAUNCHER_APP_H
