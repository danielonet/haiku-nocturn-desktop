/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "FolderOperations.h"

#include <Directory.h>
#include <FindDirectory.h>
#include <Node.h>
#include <Path.h>
#include <Volume.h>

#include "FilesLogic.h"


status_t
MoveToTrash(const entry_ref& item)
{
	BEntry entry(&item);
	BPath original;
	status_t status = entry.InitCheck();
	if (status == B_OK)
		status = entry.GetPath(&original);
	if (status != B_OK)
		return status;

	BVolume volume(item.device);
	BPath trashPath;
	status = find_directory(B_TRASH_DIRECTORY, &trashPath, true, &volume);
	if (status != B_OK)
		return status;

	BDirectory trash(trashPath.Path());
	BString name(item.name);
	for (int32 number = 2; trash.Contains(name); number++) {
		name = item.name;
		name << ' ' << number;
	}
	status = entry.MoveTo(&trash, name);
	if (status != B_OK)
		return status;

	BString originalPath(original.Path());
	BNode(&entry).WriteAttrString("_trk/original_path", &originalPath);
	return B_OK;
}


status_t
MoveIntoFolder(const entry_ref& item, const entry_ref& folder)
{
	if (item.device != folder.device)
		return B_CROSS_DEVICE_LINK;

	BEntry entry(&item);
	BEntry target(&folder, true);
	BPath itemPath;
	BPath targetPath;
	if (entry.GetPath(&itemPath) != B_OK || target.GetPath(&targetPath) != B_OK)
		return B_ENTRY_NOT_FOUND;
	if (IsInside(targetPath.Path(), itemPath.Path()))
		return B_BAD_VALUE;

	BDirectory directory(&target);
	if (directory.Contains(item.name))
		return B_FILE_EXISTS;
	return entry.MoveTo(&directory);
}


status_t
CreateFolder(const entry_ref& parent, const char* name)
{
	BDirectory directory(&parent);
	status_t status = directory.InitCheck();
	if (status != B_OK)
		return status;
	return directory.CreateDirectory(name, NULL);
}


status_t
RenameItem(const entry_ref& item, const char* name)
{
	BEntry entry(&item);
	BEntry parent;
	if (entry.GetParent(&parent) != B_OK)
		return B_ENTRY_NOT_FOUND;
	BDirectory directory(&parent);
	if (directory.Contains(name))
		return B_FILE_EXISTS;
	return entry.Rename(name);
}


bool
NameTaken(const entry_ref& folder, const char* name)
{
	BDirectory directory(&folder);
	return directory.Contains(name);
}
