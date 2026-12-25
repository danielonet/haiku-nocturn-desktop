/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef DEPOT_LOADER_H
#define DEPOT_LOADER_H


#include <Messenger.h>


// Gets the depot server's lists (from the cache when they are fresh) in a thread of its own and
// sends the result to target as kMsgLoaded, with the status of each step as kMsgLoadStatus.
class DepotLoader {
public:
	static	void				Start(const BMessenger& target, bool force);

	// Runs "pkgman refresh" in a thread, then sends target kMsgRepositoriesRefreshed with a
	// "result" that is B_OK when it worked.
	static	void				RefreshRepositories(const BMessenger& target);

	// Runs "pkgman install -y" (or "pkgman uninstall -y" when remove is true) for the package in a
	// thread, then sends target kMsgInstallDone with the "package", "remove", a "result" that is
	// B_OK when it worked and the last "output" of pkgman. Each finished line pkgman prints goes
	// to target as kMsgInstallLine ("line") while it runs, and the files of the package as
	// kMsgInstallFiles (a "file" for each): before a removal, after an install that worked.
	static	void				ChangePackage(const BMessenger& target, const char* name,
									bool remove);
};


#endif	// DEPOT_LOADER_H
