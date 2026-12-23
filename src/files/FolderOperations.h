/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef FOLDER_OPERATIONS_H
#define FOLDER_OPERATIONS_H


#include <Entry.h>
#include <String.h>


// Moves an item into the Trash of its own disk and records where it came from, so Tracker's
// Restore works on it.
status_t MoveToTrash(const entry_ref& item);

// Moves an item into a folder on the same disk. B_CROSS_DEVICE_LINK when the folder is on
// another disk, B_FILE_EXISTS when the name is taken, B_BAD_VALUE for a folder into itself.
status_t MoveIntoFolder(const entry_ref& item, const entry_ref& folder);

// Makes a folder called "name" in "parent".
status_t CreateFolder(const entry_ref& parent, const char* name);

// Gives an item a new name in the same folder.
status_t RenameItem(const entry_ref& item, const char* name);

// Whether "name" is taken in the folder.
bool NameTaken(const entry_ref& folder, const char* name);


#endif	// FOLDER_OPERATIONS_H
