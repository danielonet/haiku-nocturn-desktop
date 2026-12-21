/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef KEYMAPS_H
#define KEYMAPS_H


#include <vector>

#include <Path.h>
#include <String.h>


// The key maps Haiku ships and the user added, as paths.
void ListKeymaps(std::vector<BPath>& keymaps);

// The name of the key map in use: the Keymaps file that has the same bytes as Key_map.
BString CurrentKeymapName();

// "US-International" becomes "US", "German" becomes "GER".
BString KeymapAbbreviation(const BString& name);


#endif	// KEYMAPS_H
