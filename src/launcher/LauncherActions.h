/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef LAUNCHER_ACTIONS_H
#define LAUNCHER_ACTIONS_H


#include <String.h>
#include <SupportDefs.h>


// Built-in actions.
struct Action {
	const char* title;
	const char* subtitle;
	const char* signature;
	const char* path;
};

extern const Action kActions[];
extern const int32 kActionCount;

// Whether the action shows for the typed text: the text is in its title or its subtitle, not
// minding the case.
bool ActionMatches(const Action& action, const char* text);


#endif	// LAUNCHER_ACTIONS_H
