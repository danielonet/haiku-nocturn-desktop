/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "ProcessRow.h"

#include <string.h>
#include <strings.h>


int32 gProcessSortColumn = kSortCpu;
bool gProcessSortDescending = true;


int
CompareProcessRows(const ProcessRow& first, const ProcessRow& second, int32 column,
	bool descending)
{
	int result = 0;
	switch (column) {
		case kSortName:
			result = strcasecmp(first.name.String(), second.name.String());
			break;
		case kSortId:
			result = first.team < second.team ? -1 : (first.team > second.team ? 1 : 0);
			break;
		case kSortCpu:
			result = first.cpu < second.cpu ? -1 : (first.cpu > second.cpu ? 1 : 0);
			break;
		case kSortMemory:
			result = first.memory < second.memory ? -1 : (first.memory > second.memory ? 1 : 0);
			break;
		case kSortThreads:
			result = first.threads - second.threads;
			break;
	}
	return descending ? -result : result;
}
