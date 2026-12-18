/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NocturneSystemIcons.h"

#include <string.h>
#include <strings.h>
#include <vector>

#include <AppFileInfo.h>
#include <Directory.h>
#include <File.h>
#include <fs_attr.h>
#include <FindDirectory.h>
#include <IconUtils.h>
#include <Mime.h>
#include <Node.h>
#include <Path.h>
#include <String.h>
#include <TypeConstants.h>

#include "NocturneLog.h"
#include "NocturnePaths.h"

namespace Nocturne {

static const char* const kIconAttribute = "BEOS:ICON";
static const char* const kIconFolder = "data/Nocturne/system-icons/";

struct SystemProgram {
	const char* signature;
	// the file name of the program, or NULL when the signature is enough
	const char* fileName;
	const char* icon;
};

// The Deskbar shares its signature with the Nocturne dock, so it is told apart by its file name.
static const SystemProgram kSystemPrograms[] = {
	{"application/x-vnd.Haiku-Terminal", NULL, "terminal"},
	{"application/x-vnd.Be-TRAK", NULL, "tracker"},
	{"application/x-vnd.Haiku-WebPositive", NULL, "webpositive"},
	{"application/x-vnd.Haiku-HaikuDepot", NULL, "haikudepot"},
	{"application/x-vnd.Be-TSKB", "Deskbar", "deskbar"},
};
static const int32 kSystemProgramCount = sizeof(kSystemPrograms) / sizeof(kSystemPrograms[0]);


static bool
ReadIcon(const char* name, std::vector<uint8>& data)
{
	BString relative(kIconFolder);
	relative << name << ".hvif";
	BPath path;
	if (!FindNocturneFile(relative.String(), path))
		return false;

	BFile file(path.Path(), B_READ_ONLY);
	off_t size = 0;
	if (file.InitCheck() != B_OK || file.GetSize(&size) != B_OK || size <= 0)
		return false;

	data.resize(size);
	return file.Read(&data[0], size) == size;
}


// The folder where the first icon of a place is kept for RestoreSystemIcons().
static bool
BackupPath(const char* name, BPath& path)
{
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK
		|| path.Append("Nocturne/system-icons-backup") != B_OK) {
		return false;
	}
	create_directory(path.Path(), 0755);
	return path.Append(name) == B_OK;
}


// Writes the icon of a place. The icon that was there goes to the backup first, unless there is
// a backup already. An empty backup file means the place had no icon attribute.
static void
SetPlaceIcon(const char* place, const char* backupName, const std::vector<uint8>& icon)
{
	BNode node(place);
	if (node.InitCheck() != B_OK)
		return;

	BPath backupPath;
	if (BackupPath(backupName, backupPath) && !BEntry(backupPath.Path()).Exists()) {
		BFile backup(backupPath.Path(), B_WRITE_ONLY | B_CREATE_FILE);
		attr_info info;
		if (node.GetAttrInfo(kIconAttribute, &info) == B_OK && info.size > 0) {
			std::vector<uint8> original(info.size);
			if (node.ReadAttr(kIconAttribute, B_VECTOR_ICON_TYPE, 0, &original[0], info.size)
					== info.size) {
				backup.Write(&original[0], info.size);
			}
		}
	}

	ssize_t written = node.WriteAttr(kIconAttribute, B_VECTOR_ICON_TYPE, 0, &icon[0],
		icon.size());
	if (written != static_cast<ssize_t>(icon.size()))
		Log::Error("cannot write the icon of %s", place);
}


static void
RestorePlaceIcon(const char* place, const char* backupName)
{
	BPath backupPath;
	if (!BackupPath(backupName, backupPath))
		return;
	BFile backup(backupPath.Path(), B_READ_ONLY);
	off_t size = 0;
	if (backup.InitCheck() != B_OK || backup.GetSize(&size) != B_OK)
		return;

	BNode node(place);
	if (node.InitCheck() != B_OK)
		return;

	if (size > 0) {
		std::vector<uint8> original(size);
		if (backup.Read(&original[0], size) == size) {
			node.WriteAttr(kIconAttribute, B_VECTOR_ICON_TYPE, 0, &original[0], size);
		}
	} else
		node.RemoveAttr(kIconAttribute);
	BEntry(backupPath.Path()).Remove();
}


static const char*
TrashPath()
{
	return "/boot/trash";
}


BBitmap*
SystemIconNamed(const char* name, int32 size)
{
	std::vector<uint8> data;
	if (!ReadIcon(name, data))
		return NULL;
	BBitmap* icon = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGBA32);
	if (BIconUtils::GetVectorIcon(&data[0], data.size(), icon) != B_OK) {
		delete icon;
		return NULL;
	}
	return icon;
}


BBitmap*
SystemIconFor(const entry_ref& ref, int32 size)
{
	BFile file(&ref, B_READ_ONLY);
	BAppFileInfo appFileInfo(&file);
	char signature[B_MIME_TYPE_LENGTH];
	if (file.InitCheck() != B_OK || appFileInfo.GetSignature(signature) != B_OK)
		return NULL;

	for (int32 i = 0; i < kSystemProgramCount; i++) {
		const SystemProgram& program = kSystemPrograms[i];
		if (strcasecmp(signature, program.signature) != 0)
			continue;
		if (program.fileName != NULL && strcmp(ref.name, program.fileName) != 0)
			continue;

		return SystemIconNamed(program.icon, size);
	}
	return NULL;
}


void
ApplySystemIcons()
{
	std::vector<uint8> data;
	if (ReadIcon("disk", data))
		SetPlaceIcon("/boot", "disk.vicn", data);
	UpdateTrashIcon();
}


void
UpdateTrashIcon()
{
	BDirectory trash(TrashPath());
	if (trash.InitCheck() != B_OK)
		return;

	std::vector<uint8> wanted;
	if (!ReadIcon(trash.CountEntries() > 0 ? "trash-full" : "trash", wanted))
		return;

	attr_info info;
	if (trash.GetAttrInfo(kIconAttribute, &info) == B_OK
		&& info.size == static_cast<off_t>(wanted.size())) {
		std::vector<uint8> current(info.size);
		if (trash.ReadAttr(kIconAttribute, B_VECTOR_ICON_TYPE, 0, &current[0], info.size)
				== info.size
			&& current == wanted) {
			return;
		}
	}
	SetPlaceIcon(TrashPath(), "trash.vicn", wanted);
}


void
RestoreSystemIcons()
{
	RestorePlaceIcon("/boot", "disk.vicn");
	RestorePlaceIcon(TrashPath(), "trash.vicn");
}


}	// namespace Nocturne
