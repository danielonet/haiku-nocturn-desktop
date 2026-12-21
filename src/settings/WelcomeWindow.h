/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef WELCOME_WINDOW_H
#define WELCOME_WINDOW_H


#include <Message.h>
#include <Messenger.h>
#include <Window.h>

#include "NocturneLog.h"


class WelcomeWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "WelcomeWindow")
	WelcomeWindow(BMessenger target);
	virtual void MessageReceived(BMessage* message);

private:
	BMessenger	fTarget;
};


#endif	// WELCOME_WINDOW_H
