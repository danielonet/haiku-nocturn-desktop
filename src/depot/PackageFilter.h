/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef PACKAGE_FILTER_H
#define PACKAGE_FILTER_H


#include <set>
#include <vector>

#include <String.h>
#include <SupportDefs.h>

#include "DepotPackage.h"


enum {
	kSectionFeatured,
	kSectionAll,
	kSectionInstalled
};


// The kind of a package: a name ending in _devel or _doc is development files, _debuginfo or
// _source is debug information, an application or a package with a category is an application,
// and the rest are libraries and tools.
int32 KindOf(const char* name, bool desktop, bool hasCategory);
const char* KindTitle(int32 kind);

static const int32 kAllKinds = (1 << kKindApplication) | (1 << kKindLibrary)
	| (1 << kKindDevelopment) | (1 << kKindDebug);


// What the window asks for: a section of the sidebar, a category (empty for all) and the words in
// the search box.
struct PackageQuery {
	PackageQuery()
		:
		section(kSectionFeatured),
		kinds(1 << kKindApplication),
		nativeOnly(false)
	{
	}

	BString		text;
	BString		category;
	int32		section;
	// the kinds to show, one bit for each, as the Show menu has them
	int32		kinds;
	// only the applications written for Haiku
	bool		nativeOnly;
};


// The indexes of the packages that match, in the order to show them: the kinds and the category
// narrow the list, then the search words (best match first) or else the section decide.
void FindPackages(const std::vector<DepotPackage>& packages, const PackageQuery& query,
	const std::set<BString>& installed, std::vector<int32>& found);

// The categories of the depot server, by code, in the order of the menu.
int32 CountCategories();
const char* CategoryCode(int32 index);
const char* CategoryTitle(const char* code);


#endif	// PACKAGE_FILTER_H
