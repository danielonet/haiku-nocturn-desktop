/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef FILES_DEFS_H
#define FILES_DEFS_H


#include <SupportDefs.h>


// Messages inside Nocturne Files.
const uint32 kMsgGoTo = 'fGoT';				// "path": show this folder
const uint32 kMsgBack = 'fBck';
const uint32 kMsgForward = 'fFwd';
const uint32 kMsgUp = 'fUp_';
const uint32 kMsgHome = 'fHom';
const uint32 kMsgRefresh = 'fRef';
const uint32 kMsgReload = 'fRld';			// a folder changed: read it again, soon
const uint32 kMsgModeIcon = 'fMIc';
const uint32 kMsgModeList = 'fMLi';
const uint32 kMsgSortName = 'fSNm';
const uint32 kMsgSortSize = 'fSSz';
const uint32 kMsgSortModified = 'fSMo';
const uint32 kMsgSortType = 'fSTy';
const uint32 kMsgShowHidden = 'fHid';
const uint32 kMsgFilter = 'fFil';			// the search field changed
const uint32 kMsgSelectionChanged = 'fSel';
const uint32 kMsgOpenSelection = 'fOpn';
const uint32 kMsgOpenItem = 'fOpI';			// "refs": the items to open
const uint32 kMsgOpenInTracker = 'fOTr';
const uint32 kMsgTrash = 'fTrs';
const uint32 kMsgRename = 'fRen';
const uint32 kMsgRenameTo = 'fRnT';			// "name": the answer of the name dialog
const uint32 kMsgNewFolder = 'fNFo';
const uint32 kMsgNewFolderNamed = 'fNFN';	// "name"
const uint32 kMsgNewWindow = 'fNWi';
const uint32 kMsgSelectAll = 'fSAl';
const uint32 kMsgAddBookmark = 'fAdB';
const uint32 kMsgRemoveBookmark = 'fRmB';
const uint32 kMsgClearRecent = 'fClR';
const uint32 kMsgDropped = 'fDrp';			// "refs", "path": things dropped on a folder

// How many recent files and folders the side bar keeps.
const size_t kRecentCount = 20;

// Sizes, in pixels.
const float kPlacesWidth = 200;
const float kToolbarHeight = 44;
const float kStatusHeight = 26;
const float kIconSize = 48;
const float kSmallIconSize = 16;
const float kCellWidth = 116;
const float kCellHeight = 100;
const float kRowHeight = 26;
const float kHeaderHeight = 26;


#endif	// FILES_DEFS_H
