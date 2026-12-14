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

	// The groups in the order of the table. Settings, Games and Demos, Nocturne and Other are
	// always there.
	int32 CountGroups() const;
	const char* GroupName(int32 group) const;

private:
	void _LoadTable();
	int32 _AddGroup(const char* name);
	int32 _FindGroup(const char* name) const;
	void _ScanFolder(const char* path, int32 forcedGroup, int32 depth);
	void _AddApp(const entry_ref& ref, int32 forcedGroup);
	bool _HasSignature(const BString& signature) const;

private:
	BObjectList<AppEntry, true> fApps;
	bool fLoadIcons;
	BObjectList<BString, true> fGroups;
	// application file name to group index
	std::map<std::string, int32> fTable;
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

	static status_t GetRoot(BString* path);
};

}	// namespace Nocturne


#endif	// NOCTURNE_APPS_H
