/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef KEYMAP_FILES_H
#define KEYMAP_FILES_H


#include <vector>

#include <Path.h>
#include <String.h>


// The key maps Haiku ships (in /boot/system/data/Keymaps), sorted by name.
void ListSystemKeymaps(std::vector<BPath>& keymaps);

// The key maps the user added (in ~/config/settings/Keymap), sorted by name.
void ListUserKeymaps(std::vector<BPath>& keymaps);

// ~/config/settings/Key_map, the file the input server reads at start up.
status_t CurrentKeymapPath(BPath& path);

// ~/config/settings/Keymap, the folder for the user's own key maps.
status_t UserKeymapFolder(BPath& path);

status_t ReadFileBytes(const char* path, std::vector<char>& data);
status_t WriteFileBytes(const char* path, const std::vector<char>& data);

// Makes the key map in this file the one in use now and the one used at the next start: it is
// copied to Key_map and loaded by the keymap command.
status_t UseKeymapFile(const char* path);

// The same for key map bytes that are not in a file of their own.
status_t UseKeymapBytes(const std::vector<char>& data);


#endif	// KEYMAP_FILES_H
