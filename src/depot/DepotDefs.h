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

// The lists are fetched again after a day.
static const int32 kMaxAgeSeconds = 24 * 60 * 60;


#endif	// DEPOT_DEFS_H
