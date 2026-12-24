/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef RECENT_LIST_H
#define RECENT_LIST_H


#include <vector>

#include <String.h>


// The last files and folders that were opened in Nocturne Files, newest first, kept in the
// settings of Files so every window shows the same list.
class RecentList {
public:
	static	void				Load(std::vector<BString>& paths);
	static	void				Add(const char* path);
	static	void				Clear();
};


#endif	// RECENT_LIST_H
