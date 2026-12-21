/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef VITALS_FORMAT_H
#define VITALS_FORMAT_H


#include <OS.h>
#include <String.h>


BString FormatBytes(double bytes);
BString FormatPercent(float percent);
BString FormatDuration(bigtime_t time);


#endif	// VITALS_FORMAT_H
