/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef ICON_BACKUP_H
#define ICON_BACKUP_H


#include <String.h>


namespace Nocturne {


// The positions before Nocturne's first arrangement are kept in a message, so that "stock" can
// bring them back. The key of an entry is the path of the item, a newline and the name of the
// attribute; an item that had no such attribute has "\nnone" after that.
BString BackupKey(const char* path, const char* attribute, bool none);

// Takes a key apart again. False for a key that has no newline between a path and an attribute.
bool ParseBackupKey(const char* key, BString* path, BString* attribute, bool* none);


}	// namespace Nocturne


#endif	// ICON_BACKUP_H
