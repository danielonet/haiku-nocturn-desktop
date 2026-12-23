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
};


#endif	// DEPOT_LOADER_H
