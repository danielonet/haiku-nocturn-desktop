/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef VITALS_SAMPLING_H
#define VITALS_SAMPLING_H


#include <OS.h>
#include <String.h>


// The arithmetic behind the numbers that Vitals shows. It reads nothing from the system, so it
// can be tested with known numbers.

// How much of the time a processor was busy: its active time since the last sample, over the
// time since then, from 0 to 100
float CpuPercent(bigtime_t activeTime, bigtime_t elapsed);

// "used" as a part of "total", from 0 to 100; 0 when there is no total
float UsagePercent(double used, double total);

// Bytes per second between two readings of a counter. A counter that went back (an interface
// that came up again) gives 0.
float ByteRate(uint64 now, uint64 before, bigtime_t elapsed);

// How much of one processor a team used since the last sample, in percent. 0 for the first
// sample and for a team that was not seen before.
float TeamCpuPercent(bigtime_t used, bigtime_t lastUsed, bigtime_t elapsed, bool first);

// The name of a team that has no application: the first word of its arguments without the
// folder, or "team N"
BString TeamNameFromArguments(const char* arguments, team_id team);


#endif	// VITALS_SAMPLING_H
