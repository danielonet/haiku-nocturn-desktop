/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef LAUNCHER_SEARCH_H
#define LAUNCHER_SEARCH_H


#include <String.h>

#include "LauncherDefs.h"


// Quotes and backslashes in the typed text, escaped for a query predicate.
BString EscapeQuery(const char* text);

// The query predicate for one group of results, with the escaped text in it. Empty for the
// groups that are not queries.
BString GroupPredicate(Group group, const char* escaped);

// Results that are not shown: the trash, and the raw contents of packages. packagefs shows each
// packaged file twice, at its place in /boot/system and again under /boot/system/packages.
bool IsHiddenResultPath(const char* path);

// The second line of a person: "People file", and the email address if there is one.
BString PeopleSubtitle(const BString& email);


#endif	// LAUNCHER_SEARCH_H
