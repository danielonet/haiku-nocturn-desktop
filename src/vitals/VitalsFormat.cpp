/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "VitalsFormat.h"

#include <stdio.h>


BString
FormatPercent(float percent)
{
	char buffer[16];
	snprintf(buffer, sizeof(buffer), "%.0f %%", percent);
	return BString(buffer);
}


BString
FormatDuration(bigtime_t time)
{
	int64 minutes = time / 60000000;
	int64 hours = minutes / 60;
	int64 days = hours / 24;
	BString text;
	if (days > 0)
		text << days << " d ";
	if (hours > 0)
		text << (hours % 24) << " h ";
	text << (minutes % 60) << " min";
	return text;
}
