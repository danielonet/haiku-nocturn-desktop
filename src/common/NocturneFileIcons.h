/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_FILE_ICONS_H
#define NOCTURNE_FILE_ICONS_H


// The icons of the files and folders in the Nocturne style, for every program that shows them:
// Tracker, Nocturne Files, the file panels. They are written to the user's file type database
// (~/config/settings/mime_db), so Haiku's own database in the system package stays as it is.
// The icons are HVIF files in data/Nocturne/file-icons, with a table, file-icons.tsv, that says
// which file type gets which icon; see design/icons/files.
// Applying also makes Nocturne Files the program that opens folders (the preferred application of
// the folder type), and keeps the one that was there to be put back.

#include <SupportDefs.h>

namespace Nocturne {

// Gives the listed file types their Nocturne icons. An icon a person had set for one of the types
// themselves is kept aside first. Returns the number of types changed.
int32 ApplyFileIcons();

// Puts the icons back that ApplyFileIcons() replaced, and the ones kept aside.
int32 RestoreFileIcons();

}	// namespace Nocturne


#endif	// NOCTURNE_FILE_ICONS_H
