/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef DEPOT_PACKAGE_H
#define DEPOT_PACKAGE_H


#include <String.h>
#include <SupportDefs.h>


// The kinds of package the Show menu tells apart.
enum {
	kKindApplication,
	kKindLibrary,
	kKindDevelopment,
	kKindDebug
};


// One package of the depot server's list, with what the window shows of it.
struct DepotPackage {
	DepotPackage()
		:
		rating(0),
		ratingCount(0),
		prominence(1000),
		kind(kKindLibrary),
		desktop(false),
		nativeDesktop(false),
		size(0),
		modified(0)
	{
	}

	BString		name;
	BString		title;
	BString		summary;
	BString		description;
	BString		version;
	// the code of the first category, or empty
	BString		category;
	// the title, name and summary in lower case without accents, to search in
	BString		searchText;
	float		rating;
	int32		ratingCount;
	// the server's order of importance: the lower, the earlier
	int32		prominence;
	// one of the kinds above, from the name and the flags
	int32		kind;
	bool		desktop;
	bool		nativeDesktop;
	int64		size;
	// when the version was last changed, in seconds since 1970
	int64		modified;
};


#endif	// DEPOT_PACKAGE_H
