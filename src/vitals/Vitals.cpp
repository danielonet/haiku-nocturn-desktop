/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Vitals: a resource monitor in the style of GNOME Resources. A sidebar shows a live
// mini graph for each resource; the page for the chosen one is on the right.
// Pages: Processor, Memory, Network, File systems, Processes.


#include <stdlib.h>
#include <string.h>

#include "NocturneLog.h"
#include "VitalsApp.h"


// "NocturneVitals --page 4" opens on the fifth page: Processor, Memory, Network, File systems,
// Processes.
int
main(int argc, char** argv)
{
	int32 page = 0;
	if (argc == 3 && strcmp(argv[1], "--page") == 0)
		page = atoi(argv[2]);
	Nocturne::Log::Start("NocturneVitals");
	try {
		VitalsApp app(page);
		app.Run();
	} catch (...) {
		Nocturne::Log::Exception("main");
		return 1;
	}
	Nocturne::Log::Stop();
	return 0;
}
