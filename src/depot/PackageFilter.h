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


// What the window asks for: a section of the sidebar, a category (empty for all) and the words in
// the search box.
struct PackageQuery {
	PackageQuery()
		:
		section(kSectionFeatured)
	{
	}

	BString		text;
	BString		category;
	int32		section;
};


// Whether the section called All packages lists the package: an application or a package with a
// category. Libraries, tools and development files are found by searching.
bool IsBrowsable(const DepotPackage& package);

// The indexes of the packages that match, in the order to show them. With search words every
// package is looked at, best match first; without, the section decides.
void FindPackages(const std::vector<DepotPackage>& packages, const PackageQuery& query,
	const std::set<BString>& installed, std::vector<int32>& found);

// The categories of the depot server, by code, in the order of the menu.
int32 CountCategories();
const char* CategoryCode(int32 index);
const char* CategoryTitle(const char* code);


#endif	// PACKAGE_FILTER_H
