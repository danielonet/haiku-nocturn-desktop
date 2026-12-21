/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef PLAYER_DEFS_H
#define PLAYER_DEFS_H


#include <OS.h>
#include <SupportDefs.h>


static const uint32 kMsgScanned = 'pscn';
static const uint32 kMsgPlayRow = 'pply';
static const uint32 kMsgSearch = 'psrc';
static const uint32 kMsgToggle = 'ptgl';
static const uint32 kMsgPrevious = 'pprv';
static const uint32 kMsgNext = 'pnxt';
static const uint32 kMsgSeek = 'pskk';
static const uint32 kMsgVolume = 'pvol';
static const uint32 kMsgTick = 'ptck';
static const uint32 kMsgTrackEnded = 'pend';
static const uint32 kMsgTab = 'ptab';
static const uint32 kMsgClearFilter = 'pclf';
static const uint32 kMsgMeter = 'pmet';
static const uint32 kMsgCover = 'pcvr';
static const uint32 kMsgCoverOnline = 'pcon';
static const uint32 kMsgCoverRetry = 'pcrt';

static const bigtime_t kTickInterval = 250000;
static const bigtime_t kMeterInterval = 40000;
static const bigtime_t kRestartAfter = 3000000;

static const float kCoverSize = 206;

static const int32 kTabCount = 3;
static const float kTabWidth = 84;
static const char* const kTabNames[] = {"Songs", "Albums", "Artists"};

// The gauges: 0 VU is a signal of -14 dB (full scale is 0 dB), the scale runs from -20 to +3 VU
// over a sweep of 48 degrees to each side of the middle.
static const float kMeterReferenceDecibel = 14;
static const float kMeterLowest = -20;
static const float kMeterHighest = 3;
static const float kSweep = 0.84f;
static const int32 kArcSteps = 24;
static const int32 kTicks = 10;

enum ListTab {
	kTabSongs,
	kTabAlbums,
	kTabArtists
};

enum ButtonKind {
	kButtonPrevious,
	kButtonPlay,
	kButtonNext
};


#endif	// PLAYER_DEFS_H
