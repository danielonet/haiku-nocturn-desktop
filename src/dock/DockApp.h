/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef DOCK_APP_H
#define DOCK_APP_H


#include <Application.h>
#include <Message.h>
#include <MessageRunner.h>
#include <SupportDefs.h>
#include <Window.h>

#include "NocturneLog.h"
#include "NocturneSettings.h"


class DockApp : public BApplication {
public:
	NOCTURNE_GUARDED_DISPATCH(BApplication, "DockApp")
	DockApp();
	virtual ~DockApp();
	virtual void ReadyToRun();
	virtual void RefsReceived(BMessage* message);
	virtual void MessageReceived(BMessage* message);

private:
	// app_server forgets the decorator and the control look when it restarts or the add-on
	// is replaced, and the windows then fall back to Haiku's own. Both are set again, unless
	// Nocturne Settings chose the stock look. A mismatch must be seen twice in a row: the
	// settings app switches the add-ons before it saves the choice.
	void _KeepLook();

private:
	BMessageRunner* fGuard;
	BWindow* fDockWindow;
	int32 fGuardTicks;
	bool fLookMissing;
};


#endif	// DOCK_APP_H
