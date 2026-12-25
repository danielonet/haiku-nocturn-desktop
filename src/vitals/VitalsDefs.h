/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef VITALS_DEFS_H
#define VITALS_DEFS_H


#include <GraphicsDefs.h>
#include <OS.h>
#include <SupportDefs.h>


static const int32 kHistoryLength = 60;
static const bigtime_t kInterval = 1000000;

static const uint32 kMsgTick = 'tick';
static const uint32 kMsgPage = 'page';
static const uint32 kMsgSearch = 'srch';
static const uint32 kMsgQuitTeam = 'qtem';
static const uint32 kMsgKillTeam = 'ktem';
static const uint32 kMsgSort = 'sort';
static const uint32 kMsgVolumeSelected = 'vsel';
static const uint32 kMsgAppsScanned = 'asca';
static const uint32 kMsgAppPicked = 'apck';
static const uint32 kMsgUninstallApp = 'uapp';
static const uint32 kMsgUninstallPlanned = 'upln';
static const uint32 kMsgUninstallConfirmed = 'ucon';
static const uint32 kMsgUninstallDone = 'udon';
static const uint32 kMsgCleanup = 'clup';
static const uint32 kMsgCleanupPlanned = 'cpln';
static const uint32 kMsgCleanupChosen = 'cchs';
static const uint32 kMsgCleanupDone = 'cdon';

static const rgb_color kProcessorColor = {53, 132, 228, 255};
static const rgb_color kMemoryColor = {200, 70, 150, 255};
static const rgb_color kNetworkColor = {38, 162, 150, 255};
static const rgb_color kSendColor = {120, 214, 200, 255};
static const rgb_color kDiskColor = {230, 140, 40, 255};


#endif	// VITALS_DEFS_H
