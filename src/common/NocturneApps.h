/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_APPS_H
#define NOCTURNE_APPS_H


// The installed applications, sorted into named groups for the launcher's folders.
// Haiku has no application categories, so the groups come from a table of applications by file
// name, kept in a text file (data/Nocturne/app-groups, see src/common/app-groups), and from the
// folder an application lives in.

#include <map>
#include <string>
#include <vector>

#include <Bitmap.h>
#include <Entry.h>
#include <ObjectList.h>
#include <String.h>

namespace Nocturne {

struct AppEntry {
	BString name;
	BString signature;
	entry_ref ref;
	// index into the catalog's groups
	int32 group;
	// the group the application is in when the table does not say: by where it lives
	int32 fallbackGroup;
	// 32 by 32, or NULL when the application has no icon
	BBitmap* icon;
};


class AppCatalog {
public:
	AppCatalog(bool loadIcons = true);
	~AppCatalog();

	// Reads the group table, then the application folders.
	void Scan();

	int32 CountApps() const;
	const AppEntry* AppAt(int32 index) const;

	// The groups in the order of the table. Four of them have a job of their own, marked in the
	// table (@settings, @demos, @nocturne, @other), and are always there.
	int32 CountGroups() const;
	const char* GroupName(int32 group) const;

	// The glyph of the folder of a group: globe, speaker, camera, keyboard, wrench, disk, box,
	// gear, gamepad, leaf, toolbox, or folder for a group that has none of its own.
	const char* GroupIcon(int32 group) const;

	// The groups a person can shape. All of them are written to the user's copy of the table,
	// so they are there at the next start. The four groups with a job of their own can not be
	// deleted.
	bool IsRoleGroup(int32 group) const;
	// Makes a group at the end with a name that is not taken yet, and returns its index.
	int32 AddGroup(const char* name, const char* icon);
	// Puts a group at another place in the order; the indices of the groups between change.
	status_t MoveGroup(int32 group, int32 position);
	// An application goes to another group.
	status_t MoveApp(const AppEntry* app, int32 group);
	// A file, an application or a folder dropped on a group. An application that is in the
	// catalog moves there; anything else is added, is remembered in the user's settings, and
	// starts as a file does, with the program that handles it.
	status_t AddItem(const entry_ref& ref, int32 group);
	// A glyph (see GroupIcon()) or "none" for a folder without one.
	status_t SetGroupIcon(int32 group, const char* icon);
	// The group goes; its applications return to the group where they live.
	status_t RemoveGroup(int32 group);

	// Gives a group another name, in the user's copy of the table. The change shows in this
	// catalog at once. B_BAD_VALUE for a name that is empty, longer than 40 characters, starts
	// with a dot or has a slash or a bracket; B_NAME_IN_USE for a name that another group has,
	// whatever the case.
	status_t RenameGroup(int32 group, const char* name);

private:
	void _LoadTable();
	status_t _SaveName(const BString& oldName, const BString& newName);
	int32 _AddGroup(const char* name);
	void _Remap(const std::vector<int32>& newIndex);
	status_t _SaveTable();
	int32 _FindGroup(const char* name) const;
	void _ScanFolder(const char* path, int32 forcedGroup, int32 depth);
	void _AddApp(const entry_ref& ref, int32 forcedGroup);
	AppEntry* _AddExtra(const entry_ref& ref);
	void _LoadExtras();
	status_t _SaveExtra(const entry_ref& ref);
	bool _HasSignature(const BString& signature) const;

private:
	BObjectList<AppEntry, true> fApps;
	bool fLoadIcons;
	BObjectList<BString, true> fGroups;
	// the glyph named for each group in the table, empty when there is none
	BObjectList<BString, true> fIcons;
	// application file name to group index
	std::map<std::string, int32> fTable;
	// the groups that applications are put in by where they live: see the @ lines in the table
	int32 fRoles[4];
};


// The folders of shortcuts that mirror the catalog, in ~/config/settings/Nocturne/Applications.
// Each application is a symbolic link in the folder of its group. A manifest in the same
// folder lists what Nocturne made, so a scan never touches anything else and Remove() takes
// away exactly that.
class AppFolders {
public:
	// Makes the folders and links for the catalog, drops the links of applications that are
	// gone and respects what the user moved or deleted.
	static status_t Sync(const AppCatalog& catalog);

	// Deletes the links and the folders Nocturne made. Anything else in there stays; its path
	// is added to "left", one per line.
	static status_t Remove(BString* left);

	// Makes the folder of a group match the catalog, creating it when it is empty, and gives
	// its path. The shortcuts that Nocturne made move to the folder of the group their
	// application is in now.
	static status_t Prepare(const AppCatalog& catalog, int32 group, BString* path);

	// A group was renamed: the folder and the manifest follow.
	static status_t RenameFolder(const char* oldName, const char* newName);

	static status_t GetRoot(BString* path);
};

}	// namespace Nocturne


#endif	// NOCTURNE_APPS_H
