/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef INSTALLED_APPS_H
#define INSTALLED_APPS_H


#include <vector>

#include <OS.h>
#include <String.h>
#include <SupportDefs.h>


// A package that is installed on a volume, from the file in its packages folder. The size is the
// size of that file, which is what the package takes on the disk.
struct InstalledPackage {
	BString	name;
	BString	version;
	off_t	size;
	BString	path;
};

// What can be cleaned up on a volume: the old states of the packages (Haiku keeps the files of
// every package that was removed or replaced in a folder for each change, to be able to start an
// older state of the system) and the Trash.
struct CleanupPlan {
	std::vector<BString>	oldStates;
	off_t					oldStateBytes;
	std::vector<BString>	trashItems;
	off_t					trashBytes;
};

// How many of the newest states stay.
static const int32 kStatesKept = 3;

// "ale_libs-0.9.2~git-1-x86_64.hpkg" gives the name "ale_libs" and the version "0.9.2~git-1".
bool ParsePackageFileName(const char* fileName, BString* name, BString* version);

// The packages of the volume that is mounted at root, biggest first: the system's and the
// user's. Nothing when there are none.
void ScanPackages(const char* root, std::vector<InstalledPackage>& packages);

// The names that are not among the newest "kept" ones. The names of the states sort by the time
// they were made.
std::vector<BString> OldStates(std::vector<BString> names, int32 kept);

void PlanCleanup(const char* root, CleanupPlan* plan);

// The size of a file, or of everything in a folder.
off_t TreeSize(const char* path);

// Deletes the file, or the folder with everything in it. Links are removed, not followed.
status_t RemoveTree(const char* path);


#endif	// INSTALLED_APPS_H
