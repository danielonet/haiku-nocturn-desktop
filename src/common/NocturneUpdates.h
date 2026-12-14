/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_UPDATES_H
#define NOCTURNE_UPDATES_H


// Finds out which installed packages have a newer version, for the top bar mark and the Updates
// app. The check is "pkgman update" with its question answered "no", which refreshes the
// repository lists, prints what it would change and installs nothing. The summaries and the kind
// of each package come from the repository caches Haiku keeps.
//
// The last answer is kept in ~/config/settings/Nocturne/updates (keys count and checked), so the
// top bar can show the mark without asking again.

#include <String.h>

#include <time.h>
#include <vector>

namespace Nocturne {

enum UpdateKind {
	kUpdateApplication,
	kUpdateSystem,
	kUpdateTool,
	kUpdateLibrary,
	kUpdateOther
};


struct UpdateItem {
	BString name;
	BString oldVersion;
	BString newVersion;
	BString repository;
	BString summary;
	BString applicationName;
	int32 kind;
	bool needsRestart;
};


// Reads the "upgrade package" lines of pkgman's output. Returns how many were found.
int32 ParseUpdateOutput(const char* output, std::vector<UpdateItem>& items);

// Runs the check and adds summaries and kinds. error is set when pkgman could not tell.
status_t CheckForUpdates(std::vector<UpdateItem>& items, BString& error);

// "gcc-15.3.0_2026_10_11-2-x86_64.hpkg" gives "gcc". Returns false for other lines.
bool ParseDownloadedPackage(const char* line, BString& name);

// The last answer of CheckForUpdates(), shared by the top bar and the Updates app.
void SaveUpdateState(int32 count);
int32 LoadUpdateCount(time_t* checked = NULL);


}	// namespace Nocturne


#endif	// NOCTURNE_UPDATES_H
