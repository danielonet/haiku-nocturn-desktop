/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_OWN_ICON_H
#define NOCTURNE_OWN_ICON_H


#include <SupportDefs.h>

class BBitmap;


namespace Nocturne {

// The icon of the running application, drawn at size by size pixels (it is a vector icon, so any
// size is sharp). The caller deletes the bitmap. NULL when the application has no icon.
BBitmap* OwnIcon(int32 size);

}	// namespace Nocturne


#endif	// NOCTURNE_OWN_ICON_H
