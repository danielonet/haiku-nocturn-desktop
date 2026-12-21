/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef PROCESS_ROW_H
#define PROCESS_ROW_H


#include <OS.h>
#include <String.h>


struct ProcessRow {
	team_id team;
	BString name;
	float cpu;
	int64 memory;
	int32 threads;
	bigtime_t lastTime;
	bool seen;
};


enum {
	kSortName,
	kSortId,
	kSortCpu,
	kSortMemory,
	kSortThreads
};

extern int32 gProcessSortColumn;
extern bool gProcessSortDescending;

// Orders two rows by a column; a negative number when "first" goes before "second"
int CompareProcessRows(const ProcessRow& first, const ProcessRow& second, int32 column,
	bool descending);


#endif	// PROCESS_ROW_H
