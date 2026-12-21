/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef UPDATES_ICONS_H
#define UPDATES_ICONS_H


#include "NocturneUpdates.h"


class BBitmap;


// The icon of the installed application, or the package icon when the package has none.
BBitmap* LoadIcon(const Nocturne::UpdateItem& item);


#endif	// UPDATES_ICONS_H
