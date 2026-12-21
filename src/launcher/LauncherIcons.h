/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef LAUNCHER_ICONS_H
#define LAUNCHER_ICONS_H


#include <Bitmap.h>
#include <Entry.h>
#include <Mime.h>

#include "LauncherActions.h"


// The icon of a file, from the Nocturne icon set or else from Tracker.
BBitmap* IconFor(const entry_ref& ref, icon_size size = B_LARGE_ICON);

// The icon of a built-in action, or NULL.
BBitmap* IconForAction(const Action& action);


#endif	// LAUNCHER_ICONS_H
