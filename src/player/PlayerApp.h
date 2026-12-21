/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef PLAYER_APP_H
#define PLAYER_APP_H


#include <Application.h>
#include <Message.h>

#include "NocturneLog.h"
#include "PlayerWindow.h"


class PlayerApp : public BApplication {
public:
	NOCTURNE_GUARDED_DISPATCH(BApplication, "PlayerApp")
	PlayerApp();
	virtual void ReadyToRun();
	virtual void RefsReceived(BMessage* message);

private:
	PlayerWindow* fWindow;
};


#endif	// PLAYER_APP_H
