/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef UPDATES_DEFS_H
#define UPDATES_DEFS_H


#include <SupportDefs.h>

#include "NocturneUpdates.h"


class BBitmap;


static const uint32 kMsgCheck = 'upck';
static const uint32 kMsgChecked = 'upcd';
static const uint32 kMsgUpdateAll = 'upal';
static const uint32 kMsgUpdateOne = 'upon';
static const uint32 kMsgLine = 'upln';
static const uint32 kMsgInstallDone = 'upid';
static const uint32 kMsgFilter = 'upfl';
static const uint32 kMsgSearch = 'upsr';
static const uint32 kMsgSort = 'upso';
static const uint32 kMsgRestartOnly = 'uprn';
static const uint32 kMsgSelection = 'upsl';
static const uint32 kMsgUpdateSelected = 'upus';
static const uint32 kMsgPostpone = 'uppp';
static const uint32 kMsgRestartNow = 'uprs';

static const int32 kFilterAll = -1;

static const float kCardRadius = 8;
static const float kTileRadius = 6;
static const float kButtonRadius = 4;
static const float kMargin = 14;
static const float kHeaderHeight = 108;

static const float kGap = 10;
static const float kCardMinWidth = 300;
static const float kCardHeight = 150;

enum CardState {
	kCardIdle,
	kCardQueued,
	kCardDownloaded,
	kCardInstalled,
	kCardFailed
};

enum SortMode {
	kSortPriority,
	kSortName,
	kSortKind
};

enum WindowState {
	kStateChecking,
	kStateReady,
	kStateInstalling
};

struct Card {
	Nocturne::UpdateItem item;
	BBitmap* icon;
	int32 state;
	bool selected;
};


#endif	// UPDATES_DEFS_H
