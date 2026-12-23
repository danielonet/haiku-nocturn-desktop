/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NocturneFileIcons.h"

#include <stdio.h>
#include <string.h>

#include <vector>

#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <FindDirectory.h>
#include <fs_attr.h>
#include <MimeType.h>
#include <Node.h>
#include <Path.h>
#include <String.h>
#include <TypeConstants.h>

#include "NocturneLog.h"
#include "NocturnePaths.h"
#include "NocturneSettings.h"


namespace Nocturne {

namespace {

const char* const kAppliedFile = "file-icons-applied";
const char* const kBackupFolder = "file-icons-backup";
const char* const kHandlerFile = "file-icons-handler";
const char* const kFolderType = "application/x-vnd.Be-directory";
const char* const kFilesSignature = "application/x-vnd.Nocturne-Files";


struct Entry {
	BString	type;
	BString	name;
};


// "text/x-source-code" as a name for a file: "text_x-source-code"
BString
FileNameFor(const BString& type)
{
	BString name(type);
	name.ReplaceAll('/', '_');
	return name;
}


BString
HvifName(const BString& base)
{
	BString name(base);
	name << ".hvif";
	return name;
}


bool
ReadBytes(const char* path, std::vector<uint8>& bytes)
{
	BFile file(path, B_READ_ONLY);
	off_t size = 0;
	if (file.InitCheck() != B_OK || file.GetSize(&size) != B_OK || size <= 0 || size > 65536)
		return false;
	bytes.resize(static_cast<size_t>(size));
	return file.Read(&bytes[0], bytes.size()) == static_cast<ssize_t>(bytes.size());
}


bool
WriteBytes(const char* path, const std::vector<uint8>& bytes)
{
	BFile file(path, B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	return file.InitCheck() == B_OK
		&& file.Write(&bytes[0], bytes.size()) == static_cast<ssize_t>(bytes.size());
}


bool
ReadTable(std::vector<Entry>& entries, BPath& folder)
{
	if (!FindNocturneFile("data/Nocturne/file-icons", folder))
		return false;
	BPath table(folder.Path(), "file-icons.tsv");
	FILE* file = fopen(table.Path(), "r");
	if (file == NULL)
		return false;
	char line[512];
	for (;;) {
		if (fgets(line, sizeof(line), file) == NULL)
			break;
		BString text(line);
		text.RemoveAll("\n");
		int32 tab = text.FindFirst('\t');
		if (tab <= 0)
			continue;
		Entry entry;
		text.CopyInto(entry.type, 0, tab);
		text.CopyInto(entry.name, tab + 1, text.Length() - tab - 1);
		entries.push_back(entry);
	}
	fclose(file);
	return true;
}


// The icon a person set for the type in their own database, if there is one.
bool
UserIcon(const BString& type, std::vector<uint8>& bytes)
{
	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK)
		return false;
	BString lower(type);
	lower.ToLower();
	path.Append("mime_db");
	path.Append(lower.String());
	BNode node(path.Path());
	attr_info info;
	if (node.InitCheck() != B_OK || node.GetAttrInfo("META:ICON", &info) != B_OK
		|| info.type != B_VECTOR_ICON_TYPE || info.size <= 0 || info.size > 65536)
		return false;
	bytes.resize(static_cast<size_t>(info.size));
	return node.ReadAttr("META:ICON", B_VECTOR_ICON_TYPE, 0, &bytes[0], bytes.size())
		== static_cast<ssize_t>(bytes.size());
}


bool
SetIcon(const BString& type, const std::vector<uint8>& bytes)
{
	BMimeType mime(type.String());
	if (mime.InitCheck() != B_OK)
		return false;
	if (!mime.IsInstalled() && mime.Install() != B_OK)
		return false;
	if (bytes.empty())
		return mime.SetIcon(static_cast<const uint8*>(NULL), 0) == B_OK;
	return mime.SetIcon(&bytes[0], bytes.size()) == B_OK;
}


void
ReadApplied(const BPath& settings, std::vector<BString>& types)
{
	BPath path(settings.Path(), kAppliedFile);
	FILE* file = fopen(path.Path(), "r");
	if (file == NULL)
		return;
	char line[512];
	for (;;) {
		if (fgets(line, sizeof(line), file) == NULL)
			break;
		BString type(line);
		type.RemoveAll("\n");
		if (type.Length() > 0)
			types.push_back(type);
	}
	fclose(file);
}

}	// namespace


int32
ApplyFileIcons()
{
	std::vector<Entry> entries;
	BPath folder;
	if (!ReadTable(entries, folder)) {
		Log::Error("no file icons in data/Nocturne/file-icons");
		return 0;
	}
	BPath settings;
	if (SettingsFolder(settings) != B_OK)
		return 0;
	settings.Append("Nocturne");
	BPath backup(settings.Path(), kBackupFolder);
	create_directory(backup.Path(), 0755);

	std::vector<BString> applied;
	ReadApplied(settings, applied);

	int32 changed = 0;
	for (size_t i = 0; i < entries.size(); i++) {
		BPath icon(folder.Path(), HvifName(entries[i].name).String());
		std::vector<uint8> bytes;
		if (!ReadBytes(icon.Path(), bytes)) {
			Log::Error("cannot read %s", icon.Path());
			continue;
		}

		bool known = false;
		for (size_t j = 0; j < applied.size(); j++) {
			if (applied[j] == entries[i].type)
				known = true;
		}
		if (!known) {
			// an icon the person chose is kept aside, to be put back
			std::vector<uint8> own;
			if (UserIcon(entries[i].type, own)) {
				BPath saved(backup.Path(), HvifName(FileNameFor(entries[i].type)).String());
				WriteBytes(saved.Path(), own);
			}
			applied.push_back(entries[i].type);
		}
		if (SetIcon(entries[i].type, bytes))
			changed++;
		else
			Log::Error("cannot set the icon of %s", entries[i].type.String());
	}

	BPath appliedPath(settings.Path(), kAppliedFile);
	FILE* file = fopen(appliedPath.Path(), "w");
	if (file != NULL) {
		for (size_t i = 0; i < applied.size(); i++)
			fprintf(file, "%s\n", applied[i].String());
		fclose(file);
	}

	// folders open in Nocturne Files, for every program that asks the system to open one
	BPath handlerPath(settings.Path(), kHandlerFile);
	BMimeType folderType(kFolderType);
	char current[B_MIME_TYPE_LENGTH];
	current[0] = '\0';
	folderType.GetPreferredApp(current);
	if (strcmp(current, kFilesSignature) != 0) {
		// what it was is kept, to be put back; "-" stands for no program
		FILE* handler = fopen(handlerPath.Path(), "w");
		if (handler != NULL) {
			fprintf(handler, "%s\n", current[0] != '\0' ? current : "-");
			fclose(handler);
		}
		folderType.SetPreferredApp(kFilesSignature);
	}
	Log::Info("the file icons are set for %d types", static_cast<int>(changed));
	return changed;
}


int32
RestoreFileIcons()
{
	BPath settings;
	if (SettingsFolder(settings) != B_OK)
		return 0;
	settings.Append("Nocturne");
	BPath backup(settings.Path(), kBackupFolder);

	std::vector<BString> applied;
	ReadApplied(settings, applied);

	int32 changed = 0;
	for (size_t i = 0; i < applied.size(); i++) {
		std::vector<uint8> own;
		BPath saved(backup.Path(), HvifName(FileNameFor(applied[i])).String());
		if (!ReadBytes(saved.Path(), own))
			own.clear();
		if (SetIcon(applied[i], own))
			changed++;
		BEntry(saved.Path()).Remove();
	}
	BEntry(BPath(settings.Path(), kAppliedFile).Path()).Remove();

	// folders open in the program they opened in before
	BPath handlerPath(settings.Path(), kHandlerFile);
	FILE* handler = fopen(handlerPath.Path(), "r");
	if (handler != NULL) {
		char previous[B_MIME_TYPE_LENGTH];
		previous[0] = '\0';
		if (fgets(previous, sizeof(previous), handler) != NULL) {
			BString signature(previous);
			signature.RemoveAll("\n");
			BMimeType folderType(kFolderType);
			folderType.SetPreferredApp(signature == "-" ? "" : signature.String());
		}
		fclose(handler);
		BEntry(handlerPath.Path()).Remove();
	}
	BEntry(backup.Path()).Remove();
	Log::Info("the file icons are back for %d types", static_cast<int>(changed));
	return changed;
}

}	// namespace Nocturne
