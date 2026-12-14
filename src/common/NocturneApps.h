/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_APPS_H
#define NOCTURNE_APPS_H


// The installed applications, sorted into named groups for the launcher's folders.
// Haiku has no application categories, so the groups come from a table of Haiku's own
// applications (by file name) and from the folder an application lives in.

#include <Bitmap.h>
#include <Entry.h>
#include <ObjectList.h>
#include <String.h>

namespace Nocturne {

enum {
	kAppGroupInternet,
	kAppGroupMedia,
	kAppGroupDocuments,
	kAppGroupWriting,
	kAppGroupTools,
	kAppGroupSystem,
	kAppGroupSoftware,
	kAppGroupSettings,
	kAppGroupGames,
	kAppGroupNocturne,
	kAppGroupOther,
	kAppGroupCount
};


struct AppEntry {
	BString name;
	BString signature;
	entry_ref ref;
	int32 group;
	// 32 by 32, or NULL when the application has no icon
	BBitmap* icon;
};


class AppCatalog {
public:
	AppCatalog(bool loadIcons = true);
	~AppCatalog();

	void Scan();

	int32 CountApps() const;
	const AppEntry* AppAt(int32 index) const;

	static const char* GroupName(int32 group);

private:
	void _ScanFolder(const char* path, int32 forcedGroup, int32 depth);
	void _AddApp(const entry_ref& ref, int32 forcedGroup);
	bool _HasSignature(const BString& signature) const;

private:
	BObjectList<AppEntry, true> fApps;
	bool fLoadIcons;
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
