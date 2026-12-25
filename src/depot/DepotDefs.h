/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef DEPOT_DEFS_H
#define DEPOT_DEFS_H


#include <SupportDefs.h>


static const uint32 kMsgLoadStatus = 'dpst';
static const uint32 kMsgLoaded = 'dplo';
static const uint32 kMsgSection = 'dpsc';
static const uint32 kMsgSearch = 'dpse';
static const uint32 kMsgCategory = 'dpca';
static const uint32 kMsgSelect = 'dpsl';
static const uint32 kMsgRefresh = 'dprf';
static const uint32 kMsgRefreshRepositories = 'dprr';
static const uint32 kMsgRepositoriesRefreshed = 'dprd';
static const uint32 kMsgManageRepositories = 'dpmr';
static const uint32 kMsgCheckUpdates = 'dpcu';
static const uint32 kMsgShowKind = 'dpsk';
static const uint32 kMsgShowNative = 'dpsn';
static const uint32 kMsgFold = 'dpfo';
static const uint32 kMsgInstall = 'dpin';
static const uint32 kMsgUninstall = 'dpun';
static const uint32 kMsgUninstallConfirmed = 'dpuc';
static const uint32 kMsgInstallDone = 'dpid';
static const uint32 kMsgInstallLine = 'dpil';
static const uint32 kMsgInstallFiles = 'dpif';
static const uint32 kMsgDetails = 'dpde';
static const uint32 kMsgDetailsState = 'dpds';

// The lists are fetched again after a day.
static const int32 kMaxAgeSeconds = 24 * 60 * 60;


#endif	// DEPOT_DEFS_H
