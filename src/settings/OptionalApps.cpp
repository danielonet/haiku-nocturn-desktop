/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "OptionalApps.h"

#include <string.h>

#include <Directory.h>
#include <Entry.h>
#include <FindDirectory.h>
#include <Path.h>

#include "SettingsActions.h"


const OptionalApp kOptionalApps[kOptionalAppCount] = {
	{"claude", "Claude CLI", "The Claude command line tool, with Node.js and npm"},
	{"firefox", "Firefox", "The web browser"},
	{"inkwell", "Inkwell", "A text editor for Markdown files, from its GitHub releases"},
};


bool
OptionalAppInstalled(const char* key)
{
	if (strcmp(key, "claude") == 0) {
		BPath path;
		if (find_directory(B_USER_NONPACKAGED_DIRECTORY, &path) != B_OK)
			return false;
		path.Append("bin/claude");
		return BEntry(path.Path()).Exists();
	}
	return PackagesInstalled(key);
}


BString
OptionalAppsCommand(const std::vector<BString>& keys)
{
	BString names;
	for (int32 i = 0; i < kOptionalAppCount; i++) {
		for (size_t j = 0; j < keys.size(); j++) {
			if (keys[j] == kOptionalApps[i].key) {
				names << ' ' << kOptionalApps[i].key;
				break;
			}
		}
	}
	if (names.Length() == 0)
		return "";
	BString command("nocturne_extras");
	command << names << " 2>&1";
	return command;
}
