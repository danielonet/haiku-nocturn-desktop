/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "Keymaps.h"

#include <string.h>
#include <vector>

#include <Directory.h>
#include <File.h>
#include <FindDirectory.h>
#include <Path.h>
#include <String.h>
#include <SupportDefs.h>
#include <ctype.h>


// The key maps Haiku ships and the user added, as paths.
void
ListKeymaps(std::vector<BPath>& keymaps)
{
	directory_which places[] = {
		B_SYSTEM_DATA_DIRECTORY, B_USER_DATA_DIRECTORY, B_USER_NONPACKAGED_DATA_DIRECTORY};
	for (size_t i = 0; i < sizeof(places) / sizeof(places[0]); i++) {
		BPath path;
		if (find_directory(places[i], &path) != B_OK)
			continue;
		path.Append("Keymaps");
		BDirectory directory(path.Path());
		entry_ref ref;
		while (directory.GetNextRef(&ref) == B_OK) {
			BPath keymap(&ref);
			// the names go into a shell command, so odd ones are left out
			if (strchr(keymap.Path(), '\'') == NULL)
				keymaps.push_back(keymap);
		}
	}
}


// The name of the key map in use: the Keymaps file that has the same bytes as Key_map.
BString
CurrentKeymapName()
{
	BPath settings;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &settings) != B_OK)
		return BString();
	settings.Append("Key_map");
	BFile current(settings.Path(), B_READ_ONLY);
	off_t size = 0;
	if (current.GetSize(&size) != B_OK || size <= 0 || size > 65536)
		return BString();
	std::vector<char> currentData(size);
	if (current.Read(&currentData[0], size) != size)
		return BString();

	std::vector<BPath> keymaps;
	ListKeymaps(keymaps);
	for (size_t i = 0; i < keymaps.size(); i++) {
		BFile file(keymaps[i].Path(), B_READ_ONLY);
		off_t fileSize = 0;
		if (file.GetSize(&fileSize) != B_OK || fileSize != size)
			continue;
		std::vector<char> data(size);
		if (file.Read(&data[0], size) == size && memcmp(&data[0], &currentData[0], size) == 0)
			return BString(keymaps[i].Leaf());
	}
	return BString();
}


// "US-International" becomes "US", "German" becomes "GER".
BString
KeymapAbbreviation(const BString& name)
{
	BString abbreviation;
	for (int32 i = 0; i < name.Length() && abbreviation.Length() < 3; i++) {
		char c = name.ByteAt(i);
		if (c == ' ' || c == '-' || c == '(')
			break;
		abbreviation << static_cast<char>(toupper(c));
	}
	return abbreviation;
}
