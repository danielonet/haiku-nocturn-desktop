/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef OPTIONAL_APPS_WINDOW_H
#define OPTIONAL_APPS_WINDOW_H


#include <Button.h>
#include <CheckBox.h>
#include <Message.h>
#include <Messenger.h>
#include <Window.h>

#include "NocturneLog.h"
#include "OptionalApps.h"


// The list of the optional programs, with a check box for each one that is not installed yet.
// Install sends kMsgInstallOptional with the chosen keys to the target.
class OptionalAppsWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "OptionalAppsWindow")
	OptionalAppsWindow(BMessenger target);
	virtual void MessageReceived(BMessage* message);

private:
	void _UpdateInstallButton();

	BMessenger	fTarget;
	BCheckBox*	fChecks[kOptionalAppCount];
	BButton*	fInstall;
};


#endif	// OPTIONAL_APPS_WINDOW_H
