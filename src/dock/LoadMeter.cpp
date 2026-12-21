/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "LoadMeter.h"

#include <algorithm>

#include <OS.h>
#include <SupportDefs.h>


LoadMeter::LoadMeter()
	:
	fLastTime(0),
	fLastActive(0),
	fCpuPercent(0),
	fMemoryPercent(0),
	fUsedBytes(0),
	fTotalBytes(0)
{
}


void
LoadMeter::Sample()
{
	system_info system;
	if (get_system_info(&system) != B_OK)
		return;
	cpu_info cpus[64];
	uint32 count = std::min<uint32>(system.cpu_count, 64);
	if (get_cpu_info(0, count, cpus) != B_OK || count == 0)
		return;
	bigtime_t active = 0;
	for (uint32 i = 0; i < count; i++)
		active += cpus[i].active_time;
	bigtime_t now = system_time();
	if (fLastTime > 0 && now > fLastTime) {
		float used = static_cast<float>(active - fLastActive) / ((now - fLastTime) * count);
		fCpuPercent = std::max<int32>(0, std::min<int32>(100, used * 100 + 0.5f));
	}
	fLastTime = now;
	fLastActive = active;
	fUsedBytes = static_cast<uint64>(system.used_pages) * B_PAGE_SIZE;
	fTotalBytes = static_cast<uint64>(system.max_pages) * B_PAGE_SIZE;
	fMemoryPercent = fTotalBytes == 0 ? 0 : static_cast<int32>(fUsedBytes * 100 / fTotalBytes);
}


int32
LoadMeter::CpuPercent() const
{
	return fCpuPercent;
}


int32
LoadMeter::MemoryPercent() const
{
	return fMemoryPercent;
}


uint64
LoadMeter::UsedBytes() const
{
	return fUsedBytes;
}


uint64
LoadMeter::TotalBytes() const
{
	return fTotalBytes;
}
