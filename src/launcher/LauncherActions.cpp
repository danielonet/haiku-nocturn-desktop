/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "LauncherActions.h"

#include <String.h>


const Action kActions[] = {
	{"Open Nocturne Settings", "Palette, layout, launcher, screen saver",
		"application/x-vnd.Nocturne-Settings", NULL},
	{"Open Appearance", "Haiku preferences: fonts, colors, look and feel",
		"application/x-vnd.Haiku-Appearance", NULL},
	{"Open Shortcuts", "Haiku preferences: key bindings", "application/x-vnd.Haiku-Shortcuts",
		NULL},
	{"Open Terminal", "Command line", "application/x-vnd.Haiku-Terminal", NULL},
	{"Open the Home folder", "Nocturne Files", NULL, "/boot/home"},
	{"Restart", "Restart the computer", NULL, "restart"},
	{"Shut down", "Turn the computer off", NULL, "shutdown"},
};
const int32 kActionCount = sizeof(kActions) / sizeof(kActions[0]);


bool
ActionMatches(const Action& action, const char* text)
{
	BString title(action.title);
	if (title.IFindFirst(text) >= 0)
		return true;
	return BString(action.subtitle).IFindFirst(text) >= 0;
}
