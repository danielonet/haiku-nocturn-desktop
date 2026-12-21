/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NETWORK_STATUS_H
#define NETWORK_STATUS_H


#include <String.h>
#include <SupportDefs.h>


// What the network glyph in the top bar shows.
struct NetworkStatus {
	NetworkStatus()
		:
		known(false),
		connected(false),
		wireless(false),
		signal(0)
	{
	}

	bool known;
	// an interface other than the loopback exists
	bool connected;
	bool wireless;
	int32 signal;
	// 0 to 3 bars
	BString name;
	// the network name for Wi-Fi, the interface for a cable
	BString address;
};


NetworkStatus ReadNetworkStatus();


#endif	// NETWORK_STATUS_H
