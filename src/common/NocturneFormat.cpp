/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NocturneFormat.h"

#include <stdio.h>


namespace Nocturne {


BString
FormatBytes(double bytes)
{
	static const char* const kUnits[] = {"B", "KiB", "MiB", "GiB", "TiB"};
	int32 unit = 0;
	while (bytes >= 1024 && unit < 4) {
		bytes /= 1024;
		unit++;
	}
	char buffer[32];
	snprintf(buffer, sizeof(buffer), unit == 0 ? "%.0f %s" : "%.1f %s", bytes, kUnits[unit]);
	return BString(buffer);
}


}	// namespace Nocturne
