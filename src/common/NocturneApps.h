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
	AppCatalog();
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
};

}	// namespace Nocturne


#endif	// NOCTURNE_APPS_H
