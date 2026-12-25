/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef LAUNCHER_DEFS_H
#define LAUNCHER_DEFS_H


#include <Bitmap.h>
#include <Entry.h>
#include <String.h>
#include <SupportDefs.h>


enum {
	kMsgQueryChanged = 'qchg',
	kMsgQueryUpdate = 'qupd',
	kMsgStartSearch = 'qsrt',
	kMsgSearchDone = 'qdon',
	kMsgCatalogReady = 'ctlg',
	kWidth = 720,
	kRowHeight = 50,
	kHeaderHeight = 22,
	kInputHeight = 66,
	kChipsHeight = 50,
	kFooterHeight = 34,
	kMaxPerGroup = 5,
	kMaxScannedPerGroup = 200,
	kMinQueryLength = 2,
	// a search for two letters matches a lot of the disk: give people time to type the third
	kShortQueryDelay = 2000000,
	kQueryDelay = 100000,
	kFolderColumns = 4,
	kFolderMargin = 22,
	kFolderGap = 12,
	kFolderHeight = 138,
	kFolderWidth = 112,
	kFolderBodyHeight = 84,
	kFolderTabHeight = 10,
	kFolderTop = 8,
	kGlyphSize = 40,
	// the Nocturne icon of a folder: it fills the left of the folder, the application icons stay
	// in the column on the right
	kFolderIconSize = 56,
	// the catalog is scanned again when the launcher opens and the last scan is older than this
	kCatalogMaxAge = 60000000,
	kShowGraceTime = 400000
};


enum Group {
	kApps,
	kMail,
	kPeople,
	kFiles,
	kHandbook,
	kActionGroup,
	kGroupCount
};


extern const char* const kSignature;
extern const char* const kGroupTitles[kGroupCount];
extern const char* const kGroupKeys[kGroupCount];

struct Result {
	Group group;
	BString title;
	BString subtitle;
	entry_ref ref;
	int32 action; // >= 0: built-in action
	BBitmap* icon;
};


#endif	// LAUNCHER_DEFS_H
