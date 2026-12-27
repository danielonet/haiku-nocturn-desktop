/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_FILE_ICON_TABLE_H
#define NOCTURNE_FILE_ICON_TABLE_H


// The text parts of the file icons (NocturneFileIcons.h), apart from any file: the table that
// says which file type gets which icon, the list of the types that were changed, and the names
// of the files where the icons and their backups are kept.

#include <vector>

#include <String.h>


namespace Nocturne {


struct FileIconEntry {
	BString	type;
	BString	name;
};


// The table, file-icons.tsv: one line for each type, the type, a tab and the name of the icon.
// A line without a tab, or with the tab first, is left out.
void ParseFileIconTable(const char* text, std::vector<FileIconEntry>& entries);

// The types that were changed, one on each line. Empty lines are left out.
void ParseTypeList(const char* text, std::vector<BString>& types);

// "text/x-source-code" as a name for a file: "text_x-source-code"
BString FileNameForType(const BString& type);

// The name of the HVIF file of an icon: "folder" is "folder.hvif".
BString HvifFileName(const BString& base);


}	// namespace Nocturne


#endif	// NOCTURNE_FILE_ICON_TABLE_H
