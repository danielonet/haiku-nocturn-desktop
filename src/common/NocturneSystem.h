/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_SYSTEM_H
#define NOCTURNE_SYSTEM_H


// Which system Nocturne runs on: Haiku, or RenkuOS, a fork of Haiku. A fork has the same
// programs, packages and settings, so Nocturne runs on both as it is, and only a few places ask
// which one it is: the names the windows show, the log, and where the build finds the source of
// app_server. A fork marks itself with a folder of its own in the system's data folder
// (renkuos, with a file called build in it). The functions are inline and use only the C
// library and find_directory(), so the log, which every program includes, can use them.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include <FindDirectory.h>
#include <SupportDefs.h>

namespace Nocturne {


enum SystemFlavor {
	kFlavorHaiku,
	kFlavorRenkuOS
};


// A folder is at most 1,023 characters, as in the callers below, and the room for what is
// added to it
static const size_t kPathSize = 1024 + 32;


// The folder with the data files of the system, /boot/system/data. Tests point
// NOCTURNE_SYSTEM_DATA_FOLDER at a folder of their own to play the other system.
inline bool
SystemDataFolder(char* path, size_t size)
{
	const char* folder = getenv("NOCTURNE_SYSTEM_DATA_FOLDER");
	if (folder != NULL && folder[0] != '\0') {
		strlcpy(path, folder, size);
		return true;
	}
	return find_directory(B_SYSTEM_DATA_DIRECTORY, -1, false, path, size) == B_OK;
}


// A system that is not marked as a fork is Haiku.
inline SystemFlavor
SystemFlavorAt(const char* dataFolder)
{
	char path[kPathSize];
	snprintf(path, sizeof(path), "%s/renkuos", dataFolder);
	struct stat status;
	if (stat(path, &status) == 0 && S_ISDIR(status.st_mode))
		return kFlavorRenkuOS;
	return kFlavorHaiku;
}


inline SystemFlavor
RunningSystemFlavor()
{
	char folder[1024];
	if (!SystemDataFolder(folder, sizeof(folder)))
		return kFlavorHaiku;
	return SystemFlavorAt(folder);
}


// The name to show people, for "back to stock Haiku" and the like.
inline const char*
SystemFlavorName(SystemFlavor flavor)
{
	return flavor == kFlavorRenkuOS ? "RenkuOS" : "Haiku";
}


inline const char*
RunningSystemName()
{
	return SystemFlavorName(RunningSystemFlavor());
}


// The build of a fork, the first line of its build file ("build00030"), without the line's end.
// Empty for Haiku, and for a fork that has no such file.
inline void
SystemBuildAt(const char* dataFolder, char* build, size_t size)
{
	if (size == 0)
		return;
	build[0] = '\0';
	if (SystemFlavorAt(dataFolder) != kFlavorRenkuOS)
		return;

	char path[kPathSize];
	snprintf(path, sizeof(path), "%s/renkuos/build", dataFolder);
	FILE* file = fopen(path, "r");
	if (file == NULL)
		return;
	if (fgets(build, size, file) == NULL)
		build[0] = '\0';
	fclose(file);
	size_t length = strcspn(build, "\r\n");
	build[length] = '\0';
}


// What the log says about the system: "Haiku R1~beta6 hrev59866+79", or for a fork the fork and
// its build in front, "RenkuOS build00030, Haiku R1~beta6+development hrev60072+1180". The
// kernel part is what uname() says, which on a fork still starts with "Haiku".
inline void
DescribeSystemAt(const char* dataFolder, const char* kernel, char* text, size_t size)
{
	if (size == 0)
		return;
	if (SystemFlavorAt(dataFolder) != kFlavorRenkuOS) {
		snprintf(text, size, "%s", kernel);
		return;
	}
	char build[64];
	SystemBuildAt(dataFolder, build, sizeof(build));
	if (build[0] != '\0')
		snprintf(text, size, "RenkuOS %s, %s", build, kernel);
	else
		snprintf(text, size, "RenkuOS, %s", kernel);
}


// The picture a desktop starts with, by its index from 0 to 3: the leaf pictures, and on a fork
// their "(RenkuOS)" version, with "renkuos" in the corner. Both sets are installed on both systems;
// this only says which one is the default. Returns false for an index that has no picture.
inline bool
DefaultDesktopWallpaper(SystemFlavor flavor, int32 desktop, char* name, size_t size)
{
	static const char* const kNames[] = {"Relief", "Drift", "Veins", "Sprout"};
	if (desktop < 0 || desktop >= 4)
		return false;
	snprintf(name, size, "Nocturne Desktop %d - %s%s.jpg", int(desktop + 1), kNames[desktop],
		flavor == kFlavorRenkuOS ? " (RenkuOS)" : "");
	return true;
}


}	// namespace Nocturne


#endif	// NOCTURNE_SYSTEM_H
