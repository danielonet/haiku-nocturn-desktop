/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// nocturne_groups: the folders of application shortcuts that the launcher shows.
//   nocturne_groups --scan     make or update the folders and the links
//   nocturne_groups --list     show the folders with the applications in them
//   nocturne_groups --remove   delete the links and folders Nocturne made, nothing else

#include <stdio.h>
#include <string.h>

#include <Application.h>
#include <String.h>

#include "NocturneApps.h"
#include "NocturneLog.h"

using namespace Nocturne;


static int
Usage()
{
	fprintf(stderr, "usage: nocturne_groups --scan | --list | --remove\n");
	return 1;
}


static int
Run(int argc, char** argv)
{
	if (argc != 2)
		return Usage();

	// BAppFileInfo needs a connection to the registrar
	BApplication application("application/x-vnd.Nocturne-Groups");

	if (strcmp(argv[1], "--remove") == 0) {
		BString left;
		if (AppFolders::Remove(&left) != B_OK)
			return 1;
		if (left.Length() > 0)
			printf("Left in place, because Nocturne did not make it:\n%s", left.String());
		return 0;
	}

	AppCatalog catalog(false);
	catalog.Scan();
	if (strcmp(argv[1], "--scan") == 0) {
		if (AppFolders::Sync(catalog) != B_OK) {
			fprintf(stderr, "nocturne_groups: could not make the folders\n");
			return 1;
		}
		return 0;
	}
	if (strcmp(argv[1], "--list") == 0) {
		for (int32 group = 0; group < catalog.CountGroups(); group++) {
			bool first = true;
			for (int32 i = 0; i < catalog.CountApps(); i++) {
				const AppEntry* app = catalog.AppAt(i);
				if (app->group != group)
					continue;
				if (first)
					printf("%s\n", catalog.GroupName(group));
				first = false;
				printf("\t%s\n", app->name.String());
			}
		}
		return 0;
	}
	return Usage();
}


int
main(int argc, char** argv)
{
	Nocturne::Log::Start("nocturne_groups");
	BString arguments;
	for (int32 i = 1; i < argc; i++)
		arguments << " " << argv[i];
	Nocturne::Log::Info("run:%s", arguments.String());
	int result = 1;
	try {
		result = Run(argc, argv);
	} catch (...) {
		Nocturne::Log::Exception("main");
	}
	if (result != 0)
		Nocturne::Log::Error("failed with status %d", static_cast<int>(result));
	Nocturne::Log::Stop();
	return result;
}
