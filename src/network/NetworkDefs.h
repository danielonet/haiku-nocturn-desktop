/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NETWORK_DEFS_H
#define NETWORK_DEFS_H


#include <GraphicsDefs.h>
#include <OS.h>
#include <SupportDefs.h>


static const bigtime_t kInterval = 2000000;
static const uint32 kMsgTick = 'tick';
static const uint32 kMsgPage = 'page';
static const uint32 kMsgApplyHosts = 'aphs';
static const uint32 kMsgConfigure = 'conf';
static const uint32 kMsgApplyNames = 'apnm';
static const uint32 kMsgToggleService = 'tgsv';
static const uint32 kMsgApplyInterface = 'apif';
static const uint32 kMsgModeChanged = 'mode';
static const uint32 kMsgPickInterface = 'pick';
static const uint32 kMsgWifiWindow = 'wfwn';
static const uint32 kMsgWifiShow = 'wfsh';
static const uint32 kMsgWifiClosed = 'wfcl';
static const uint32 kMsgWifiScan = 'wfsc';
static const uint32 kMsgWifiPick = 'wfpk';
static const uint32 kMsgWifiJoin = 'wfjn';
static const uint32 kMsgWifiLeave = 'wflv';

static const char* const kNetServerSignature = "application/x-vnd.haiku-net_server";
static const uint32 kMsgConfigureResolver = 'COrs';

static const rgb_color kUpColor = {70, 190, 120, 255};
static const rgb_color kDownColor = {200, 90, 80, 255};
static const rgb_color kIdleColor = {140, 140, 150, 255};


#endif	// NETWORK_DEFS_H
