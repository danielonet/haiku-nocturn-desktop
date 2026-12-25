/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef OPTIONAL_APPS_H
#define OPTIONAL_APPS_H


#include <vector>

#include <String.h>
#include <SupportDefs.h>


// A program that Nocturne can install on request, with `nocturne_extras`.
struct OptionalApp {
	const char*	key;
	const char*	name;
	const char*	note;
};

static const int32 kOptionalAppCount = 3;
extern const OptionalApp kOptionalApps[kOptionalAppCount];

// True when the program is on this machine.
bool OptionalAppInstalled(const char* key);

// The shell command that installs the programs with these keys. A key that is not in the list
// is left out, so nothing but the names of the list reaches the shell. Empty without a program.
BString OptionalAppsCommand(const std::vector<BString>& keys);


#endif	// OPTIONAL_APPS_H
