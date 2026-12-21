/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef LOAD_METER_H
#define LOAD_METER_H


#include <OS.h>
#include <SupportDefs.h>


class LoadMeter {
public:
	LoadMeter();
	void Sample();
	int32 CpuPercent() const;
	int32 MemoryPercent() const;
	uint64 UsedBytes() const;
	uint64 TotalBytes() const;

private:
	bigtime_t fLastTime;
	bigtime_t fLastActive;
	int32 fCpuPercent;
	int32 fMemoryPercent;
	uint64 fUsedBytes;
	uint64 fTotalBytes;
};


#endif	// LOAD_METER_H
