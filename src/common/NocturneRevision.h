/*
 * Copyright 2027, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_REVISION_H
#define NOCTURNE_REVISION_H


// Whether the window look and the control look may load on the running system.
//
// Both are add-ons built against the private headers of one Haiku revision. They run inside
// app_server (the window look) and inside every program (the control look). When Haiku changes
// the classes they build on, an add-on that was not rebuilt can crash app_server and take the
// desktop with it. So an add-on loads only on a revision that was tested. On any other revision
// it refuses: app_server keeps its own window look, the programs keep Haiku's own controls, and
// the rest of Nocturne (programs, dock, launcher, colors, wallpapers) is not affected.
//
// The tested ranges are below, and are the only place to change when a newer revision has been
// tried. A person who wants to try an untested revision anyway creates the file
// ~/config/settings/Nocturne/allow-untested.
//
// The functions are inline and use only the C library and find_directory(), because an add-on
// in app_server cannot link the Nocturne libraries.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/utsname.h>

#include <FindDirectory.h>
#include <SupportDefs.h>

#include "NocturneSystem.h"

namespace Nocturne {


// A range is first to last, both included. A revision is "hrev60764", or "hrev60072+1180" for a
// build that is some commits past it; the range compares the number first and the commits second.
// Haiku's range takes every number of commits, because a release branch (hrev59866+79) has
// no meaning beyond its number.
#ifndef NOCTURNE_HAIKU_LAST_REVISION
#	define NOCTURNE_HAIKU_LAST_REVISION 60764
#endif

static const int32 kHaikuFirstRevision = 59866;
static const int32 kHaikuLastRevision = NOCTURNE_HAIKU_LAST_REVISION;

static const int32 kRenkuOSRevision = 60072;
static const int32 kRenkuOSFirstCommits = 1180;
static const int32 kRenkuOSLastCommits = 1180;


// Reads "hrev60764" or "hrev60072+1180" at the start of the version text of uname() ("hrev60764
// Dec 21 2026 12:34:56"). Returns false when the text holds no revision.
inline bool
ParseRevision(const char* version, int32* revision, int32* commits)
{
	*revision = 0;
	*commits = 0;
	if (version == NULL)
		return false;

	const char* mark = strstr(version, "hrev");
	if (mark == NULL)
		return false;

	const char* number = mark + 4;
	char* end = NULL;
	long value = strtol(number, &end, 10);
	if (end == number || value <= 0 || value > 0x7ffffff)
		return false;
	*revision = static_cast<int32>(value);

	if (*end == '+' || *end == '_') {
		const char* extra = end + 1;
		long more = strtol(extra, &end, 10);
		if (end != extra && more >= 0 && more <= 0x7ffffff)
			*commits = static_cast<int32>(more);
	}
	return true;
}


// The revision and commits of a build are in the range of the system it runs on.
inline bool
IsTestedRevision(SystemFlavor flavor, int32 revision, int32 commits)
{
	if (flavor == kFlavorRenkuOS) {
		return revision == kRenkuOSRevision && commits >= kRenkuOSFirstCommits
			&& commits <= kRenkuOSLastCommits;
	}
	return revision >= kHaikuFirstRevision && revision <= kHaikuLastRevision;
}


// The file a person creates to load the add-ons on a revision that is not tested.
inline bool
UntestedAllowed(const char* settingsFolder)
{
	char path[kPathSize];
	snprintf(path, sizeof(path), "%s/Nocturne/allow-untested", settingsFolder);
	struct stat status;
	return stat(path, &status) == 0;
}


// The decision, with the inputs given so that a test can play any system. reason gets a short
// text for the log when the answer is no.
inline bool
LookAllowedFor(const char* version, SystemFlavor flavor, const char* settingsFolder,
	char* reason, size_t reasonSize)
{
	if (reasonSize > 0)
		reason[0] = '\0';

	int32 revision;
	int32 commits;
	if (!ParseRevision(version, &revision, &commits)) {
		if (UntestedAllowed(settingsFolder))
			return true;
		snprintf(reason, reasonSize, "no revision in the system version");
		return false;
	}

	if (IsTestedRevision(flavor, revision, commits) || UntestedAllowed(settingsFolder))
		return true;

	snprintf(reason, reasonSize, "%s hrev%d+%d is not a tested revision",
		SystemFlavorName(flavor), static_cast<int>(revision), static_cast<int>(commits));
	return false;
}


// The decision for the running system.
inline bool
LookAllowed(char* reason, size_t reasonSize)
{
	struct utsname name;
	char settingsFolder[kPathSize];
	if (uname(&name) != 0
		|| find_directory(B_USER_SETTINGS_DIRECTORY, -1, false, settingsFolder,
			sizeof(settingsFolder)) != B_OK) {
		// without a version there is nothing to check against: stay safe
		if (reasonSize > 0)
			snprintf(reason, reasonSize, "the system version cannot be read");
		return false;
	}
	return LookAllowedFor(name.version, RunningSystemFlavor(), settingsFolder, reason,
		reasonSize);
}


// One line in ~/config/settings/Nocturne/logs/look.log, for a person who wonders why the window
// look is not there. The file stops growing at 16 KB.
inline void
RecordRefusedLook(const char* what, const char* reason)
{
	char folder[kPathSize];
	if (find_directory(B_USER_SETTINGS_DIRECTORY, -1, false, folder, sizeof(folder)) != B_OK)
		return;

	char path[kPathSize];
	snprintf(path, sizeof(path), "%s/Nocturne/logs/look.log", folder);
	struct stat status;
	if (stat(path, &status) == 0 && status.st_size > 16 * 1024)
		return;

	FILE* file = fopen(path, "a");
	if (file == NULL)
		return;
	fprintf(file, "The %s did not load: %s. Create ~/config/settings/Nocturne/allow-untested to"
		" load it anyway.\n", what, reason);
	fclose(file);
}


}	// namespace Nocturne


#endif	// NOCTURNE_REVISION_H
