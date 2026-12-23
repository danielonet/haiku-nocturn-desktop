/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "KeymapFiles.h"

#include <stdlib.h>
#include <string.h>

#include <algorithm>

#include <Directory.h>
#include <File.h>
#include <FindDirectory.h>

#include "KeymapBytes.h"
#include "NocturneLog.h"


static bool
LeafBefore(const BPath& first, const BPath& second)
{
	return strcasecmp(first.Leaf(), second.Leaf()) < 0;
}


static void
ListFolder(directory_which which, const char* leaf, std::vector<BPath>& keymaps)
{
	keymaps.clear();
	BPath folder;
	if (find_directory(which, &folder) != B_OK)
		return;
	folder.Append(leaf);
	BDirectory directory(folder.Path());
	entry_ref ref;
	while (directory.GetNextRef(&ref) == B_OK) {
		BPath keymap(&ref);
		// the path goes into a shell command, so odd names are left out
		if (strchr(keymap.Path(), '\'') == NULL)
			keymaps.push_back(keymap);
	}
	std::sort(keymaps.begin(), keymaps.end(), LeafBefore);
}


void
ListSystemKeymaps(std::vector<BPath>& keymaps)
{
	ListFolder(B_SYSTEM_DATA_DIRECTORY, "Keymaps", keymaps);
}


void
ListUserKeymaps(std::vector<BPath>& keymaps)
{
	ListFolder(B_USER_SETTINGS_DIRECTORY, "Keymap", keymaps);
}


status_t
CurrentKeymapPath(BPath& path)
{
	status_t status = find_directory(B_USER_SETTINGS_DIRECTORY, &path);
	if (status != B_OK)
		return status;
	return path.Append("Key_map");
}


status_t
UserKeymapFolder(BPath& path)
{
	status_t status = find_directory(B_USER_SETTINGS_DIRECTORY, &path);
	if (status != B_OK)
		return status;
	return path.Append("Keymap");
}


status_t
ReadFileBytes(const char* path, std::vector<char>& data)
{
	data.clear();
	BFile file(path, B_READ_ONLY);
	status_t status = file.InitCheck();
	if (status != B_OK)
		return status;
	off_t size = 0;
	status = file.GetSize(&size);
	if (status != B_OK)
		return status;
	// a key map is a few kilobytes
	if (size <= 0 || size > 65536)
		return B_BAD_VALUE;
	data.resize(static_cast<size_t>(size));
	ssize_t read = file.Read(&data[0], data.size());
	if (read != static_cast<ssize_t>(data.size())) {
		data.clear();
		return read < 0 ? static_cast<status_t>(read) : B_IO_ERROR;
	}
	return B_OK;
}


status_t
WriteFileBytes(const char* path, const std::vector<char>& data)
{
	BFile file(path, B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	status_t status = file.InitCheck();
	if (status != B_OK)
		return status;
	ssize_t written = file.Write(data.empty() ? NULL : &data[0], data.size());
	if (written != static_cast<ssize_t>(data.size()))
		return written < 0 ? static_cast<status_t>(written) : B_IO_ERROR;
	return B_OK;
}


status_t
UseKeymapBytes(const std::vector<char>& data)
{
	BPath current;
	status_t status = CurrentKeymapPath(current);
	if (status != B_OK)
		return status;
	if (strchr(current.Path(), '\'') != NULL)
		return B_BAD_VALUE;
	status = WriteFileBytes(current.Path(), data);
	if (status != B_OK)
		return status;

	BString command;
	command << "keymap -l '" << current.Path() << "' > /dev/null 2>&1";
	if (system(command.String()) != 0) {
		Nocturne::Log::Error("keymap -l failed for %s", current.Path());
		return B_ERROR;
	}
	return B_OK;
}


status_t
UseKeymapFile(const char* path)
{
	std::vector<char> data;
	status_t status = ReadFileBytes(path, data);
	if (status != B_OK)
		return status;
	if (!LooksLikeKeymap(data))
		return B_BAD_DATA;
	return UseKeymapBytes(data);
}
