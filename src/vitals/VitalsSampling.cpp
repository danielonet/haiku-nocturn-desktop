/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "VitalsSampling.h"

#include <algorithm>


float
CpuPercent(bigtime_t activeTime, bigtime_t elapsed)
{
	float percent = 100.0f * static_cast<float>(activeTime) / static_cast<float>(elapsed);
	return std::max(0.0f, std::min(100.0f, percent));
}


float
UsagePercent(double used, double total)
{
	return total > 0 ? 100.0f * used / total : 0;
}


float
ByteRate(uint64 now, uint64 before, bigtime_t elapsed)
{
	if (now < before)
		return 0;
	float seconds = static_cast<float>(elapsed) / 1000000.0f;
	return static_cast<float>(now - before) / seconds;
}


float
TeamCpuPercent(bigtime_t used, bigtime_t lastUsed, bigtime_t elapsed, bool first)
{
	if (first || lastUsed == 0)
		return 0;
	float percent = 100.0f * static_cast<float>(used - lastUsed) / static_cast<float>(elapsed);
	return std::max(0.0f, percent);
}


BString
TeamNameFromArguments(const char* arguments, team_id team)
{
	BString name(arguments);
	int32 space = name.FindFirst(' ');
	if (space > 0)
		name.Truncate(space);
	int32 slash = name.FindLast('/');
	if (slash >= 0)
		name.Remove(0, slash + 1);
	if (name.Length() == 0)
		name << "team " << team;
	return name;
}
