/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "IconBackup.h"


namespace Nocturne {


static const char* const kNoneSuffix = "\nnone";
static const int32 kNoneSuffixLength = 5;


BString
BackupKey(const char* path, const char* attribute, bool none)
{
	BString key(path);
	key << "\n" << attribute;
	if (none)
		key << kNoneSuffix;
	return key;
}


bool
ParseBackupKey(const char* text, BString* path, BString* attribute, bool* none)
{
	BString key(text);
	*none = key.IFindLast(kNoneSuffix) == key.Length() - kNoneSuffixLength;
	if (*none)
		key.Truncate(key.Length() - kNoneSuffixLength);
	// the path may hold a newline, the name of the attribute does not
	int32 split = key.FindLast('\n');
	if (split < 0)
		return false;
	key.CopyInto(*path, 0, split);
	key.CopyInto(*attribute, split + 1, key.Length() - split - 1);
	return true;
}


}	// namespace Nocturne
