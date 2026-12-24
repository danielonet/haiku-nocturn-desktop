/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef FOLDER_LISTING_H
#define FOLDER_LISTING_H


#include <vector>

#include <Entry.h>
#include <String.h>


enum SortKey {
	kSortByName,
	kSortBySize,
	kSortByModified,
	kSortByType
};


struct FileItem {
	BString		name;
	entry_ref	ref;
	bool		isDirectory;
	off_t		size;
	time_t		modified;
	BString		type;		// the MIME type, "application/x-vnd.Be-directory" for a folder
	bool		guessed;	// the file has no type of its own, "type" comes from its contents
};


// Reads the entries of a folder. Entries whose names start with a dot are left out unless
// "showHidden" is set. A link to a folder counts as a folder.
status_t ReadFolder(const entry_ref& folder, bool showHidden, std::vector<FileItem>& items);

// Folders first, then the key; "reverse" turns the key's order around, not the folders-first rule.
void SortItems(std::vector<FileItem>& items, SortKey key, bool reverse);

// The short name of a MIME type for people: "Text file", "PNG image". Falls back to the type.
BString TypeDescription(const char* mimeType);


#endif	// FOLDER_LISTING_H
