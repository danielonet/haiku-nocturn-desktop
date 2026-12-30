/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_PATHS_H
#define NOCTURNE_PATHS_H


// Where Nocturne's files are. install.sh puts them in the user's non-packaged folder, the
// Nocturne package puts the same tree in /boot/system, or in ~/config when it is installed for
// the home folder. A file found in the non-packaged folder wins, so a build made by hand
// overrides the package. The scripts look in the same order.

#include <Entry.h>
#include <FindDirectory.h>
#include <Path.h>

namespace Nocturne {


// relative is a path such as "bin/nocturne_look" or "add-ons/decorators/Nocturne". When the
// file is in none of them, path is the non-packaged one and the result is false.
inline bool
FindNocturneFile(const char* relative, BPath& path)
{
	const directory_which roots[3] = {B_USER_NONPACKAGED_DIRECTORY, B_SYSTEM_DIRECTORY,
		B_USER_CONFIG_DIRECTORY};
	for (int32 i = 0; i < 3; i++) {
		if (find_directory(roots[i], &path) != B_OK || path.Append(relative) != B_OK)
			continue;
		if (BEntry(path.Path()).Exists())
			return true;
	}
	if (find_directory(B_USER_NONPACKAGED_DIRECTORY, &path) == B_OK)
		path.Append(relative);
	return false;
}


}	// namespace Nocturne


#endif	// NOCTURNE_PATHS_H
