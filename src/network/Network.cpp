/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Network: the panel behind the network widget in the top bar. The Overview page lists
// every network interface the way "netplan status" does: state, addresses, gateway, DNS and
// traffic, one card each. Name & DNS and Services show what Haiku's Network preferences
// configure. Editing still goes through Haiku's own Network preferences, which a button opens.


#include <stdlib.h>
#include <string.h>

#include "NetworkApp.h"
#include "NocturneLog.h"


// "NocturneNetwork --page 2" opens on the third page: Overview, Wi-Fi, Name and DNS, Services.
int
main(int argc, char** argv)
{
	int32 page = 0;
	if (argc == 3 && strcmp(argv[1], "--page") == 0)
		page = atoi(argv[2]);
	Nocturne::Log::Start("NocturneNetwork");
	try {
		NetworkApp app(page);
		app.Run();
	} catch (...) {
		Nocturne::Log::Exception("main");
		return 1;
	}
	Nocturne::Log::Stop();
	return 0;
}
