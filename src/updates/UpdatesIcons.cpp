/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "UpdatesIcons.h"

#include <string.h>

#include <Bitmap.h>
#include <Directory.h>
#include <Entry.h>
#include <FindDirectory.h>
#include <MimeType.h>
#include <NodeInfo.h>
#include <Path.h>
#include <String.h>

#include "NocturneUpdates.h"


using namespace Nocturne;


// The file called name (ignoring case) in folder. A package that ships several files puts its
// application in a folder of the same name, so a folder is searched one level down.
static bool
FindFile(const BPath& folder, const char* name, entry_ref& ref, bool inside)
{
	BDirectory directory(folder.Path());
	BEntry entry;
	while (directory.GetNextEntry(&entry) == B_OK) {
		char fileName[B_FILE_NAME_LENGTH];
		if (entry.GetName(fileName) != B_OK || strcasecmp(fileName, name) != 0)
			continue;
		if (!entry.IsDirectory())
			return entry.GetRef(&ref) == B_OK;
		BPath subfolder;
		if (!inside && entry.GetPath(&subfolder) == B_OK && FindFile(subfolder, name, ref, true))
			return true;
	}
	return false;
}


BBitmap*
LoadIcon(const UpdateItem& item)
{
	BBitmap* icon = new BBitmap(BRect(0, 0, 31, 31), B_RGBA32);

	// the application's own name first, then the package's: "app:webpositive" is the file
	// WebPositive, and a package called vision holds the application Vision
	BString names[2] = {item.applicationName, item.name};
	const directory_which folders[] = {B_SYSTEM_APPS_DIRECTORY, B_SYSTEM_PREFERENCES_DIRECTORY};
	for (int32 n = 0; n < 2; n++) {
		if (names[n].Length() == 0)
			continue;
		for (size_t i = 0; i < sizeof(folders) / sizeof(folders[0]); i++) {
			BPath path;
			entry_ref ref;
			if (find_directory(folders[i], &path) == B_OK
				&& FindFile(path, names[n].String(), ref, false)
				&& BNodeInfo::GetTrackerIcon(&ref, icon, B_LARGE_ICON) == B_OK)
				return icon;
		}
	}

	BMimeType type("application/x-vnd.haiku-package");
	if (type.GetIcon(icon, B_LARGE_ICON) == B_OK)
		return icon;
	delete icon;
	return NULL;
}
