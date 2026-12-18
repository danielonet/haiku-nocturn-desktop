/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_SYSTEM_ICONS_H
#define NOCTURNE_SYSTEM_ICONS_H


// The icons of Haiku's own programs and places, redrawn in the Nocturne style (Heritage Dark).
// The programs live in the read-only system package, so their files keep their icons: the dock
// and the launcher draw the Nocturne icon instead, by the signature of the program. The Trash
// and the boot disk are the places Tracker draws from an icon attribute that can be written,
// so those two get the new icon on the desktop too. RestoreSystemIcons() puts back what
// ApplySystemIcons() replaced.
// The icons are HVIF files in data/Nocturne/system-icons, see design/icons/system.

#include <Bitmap.h>
#include <Entry.h>

namespace Nocturne {

// A copy of the icon for the program at ref, square, of the given size, or NULL when the
// program is not one of Haiku's own. The caller owns the bitmap.
BBitmap* SystemIconFor(const entry_ref& ref, int32 size);

// A Nocturne icon by its file name in data/Nocturne/system-icons (for example "deskbar"), square, of
// the given size, or NULL when there is no such file. The caller owns the bitmap.
BBitmap* SystemIconNamed(const char* name, int32 size);

// Gives the boot disk and the Trash their Nocturne icons. The first time, the icon each had is
// kept, so RestoreSystemIcons() can put it back.
void ApplySystemIcons();

// Tracker draws its own Trash icon again whenever the Trash fills or empties: this writes
// ours back. Cheap when nothing changed.
void UpdateTrashIcon();

// Puts back the icons of the boot disk and the Trash that ApplySystemIcons() kept.
void RestoreSystemIcons();


}	// namespace Nocturne


#endif	// NOCTURNE_SYSTEM_ICONS_H
