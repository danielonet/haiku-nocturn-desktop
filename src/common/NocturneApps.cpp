/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NocturneApps.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <map>
#include <set>
#include <string>
#include <vector>

#include <AppFileInfo.h>
#include <Directory.h>
#include <File.h>
#include <FindDirectory.h>
#include <fs_attr.h>
#include <Node.h>
#include <NodeInfo.h>
#include <Path.h>
#include <SymLink.h>

#include "NocturneSettings.h"
#include "NocturneSystemIcons.h"

namespace Nocturne {

// groups that applications are put in by the folder they live in, not by the table
static const char* const kSettingsGroup = "Settings";
static const char* const kGamesGroup = "Games and Demos";
static const char* const kNocturneGroup = "Nocturne";
static const char* const kOtherGroup = "Other";

enum {
	kRoleSettings,
	kRoleDemos,
	kRoleNocturne,
	kRoleOther,
	kRoleCount
};

static const char* const kRoleMarks[kRoleCount] = {"@settings", "@demos", "@nocturne", "@other"};
static const char* const kRoleNames[kRoleCount]
	= {kSettingsGroup, kGamesGroup, kNocturneGroup, kOtherGroup};

// The glyph of a folder when the table gives none: what the table that comes with Nocturne
// uses for its folders, so a copy of an older table still gets them.
static const char* const kDefaultIcons[][2] = {
	{"Internet and Mail", "globe"},
	{"Sound and Video", "speaker"},
	{"Images and Documents", "camera"},
	{"Writing and Code", "keyboard"},
	{"Tools", "wrench"},
	{"Disks and System", "disk"},
	{"Software", "box"},
	{"Settings", "gear"},
	{"Games and Demos", "gamepad"},
	{"Nocturne", "leaf"},
	{"Other", "toolbox"}
};


static BBitmap*
LoadIcon(const entry_ref& ref)
{
	BBitmap* systemIcon = SystemIconFor(ref, B_LARGE_ICON);
	if (systemIcon != NULL)
		return systemIcon;

	BBitmap* icon = new BBitmap(BRect(0, 0, B_LARGE_ICON - 1, B_LARGE_ICON - 1), B_RGBA32);
	// packaged applications have no icon attribute, only the resource: read it first
	BFile file(&ref, B_READ_ONLY);
	BAppFileInfo appFileInfo(&file);
	if (file.InitCheck() == B_OK && appFileInfo.GetIcon(icon, B_LARGE_ICON) == B_OK)
		return icon;
	if (BNodeInfo::GetTrackerIcon(&ref, icon, B_LARGE_ICON) == B_OK)
		return icon;
	delete icon;
	return NULL;
}


static int
CompareApps(const AppEntry* first, const AppEntry* second)
{
	return first->name.ICompare(second->name);
}


AppCatalog::AppCatalog(bool loadIcons)
	:
	fApps(100),
	fLoadIcons(loadIcons),
	fGroups(16)
{
	for (int32 i = 0; i < kRoleCount; i++)
		fRoles[i] = -1;
}


AppCatalog::~AppCatalog()
{
	for (int32 i = 0; i < fApps.CountItems(); i++)
		delete fApps.ItemAt(i)->icon;
}


void
AppCatalog::Scan()
{
	for (int32 i = 0; i < fApps.CountItems(); i++)
		delete fApps.ItemAt(i)->icon;
	fApps.MakeEmpty();

	_LoadTable();
	_ScanFolder("/boot/system/apps", -1, 0);
	_ScanFolder("/boot/system/preferences", fRoles[kRoleSettings], 0);
	_ScanFolder("/boot/system/demos", fRoles[kRoleDemos], 0);

	BPath path;
	if (find_directory(B_USER_DIRECTORY, &path) == B_OK) {
		BPath apps(path.Path(), "config/apps");
		_ScanFolder(apps.Path(), -1, 0);
	}
	if (find_directory(B_USER_NONPACKAGED_DIRECTORY, &path) == B_OK) {
		BPath apps(path.Path(), "apps");
		_ScanFolder(apps.Path(), -1, 0);
	}
	if (find_directory(B_SYSTEM_NONPACKAGED_DIRECTORY, &path) == B_OK) {
		BPath apps(path.Path(), "apps");
		_ScanFolder(apps.Path(), -1, 0);
	}
	_LoadExtras();
	fApps.SortItems(CompareApps);
}


int32
AppCatalog::CountApps() const
{
	return fApps.CountItems();
}


const AppEntry*
AppCatalog::AppAt(int32 index) const
{
	return fApps.ItemAt(index);
}


int32
AppCatalog::CountGroups() const
{
	return fGroups.CountItems();
}


const char*
AppCatalog::GroupName(int32 group) const
{
	BString* name = fGroups.ItemAt(group);
	return name != NULL ? name->String() : "";
}


static void _TablePaths(BString paths[4]);


bool
AppCatalog::IsRoleGroup(int32 group) const
{
	for (int32 role = 0; role < kRoleCount; role++) {
		if (fRoles[role] == group)
			return true;
	}
	return false;
}


int32
AppCatalog::AddGroup(const char* name, const char* icon)
{
	BString unique(name);
	for (int32 number = 2; _FindGroup(unique.String()) >= 0; number++) {
		unique = name;
		unique << ' ' << number;
	}
	fGroups.AddItem(new BString(unique));
	fIcons.AddItem(new BString(icon));
	_SaveTable();
	return fGroups.CountItems() - 1;
}


// "newIndex" gives the new index of every group, or -1 for one that is gone.
void
AppCatalog::_Remap(const std::vector<int32>& newIndex)
{
	for (int32 role = 0; role < kRoleCount; role++)
		fRoles[role] = newIndex[fRoles[role]];
	for (std::map<std::string, int32>::iterator it = fTable.begin(); it != fTable.end();) {
		int32 mapped = newIndex[it->second];
		if (mapped < 0)
			fTable.erase(it++);
		else {
			it->second = mapped;
			++it;
		}
	}
	for (int32 i = 0; i < fApps.CountItems(); i++) {
		AppEntry* app = fApps.ItemAt(i);
		app->fallbackGroup = newIndex[app->fallbackGroup];
		int32 mapped = newIndex[app->group];
		app->group = mapped >= 0 ? mapped : app->fallbackGroup;
	}
}


status_t
AppCatalog::MoveGroup(int32 group, int32 position)
{
	int32 count = fGroups.CountItems();
	if (group < 0 || group >= count || position < 0 || position >= count)
		return B_BAD_VALUE;
	if (group == position)
		return B_OK;
	std::vector<int32> newIndex(count);
	for (int32 i = 0; i < count; i++) {
		if (i == group)
			newIndex[i] = position;
		else if (group < position && i > group && i <= position)
			newIndex[i] = i - 1;
		else if (group > position && i >= position && i < group)
			newIndex[i] = i + 1;
		else
			newIndex[i] = i;
	}
	fGroups.MoveItem(group, position);
	fIcons.MoveItem(group, position);
	_Remap(newIndex);
	return _SaveTable();
}


status_t
AppCatalog::MoveApp(const AppEntry* app, int32 group)
{
	if (group < 0 || group >= fGroups.CountItems())
		return B_BAD_VALUE;
	for (int32 i = 0; i < fApps.CountItems(); i++) {
		AppEntry* entry = fApps.ItemAt(i);
		if (entry != app)
			continue;
		entry->group = group;
		fTable[entry->ref.name] = group;
		return _SaveTable();
	}
	return B_ENTRY_NOT_FOUND;
}


// The things a person dropped on a folder that are not applications of the catalog: one path
// per line in ~/config/settings/Nocturne/app-extras.
static status_t
ExtrasPath(BString* path)
{
	BPath settings;
	if (SettingsFolder(settings) != B_OK)
		return B_ERROR;
	*path = settings.Path();
	*path << "/Nocturne/app-extras";
	return B_OK;
}


status_t
AppCatalog::AddItem(const entry_ref& ref, int32 group)
{
	if (group < 0 || group >= fGroups.CountItems())
		return B_BAD_VALUE;

	// a link stands for what it points to
	entry_ref real = ref;
	BEntry entry(&ref, true);
	if (entry.GetRef(&real) != B_OK || !entry.Exists())
		return B_ENTRY_NOT_FOUND;

	for (int32 i = 0; i < fApps.CountItems(); i++) {
		if (fApps.ItemAt(i)->ref == real)
			return MoveApp(fApps.ItemAt(i), group);
	}

	AppEntry* item = _AddExtra(real);
	if (item == NULL)
		return B_ERROR;
	item->group = group;
	fTable[item->name.String()] = group;
	fApps.SortItems(CompareApps);
	_SaveExtra(real);
	return _SaveTable();
}


AppEntry*
AppCatalog::_AddExtra(const entry_ref& ref)
{
	for (int32 i = 0; i < fApps.CountItems(); i++) {
		if (fApps.ItemAt(i)->ref == ref)
			return NULL;
	}
	BString signature;
	BFile file(&ref, B_READ_ONLY);
	BAppFileInfo appFileInfo(&file);
	char buffer[B_MIME_TYPE_LENGTH];
	if (file.InitCheck() == B_OK && appFileInfo.GetSignature(buffer) == B_OK)
		signature = buffer;

	int32 group = fRoles[kRoleOther];
	std::map<std::string, int32>::const_iterator known = fTable.find(ref.name);
	if (known != fTable.end())
		group = known->second;

	AppEntry* item = new AppEntry;
	item->name = ref.name;
	item->signature = signature;
	item->ref = ref;
	item->group = group;
	item->fallbackGroup = fRoles[kRoleOther];
	item->icon = fLoadIcons ? LoadIcon(ref) : NULL;
	fApps.AddItem(item);
	return item;
}


void
AppCatalog::_LoadExtras()
{
	BString path;
	if (ExtrasPath(&path) != B_OK)
		return;
	FILE* file = fopen(path.String(), "r");
	if (file == NULL)
		return;
	char line[B_PATH_NAME_LENGTH + 2];
	while (fgets(line, sizeof(line), file) != NULL) {
		size_t length = strlen(line);
		if (length > 0 && line[length - 1] == '\n')
			line[length - 1] = '\0';
		entry_ref ref;
		if (line[0] == '\0' || get_ref_for_path(line, &ref) != B_OK || !BEntry(&ref).Exists())
			continue;
		_AddExtra(ref);
	}
	fclose(file);
}


status_t
AppCatalog::_SaveExtra(const entry_ref& ref)
{
	BString path;
	if (ExtrasPath(&path) != B_OK)
		return B_ERROR;
	BPath target(&ref);
	if (target.InitCheck() != B_OK)
		return B_ERROR;

	// each path once
	FILE* file = fopen(path.String(), "r");
	if (file != NULL) {
		char line[B_PATH_NAME_LENGTH + 2];
		while (fgets(line, sizeof(line), file) != NULL) {
			size_t length = strlen(line);
			if (length > 0 && line[length - 1] == '\n')
				line[length - 1] = '\0';
			if (strcmp(line, target.Path()) == 0) {
				fclose(file);
				return B_OK;
			}
		}
		fclose(file);
	}
	file = fopen(path.String(), "a");
	if (file == NULL)
		return B_ERROR;
	fprintf(file, "%s\n", target.Path());
	fclose(file);
	return B_OK;
}


status_t
AppCatalog::SetGroupIcon(int32 group, const char* icon)
{
	BString* current = fIcons.ItemAt(group);
	if (current == NULL)
		return B_BAD_VALUE;
	*current = icon;
	return _SaveTable();
}


status_t
AppCatalog::RemoveGroup(int32 group)
{
	int32 count = fGroups.CountItems();
	if (group < 0 || group >= count || IsRoleGroup(group))
		return B_NOT_ALLOWED;
	std::vector<int32> newIndex(count);
	for (int32 i = 0; i < count; i++)
		newIndex[i] = i < group ? i : (i == group ? -1 : i - 1);
	delete fGroups.RemoveItemAt(group);
	delete fIcons.RemoveItemAt(group);
	_Remap(newIndex);
	return _SaveTable();
}


// Writes the groups, in their order, to the table in the user's settings folder: the text of
// the table in use is replaced, so comments in it are lost.
status_t
AppCatalog::_SaveTable()
{
	BString paths[4];
	_TablePaths(paths);
	if (paths[0].Length() == 0)
		return B_ERROR;

	BString text("# The folders of the Nocturne launcher, as the launcher saved them: see\n"
		"# data/Nocturne/app-groups for what the lines mean.\n\n");
	for (int32 group = 0; group < fGroups.CountItems(); group++) {
		text << '[' << *fGroups.ItemAt(group) << "]\n";
		if (fIcons.ItemAt(group)->Length() > 0)
			text << "@icon " << *fIcons.ItemAt(group) << '\n';
		for (int32 role = 0; role < kRoleCount; role++) {
			if (fRoles[role] == group)
				text << kRoleMarks[role] << '\n';
		}
		for (std::map<std::string, int32>::const_iterator it = fTable.begin();
			it != fTable.end(); ++it) {
			if (it->second == group)
				text << it->first.c_str() << '\n';
		}
		text << '\n';
	}

	BPath folder(paths[0].String());
	folder.GetParent(&folder);
	create_directory(folder.Path(), 0755);
	FILE* file = fopen(paths[0].String(), "w");
	if (file == NULL)
		return B_ERROR;
	fputs(text.String(), file);
	fclose(file);
	return B_OK;
}


// The glyph a folder shows: the @icon line of its group in the table, else the one that goes
// with its name, else a plain folder (the glyph of a folder the user made).
const char*
AppCatalog::GroupIcon(int32 group) const
{
	BString* icon = fIcons.ItemAt(group);
	if (icon != NULL && icon->Length() > 0)
		return icon->String();
	BString* name = fGroups.ItemAt(group);
	for (size_t i = 0; name != NULL && i < sizeof(kDefaultIcons) / sizeof(kDefaultIcons[0]); i++) {
		if (name->ICompare(kDefaultIcons[i][0]) == 0)
			return kDefaultIcons[i][1];
	}
	return "folder";
}


int32
AppCatalog::_FindGroup(const char* name) const
{
	for (int32 i = 0; i < fGroups.CountItems(); i++) {
		if (*fGroups.ItemAt(i) == name)
			return i;
	}
	return -1;
}


int32
AppCatalog::_AddGroup(const char* name)
{
	int32 index = _FindGroup(name);
	if (index >= 0)
		return index;
	fGroups.AddItem(new BString(name));
	fIcons.AddItem(new BString());
	return fGroups.CountItems() - 1;
}


// The table files, the one the user keeps first.
static void
_TablePaths(BString paths[4])
{
	BPath path;
	if (SettingsFolder(path) == B_OK)
		paths[0] << path.Path() << "/Nocturne/app-groups";
	if (find_directory(B_USER_NONPACKAGED_DATA_DIRECTORY, &path) == B_OK)
		paths[1] << path.Path() << "/Nocturne/app-groups";
	if (find_directory(B_SYSTEM_DATA_DIRECTORY, &path) == B_OK)
		paths[2] << path.Path() << "/Nocturne/app-groups";
	if (find_directory(B_USER_DATA_DIRECTORY, &path) == B_OK)
		paths[3] << path.Path() << "/Nocturne/app-groups";
}


// The table is a text file of [Group] lines, each followed by the file names of its applications.
// A file in the settings folder wins over the one that comes with Nocturne, so people can sort
// their own way.
void
AppCatalog::_LoadTable()
{
	fGroups.MakeEmpty();
	fIcons.MakeEmpty();
	fTable.clear();
	for (int32 i = 0; i < kRoleCount; i++)
		fRoles[i] = -1;

	BString paths[4];
	_TablePaths(paths);
	for (int32 i = 0; i < 4; i++) {
		FILE* file = paths[i].Length() > 0 ? fopen(paths[i].String(), "r") : NULL;
		if (file == NULL)
			continue;
		int32 group = -1;
		char line[512];
		while (fgets(line, sizeof(line), file) != NULL) {
			BString text(line);
			text.Trim();
			if (text.Length() == 0 || text.ByteAt(0) == '#')
				continue;
			if (text.ByteAt(0) == '[' && text.ByteAt(text.Length() - 1) == ']') {
				BString name;
				text.CopyInto(name, 1, text.Length() - 2);
				group = _AddGroup(name.String());
			} else if (group >= 0 && text.ByteAt(0) == '@') {
				if (text.FindFirst("@icon ") == 0) {
					BString key;
					text.CopyInto(key, 6, text.Length() - 6);
					key.Trim();
					*fIcons.ItemAt(group) = key;
				}
				for (int32 role = 0; role < kRoleCount; role++) {
					if (text == kRoleMarks[role])
						fRoles[role] = group;
				}
			} else if (group >= 0)
				fTable[text.String()] = group;
		}
		fclose(file);
		break;
	}

	// the groups with a job of their own exist even when the table does not mark them
	for (int32 role = 0; role < kRoleCount; role++) {
		if (fRoles[role] < 0)
			fRoles[role] = _AddGroup(kRoleNames[role]);
	}
}


status_t
AppCatalog::RenameGroup(int32 group, const char* name)
{
	BString* current = fGroups.ItemAt(group);
	if (current == NULL)
		return B_BAD_VALUE;
	BString newName(name);
	newName.Trim();
	if (newName.Length() == 0 || newName.CountChars() > 40 || newName.FindFirst('/') >= 0
		|| newName.FindFirst('[') >= 0 || newName.FindFirst(']') >= 0
		|| newName.ByteAt(0) == '.')
		return B_BAD_VALUE;
	for (int32 i = 0; i < fGroups.CountItems(); i++) {
		if (i != group && fGroups.ItemAt(i)->ICompare(newName) == 0)
			return B_NAME_IN_USE;
	}
	if (*current == newName)
		return B_OK;

	BString oldName(*current);
	status_t status = _SaveName(oldName, newName);
	if (status != B_OK)
		return status;
	*current = newName;
	return B_OK;
}


// Writes the table to the user's settings folder with the group renamed. The text of the table
// in use is kept as it is, comments and all; without a table one is written from the groups.
status_t
AppCatalog::_SaveName(const BString& oldName, const BString& newName)
{
	BString paths[4];
	_TablePaths(paths);

	BString text;
	for (int32 i = 0; i < 4 && text.Length() == 0; i++) {
		FILE* file = paths[i].Length() > 0 ? fopen(paths[i].String(), "r") : NULL;
		if (file == NULL)
			continue;
		char buffer[512];
		while (fgets(buffer, sizeof(buffer), file) != NULL)
			text << buffer;
		fclose(file);
	}
	if (text.Length() == 0) {
		for (int32 i = 0; i < fGroups.CountItems(); i++) {
			text << '[' << *fGroups.ItemAt(i) << "]\n";
			for (int32 role = 0; role < kRoleCount; role++) {
				if (fRoles[role] == i)
					text << kRoleMarks[role] << '\n';
			}
			text << '\n';
		}
	}

	BString header;
	header << '[' << oldName << ']';
	BString replacement;
	replacement << '[' << newName << ']';
	BString result;
	int32 position = 0;
	bool found = false;
	while (position < text.Length()) {
		int32 end = text.FindFirst('\n', position);
		if (end < 0)
			end = text.Length();
		BString line;
		text.CopyInto(line, position, end - position);
		BString trimmed(line);
		trimmed.Trim();
		if (trimmed == header) {
			result << replacement;
			found = true;
		} else
			result << line;
		result << '\n';
		position = end + 1;
	}
	if (!found)
		return B_ENTRY_NOT_FOUND;

	if (paths[0].Length() == 0)
		return B_ERROR;
	BPath folder(paths[0].String());
	folder.GetParent(&folder);
	create_directory(folder.Path(), 0755);
	FILE* file = fopen(paths[0].String(), "w");
	if (file == NULL)
		return B_ERROR;
	fputs(result.String(), file);
	fclose(file);
	return B_OK;
}


// Applications sit in a folder or one folder deeper (BePDF, Nocturne, a user's own app with
// its documentation next to it).
void
AppCatalog::_ScanFolder(const char* path, int32 forcedGroup, int32 depth)
{
	BDirectory directory(path);
	if (directory.InitCheck() != B_OK)
		return;

	BEntry entry;
	while (directory.GetNextEntry(&entry, false) == B_OK) {
		entry_ref ref;
		if (entry.GetRef(&ref) != B_OK || ref.name[0] == '.')
			continue;
		if (entry.IsDirectory()) {
			if (depth < 1) {
				BPath child;
				entry.GetPath(&child);
				_ScanFolder(child.Path(), forcedGroup, depth + 1);
			}
		} else if (entry.IsFile())
			_AddApp(ref, forcedGroup);
	}
}


void
AppCatalog::_AddApp(const entry_ref& ref, int32 forcedGroup)
{
	BFile file(&ref, B_READ_ONLY);
	BAppFileInfo appFileInfo(&file);
	char signature[B_MIME_TYPE_LENGTH];
	if (file.InitCheck() != B_OK || appFileInfo.GetSignature(signature) != B_OK)
		return;

	// the dock and the launcher are the shell around the folders, not something to start
	if (strcmp(ref.name, "NocturneDock") == 0 || strcmp(ref.name, "NocturneLauncher") == 0)
		return;
	if (_HasSignature(signature))
		return;

	int32 fallback = forcedGroup;
	if (fallback < 0) {
		fallback = strncmp(ref.name, "Nocturne", 8) == 0 ? fRoles[kRoleNocturne]
			: fRoles[kRoleOther];
	}
	// what the table says wins, so a person can move any application
	int32 group = fallback;
	std::map<std::string, int32>::const_iterator known = fTable.find(ref.name);
	if (known != fTable.end())
		group = known->second;

	AppEntry* app = new AppEntry;
	app->name = ref.name;
	app->signature = signature;
	app->ref = ref;
	app->group = group;
	app->fallbackGroup = fallback;
	app->icon = fLoadIcons ? LoadIcon(ref) : NULL;
	fApps.AddItem(app);
}


bool
AppCatalog::_HasSignature(const BString& signature) const
{
	for (int32 i = 0; i < fApps.CountItems(); i++) {
		if (fApps.ItemAt(i)->signature == signature)
			return true;
	}
	return false;
}


// ------------------------------------------------------------------ folders

static const char* const kManifestName = ".nocturne-groups";


struct FolderState {
	// folder names Nocturne made
	std::set<std::string> folders;
	// "folder/name" to target, for the links Nocturne made
	std::map<std::string, std::string> links;
	// targets the user deleted a shortcut for
	std::set<std::string> hidden;
};


static status_t
ReadManifest(const BString& root, FolderState& state)
{
	BString path(root);
	path << '/' << kManifestName;
	FILE* file = fopen(path.String(), "r");
	if (file == NULL)
		return B_ENTRY_NOT_FOUND;

	char line[4096];
	while (fgets(line, sizeof(line), file) != NULL) {
		size_t length = strlen(line);
		if (length > 0 && line[length - 1] == '\n')
			line[length - 1] = '\0';
		char* first = strchr(line, '\t');
		if (first == NULL)
			continue;
		*first++ = '\0';
		if (strcmp(line, "folder") == 0)
			state.folders.insert(first);
		else if (strcmp(line, "hidden") == 0)
			state.hidden.insert(first);
		else if (strcmp(line, "link") == 0) {
			char* second = strchr(first, '\t');
			if (second == NULL)
				continue;
			*second++ = '\0';
			state.links[first] = second;
		}
	}
	fclose(file);
	return B_OK;
}


static status_t
WriteManifest(const BString& root, const FolderState& state)
{
	BString path(root);
	path << '/' << kManifestName;
	FILE* file = fopen(path.String(), "w");
	if (file == NULL)
		return B_ERROR;

	fprintf(file,
		"# Made by Nocturne. Do not edit: Remove Nocturne deletes what is listed here.\n");
	for (std::set<std::string>::const_iterator it = state.folders.begin();
		it != state.folders.end(); ++it)
		fprintf(file, "folder\t%s\n", it->c_str());
	for (std::map<std::string, std::string>::const_iterator it = state.links.begin();
		it != state.links.end(); ++it)
		fprintf(file, "link\t%s\t%s\n", it->first.c_str(), it->second.c_str());
	for (std::set<std::string>::const_iterator it = state.hidden.begin();
		it != state.hidden.end(); ++it)
		fprintf(file, "hidden\t%s\n", it->c_str());
	fclose(file);
	return B_OK;
}


// Every symbolic link under the root, one folder deep: "folder/name" to its target.
static void
FindLinks(const BString& root, std::map<std::string, std::string>& found)
{
	BDirectory top(root.String());
	BEntry folderEntry;
	while (top.GetNextEntry(&folderEntry, false) == B_OK) {
		char folderName[B_FILE_NAME_LENGTH];
		if (!folderEntry.IsDirectory() || folderEntry.GetName(folderName) != B_OK)
			continue;
		BDirectory folder(&folderEntry);
		BEntry linkEntry;
		while (folder.GetNextEntry(&linkEntry, false) == B_OK) {
			char linkName[B_FILE_NAME_LENGTH];
			if (!linkEntry.IsSymLink() || linkEntry.GetName(linkName) != B_OK)
				continue;
			BSymLink link(&linkEntry);
			char target[B_PATH_NAME_LENGTH];
			if (link.ReadLink(target, sizeof(target)) < 0)
				continue;
			found[std::string(folderName) + "/" + linkName] = target;
		}
	}
}


status_t
AppFolders::GetRoot(BString* path)
{
	BPath settings;
	if (SettingsFolder(settings) != B_OK)
		return B_ERROR;
	*path = settings.Path();
	*path << "/Nocturne/Applications";
	return B_OK;
}


// Whether key is plainKey followed by a space and a number, the way Sync once numbered a link
// whose name was taken.
static bool
IsNumberedName(const std::string& key, const std::string& plainKey)
{
	if (key.length() <= plainKey.length() + 1
		|| key.compare(0, plainKey.length() + 1, plainKey + " ") != 0)
		return false;
	for (size_t i = plainKey.length() + 1; i < key.length(); i++) {
		if (key[i] < '0' || key[i] > '9')
			return false;
	}
	return true;
}


status_t
AppFolders::Sync(const AppCatalog& catalog)
{
	BString root;
	if (GetRoot(&root) != B_OK || create_directory(root.String(), 0755) != B_OK)
		return B_ERROR;

	FolderState state;
	ReadManifest(root, state);

	std::map<std::string, std::string> found;
	FindLinks(root, found);
	// where each target sits now, wherever the user put it
	std::map<std::string, std::string> placeOfTarget;
	for (std::map<std::string, std::string>::const_iterator it = found.begin(); it != found.end();
		++it)
		placeOfTarget[it->second] = it->first;

	std::set<std::string> wanted;
	for (int32 i = 0; i < catalog.CountApps(); i++) {
		BPath target(&catalog.AppAt(i)->ref);
		wanted.insert(target.Path());
	}

	// links that Nocturne made for applications that are gone, such as the ones to the old copy
	// in the home folder after the package took its place. They go first: while they are there
	// their names are taken, and the new link would be called "name 2".
	for (std::map<std::string, std::string>::iterator it = state.links.begin();
		it != state.links.end();) {
		if (wanted.count(it->second) > 0) {
			++it;
			continue;
		}
		BString linkPath(root);
		linkPath << '/' << it->first.c_str();
		struct stat linkStat;
		if (lstat(linkPath.String(), &linkStat) == 0 && S_ISLNK(linkStat.st_mode))
			unlink(linkPath.String());
		found.erase(it->first);
		std::map<std::string, std::string>::iterator place = placeOfTarget.find(it->second);
		if (place != placeOfTarget.end() && place->second == it->first)
			placeOfTarget.erase(place);
		state.links.erase(it++);
	}

	for (int32 i = 0; i < catalog.CountApps(); i++) {
		const AppEntry* app = catalog.AppAt(i);
		BPath target(&app->ref);
		std::string targetPath = target.Path();

		std::string folderName = catalog.GroupName(app->group);
		std::string plainKey = folderName + "/" + app->name.String();

		// a link that an earlier version numbered ("name 2"), because the name was taken by a
		// link that is gone now, gets its plain name back. The manifest may not know such a
		// link, so the number is what tells it apart from a link the user named.
		std::map<std::string, std::string>::iterator numbered = placeOfTarget.find(targetPath);
		if (numbered != placeOfTarget.end() && numbered->second != plainKey
			&& IsNumberedName(numbered->second, plainKey) && found.count(plainKey) == 0) {
			BString oldPath(root);
			oldPath << '/' << numbered->second.c_str();
			BString newPath(root);
			newPath << '/' << plainKey.c_str();
			if (rename(oldPath.String(), newPath.String()) == 0) {
				bool recorded = state.links.erase(numbered->second) > 0;
				found.erase(numbered->second);
				found[plainKey] = targetPath;
				if (recorded)
					state.links[plainKey] = targetPath;
				numbered->second = plainKey;
			}
		}

		if (placeOfTarget.count(targetPath) > 0 || state.hidden.count(targetPath) > 0)
			continue;

		// a link Nocturne made that is gone, with the application still here: the user
		// deleted it, so it does not come back
		bool deleted = false;
		for (std::map<std::string, std::string>::const_iterator it = state.links.begin();
			it != state.links.end(); ++it) {
			if (it->second == targetPath)
				deleted = true;
		}
		if (deleted) {
			state.hidden.insert(targetPath);
			continue;
		}

		BString folderPath(root);
		folderPath << '/' << folderName.c_str();
		struct stat folderStat;
		if (stat(folderPath.String(), &folderStat) != 0) {
			if (create_directory(folderPath.String(), 0755) != B_OK)
				continue;
			state.folders.insert(folderName);
		}
		std::string key = plainKey;
		for (int32 number = 2; found.count(key) > 0; number++) {
			BString numbered;
			numbered << folderName.c_str() << '/' << app->name << ' ' << number;
			key = numbered.String();
		}
		BString linkPath(root);
		linkPath << '/' << key.c_str();
		if (symlink(targetPath.c_str(), linkPath.String()) != 0)
			continue;
		found[key] = targetPath;
		state.links[key] = targetPath;
	}

	// the links the user moved: the manifest follows them
	for (std::map<std::string, std::string>::iterator it = state.links.begin();
		it != state.links.end();) {
		std::map<std::string, std::string>::const_iterator place = found.find(it->first);
		if (place != found.end() && place->second == it->second) {
			++it;
			continue;
		}
		std::map<std::string, std::string>::const_iterator moved
			= placeOfTarget.find(it->second);
		if (moved != placeOfTarget.end())
			state.links[moved->second] = it->second;
		state.links.erase(it++);
	}

	// folders Nocturne made that are empty now
	for (std::set<std::string>::iterator it = state.folders.begin(); it != state.folders.end();) {
		BString folderPath(root);
		folderPath << '/' << it->c_str();
		if (rmdir(folderPath.String()) == 0)
			state.folders.erase(it++);
		else
			++it;
	}

	return WriteManifest(root, state);
}


// Tracker keeps the view of a folder window in the "_trk/viewstate_le" attribute. A folder without
// it opens in the view set in Tracker's default template, often the list. This is Tracker's own
// layout for an untouched window (a marker, the view mode 'Ticn' for icons, two empty scroll
// positions, the sort order by name and the 32 pixel icon size), so the first window of a
// shortcut folder shows icons. Tracker rewrites the attribute when the window closes, and a view
// the user picked is kept.
static void
SetIconView(const char* path)
{
	static const uint8 kIconViewState[57] = {0x52, 0xf5, 0x5e, 0x6f, 0x0b, 0x00, 0x00, 0x00, 0x6e,
		0x63, 0x69, 0x54, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x52, 0xdd, 0xd3, 0xef, 0x52, 0x54, 0x53,
		0x43, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00, 0x20,
		0x00, 0x00, 0x00};
	static const char* const kViewStateAttribute = "_trk/viewstate_le";

	BNode node(path);
	attr_info info;
	if (node.InitCheck() != B_OK || node.GetAttrInfo(kViewStateAttribute, &info) == B_OK)
		return;
	node.WriteAttr(kViewStateAttribute, B_RAW_TYPE, 0, kIconViewState, sizeof(kIconViewState));
}


// The folder of a group, made to match the group: the shortcuts Nocturne made follow their
// applications to the group they are in now, and the folder exists even when it is empty.
status_t
AppFolders::Prepare(const AppCatalog& catalog, int32 group, BString* path)
{
	status_t status = Sync(catalog);
	if (status != B_OK)
		return status;

	BString root;
	if (GetRoot(&root) != B_OK)
		return B_ERROR;
	FolderState state;
	ReadManifest(root, state);

	std::vector<std::pair<std::string, std::string> > links(state.links.begin(),
		state.links.end());
	for (size_t link = 0; link < links.size(); link++) {
		const std::string& key = links[link].first;
		const std::string& target = links[link].second;

		size_t slash = key.find('/');
		const AppEntry* app = NULL;
		for (int32 i = 0; i < catalog.CountApps() && app == NULL; i++) {
			BPath appPath(&catalog.AppAt(i)->ref);
			if (target == appPath.Path())
				app = catalog.AppAt(i);
		}
		if (app == NULL || slash == std::string::npos
			|| key.compare(0, slash, catalog.GroupName(app->group)) == 0)
			continue;

		std::string folderName = catalog.GroupName(app->group);
		BString folderPath(root);
		folderPath << '/' << folderName.c_str();
		struct stat folderStat;
		if (stat(folderPath.String(), &folderStat) != 0) {
			if (create_directory(folderPath.String(), 0755) != B_OK)
				continue;
			state.folders.insert(folderName);
		}
		std::string newKey = folderName + "/" + app->name.String();
		for (int32 number = 2; state.links.count(newKey) > 0; number++) {
			BString numbered;
			numbered << folderName.c_str() << '/' << app->name << ' ' << number;
			newKey = numbered.String();
		}
		BString from(root);
		from << '/' << key.c_str();
		BString to(root);
		to << '/' << newKey.c_str();
		if (rename(from.String(), to.String()) != 0)
			continue;
		state.links.erase(key);
		state.links[newKey] = target;
	}

	BString folderPath(root);
	folderPath << '/' << catalog.GroupName(group);
	struct stat folderStat;
	if (stat(folderPath.String(), &folderStat) != 0) {
		if (create_directory(folderPath.String(), 0755) != B_OK)
			return B_ERROR;
		state.folders.insert(catalog.GroupName(group));
	}
	SetIconView(folderPath.String());
	*path = folderPath;
	return WriteManifest(root, state);
}


status_t
AppFolders::RenameFolder(const char* oldName, const char* newName)
{
	BString root;
	if (GetRoot(&root) != B_OK)
		return B_ERROR;

	BString oldPath(root);
	oldPath << '/' << oldName;
	BString newPath(root);
	newPath << '/' << newName;
	struct stat folderStat;
	// no folder yet, or one that is in the way: the next scan sorts it out
	if (stat(oldPath.String(), &folderStat) != 0 || stat(newPath.String(), &folderStat) == 0)
		return B_OK;
	if (rename(oldPath.String(), newPath.String()) != 0)
		return B_ERROR;

	FolderState state;
	if (ReadManifest(root, state) != B_OK)
		return B_OK;
	if (state.folders.erase(oldName) > 0)
		state.folders.insert(newName);
	std::string prefix = std::string(oldName) + "/";
	std::map<std::string, std::string> links;
	for (std::map<std::string, std::string>::const_iterator it = state.links.begin();
		it != state.links.end(); ++it) {
		if (it->first.compare(0, prefix.length(), prefix) == 0)
			links[std::string(newName) + "/" + it->first.substr(prefix.length())] = it->second;
		else
			links[it->first] = it->second;
	}
	state.links = links;
	return WriteManifest(root, state);
}


static void
RemoveLinksIn(const BString& folderPath, BString* left)
{
	BDirectory folder(folderPath.String());
	BEntry entry;
	std::vector<BString> links;
	while (folder.GetNextEntry(&entry, false) == B_OK) {
		BPath path;
		if (entry.GetPath(&path) != B_OK)
			continue;
		if (entry.IsSymLink())
			links.push_back(path.Path());
		else
			*left << path.Path() << '\n';
	}
	for (size_t i = 0; i < links.size(); i++)
		unlink(links[i].String());
}


status_t
AppFolders::Remove(BString* left)
{
	BString root;
	if (GetRoot(&root) != B_OK)
		return B_ERROR;
	struct stat rootStat;
	if (lstat(root.String(), &rootStat) != 0)
		return B_OK;

	FolderState state;
	bool known = ReadManifest(root, state) == B_OK;

	if (known) {
		for (std::map<std::string, std::string>::const_iterator it = state.links.begin();
			it != state.links.end(); ++it) {
			BString linkPath(root);
			linkPath << '/' << it->first.c_str();
			struct stat linkStat;
			// only ever a link: a regular file here is the user's
			if (lstat(linkPath.String(), &linkStat) == 0 && S_ISLNK(linkStat.st_mode))
				unlink(linkPath.String());
		}
		for (std::set<std::string>::const_iterator it = state.folders.begin();
			it != state.folders.end(); ++it) {
			BString folderPath(root);
			folderPath << '/' << it->c_str();
			if (rmdir(folderPath.String()) != 0 && left != NULL) {
				struct stat folderStat;
				if (stat(folderPath.String(), &folderStat) == 0)
					*left << folderPath << '\n';
			}
		}
		BString manifest(root);
		manifest << '/' << kManifestName;
		unlink(manifest.String());
	} else {
		// no manifest: take away only links, in the folders directly under the root
		BDirectory top(root.String());
		BEntry entry;
		std::vector<BString> folders;
		while (top.GetNextEntry(&entry, false) == B_OK) {
			BPath path;
			if (entry.IsDirectory() && entry.GetPath(&path) == B_OK)
				folders.push_back(path.Path());
		}
		for (size_t i = 0; i < folders.size(); i++) {
			RemoveLinksIn(folders[i], left);
			rmdir(folders[i].String());
		}
	}

	if (rmdir(root.String()) != 0 && left != NULL)
		*left << root << '\n';
	return B_OK;
}

}	// namespace Nocturne
