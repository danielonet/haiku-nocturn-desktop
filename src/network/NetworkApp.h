/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NETWORK_APP_H
#define NETWORK_APP_H


#include <Application.h>
#include <SupportDefs.h>

#include "NetworkWindow.h"
#include "NocturneLog.h"


class NetworkApp : public BApplication {
public:
	NOCTURNE_GUARDED_DISPATCH(BApplication, "NetworkApp")
	NetworkApp(int32 page);
	virtual void ReadyToRun();
	// "--join" shows the Wi-Fi page and the window to join a network, also when the panel is
	// already open.
	virtual void ArgvReceived(int32 argc, char** argv);

private:
	int32 fPage;
	NetworkWindow* fWindow;
	bool fJoin;
};


#endif	// NETWORK_APP_H
