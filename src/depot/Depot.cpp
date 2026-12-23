/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Depot: a store for the packages of the Haiku depot. It lists the packages the depot
// server knows (see PackageCatalog.h) as cards, with tiles on top for Featured, All packages and
// Installed, a search box and a category menu. It does not install yet.


#include "DepotApp.h"
#include "NocturneLog.h"


int
main()
{
	Nocturne::Log::Start("NocturneDepot");
	try {
		DepotApp app;
		app.Run();
	} catch (...) {
		Nocturne::Log::Exception("main");
		return 1;
	}
	Nocturne::Log::Stop();
	return 0;
}
