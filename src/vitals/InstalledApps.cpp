/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "InstalledApps.h"

#include <algorithm>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include <Directory.h>
#include <Entry.h>
#include <Path.h>
#include <SymLink.h>


bool
ParsePackageFileName(const char* fileName, BString* name, BString* version)
{
	BString text(fileName);
	int32 suffix = text.FindLast(".hpkg");
	if (suffix < 0 || suffix != text.Length() - 5)
		return false;
	text.Truncate(suffix);

	// name-version-revision-architecture, counted from the end
	int32 architecture = text.FindLast('-');
	if (architecture <= 0)
		return false;
	int32 revision = text.FindLast('-', architecture - 1);
	if (revision <= 0)
		return false;
	int32 versionStart = text.FindLast('-', revision - 1);
	if (versionStart <= 0)
		return false;
	text.CopyInto(*name, 0, versionStart);
	BString number, release;
	text.CopyInto(number, versionStart + 1, revision - versionStart - 1);
	text.CopyInto(release, revision + 1, architecture - revision - 1);
	*version = number;
	*version << '-' << release;
	return name->Length() > 0 && number.Length() > 0;
}


static void
ScanFolder(const char* folder, std::vector<InstalledPackage>& packages)
{
	BDirectory directory(folder);
	if (directory.InitCheck() != B_OK)
		return;
	BEntry entry;
	while (directory.GetNextEntry(&entry) == B_OK) {
		char fileName[B_FILE_NAME_LENGTH];
		struct stat status;
		if (entry.GetName(fileName) != B_OK || entry.GetStat(&status) != B_OK
			|| !S_ISREG(status.st_mode)) {
			continue;
		}
		InstalledPackage package;
		if (!ParsePackageFileName(fileName, &package.name, &package.version))
			continue;
		package.size = status.st_size;
		package.path = folder;
		package.path << '/' << fileName;
		packages.push_back(package);
	}
}


static bool
BiggerFirst(const InstalledPackage& first, const InstalledPackage& second)
{
	if (first.size != second.size)
		return first.size > second.size;
	return first.name < second.name;
}


void
ScanPackages(const char* root, std::vector<InstalledPackage>& packages)
{
	packages.clear();
	BString system(root);
	system << "/system/packages";
	ScanFolder(system.String(), packages);
	BString user(root);
	user << "/home/config/packages";
	ScanFolder(user.String(), packages);
	std::sort(packages.begin(), packages.end(), BiggerFirst);
}


std::vector<BString>
OldStates(std::vector<BString> names, int32 kept)
{
	std::vector<BString> old;
	std::sort(names.begin(), names.end());
	int32 count = static_cast<int32>(names.size());
	for (int32 i = 0; i < count - kept; i++)
		old.push_back(names[i]);
	return old;
}


off_t
TreeSize(const char* path)
{
	BEntry entry(path);
	struct stat status;
	if (entry.GetStat(&status) != B_OK)
		return 0;
	off_t size = status.st_size;
	if (!S_ISDIR(status.st_mode))
		return size;
	BDirectory directory(path);
	BEntry child;
	while (directory.GetNextEntry(&child) == B_OK) {
		BPath childPath;
		if (child.GetPath(&childPath) == B_OK)
			size += TreeSize(childPath.Path());
	}
	return size;
}


status_t
RemoveTree(const char* path)
{
	BEntry entry(path);
	if (entry.InitCheck() != B_OK)
		return entry.InitCheck();
	if (entry.IsDirectory()) {
		BDirectory directory(path);
		BEntry child;
		while (directory.GetNextEntry(&child) == B_OK) {
			BPath childPath;
			if (child.GetPath(&childPath) == B_OK)
				RemoveTree(childPath.Path());
		}
	}
	return entry.Remove();
}


void
PlanCleanup(const char* root, CleanupPlan* plan)
{
	plan->oldStates.clear();
	plan->oldStateBytes = 0;
	plan->trashItems.clear();
	plan->trashBytes = 0;

	BString administrative(root);
	administrative << "/system/packages/administrative";
	BDirectory directory(administrative.String());
	std::vector<BString> states;
	BEntry entry;
	while (directory.GetNextEntry(&entry) == B_OK) {
		char fileName[B_FILE_NAME_LENGTH];
		if (entry.GetName(fileName) == B_OK && strncmp(fileName, "state_", 6) == 0
			&& entry.IsDirectory()) {
			states.push_back(BString(fileName));
		}
	}
	std::vector<BString> old = OldStates(states, kStatesKept);
	for (size_t i = 0; i < old.size(); i++) {
		BString path(administrative);
		path << '/' << old[i];
		plan->oldStates.push_back(path);
		plan->oldStateBytes += TreeSize(path.String());
	}

	BString trash(root);
	trash << "/trash";
	BDirectory trashDirectory(trash.String());
	while (trashDirectory.GetNextEntry(&entry) == B_OK) {
		BPath path;
		if (entry.GetPath(&path) == B_OK) {
			plan->trashItems.push_back(BString(path.Path()));
			plan->trashBytes += TreeSize(path.Path());
		}
	}
}
