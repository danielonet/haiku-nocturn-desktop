/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef SEARCH_JOB_H
#define SEARCH_JOB_H


#include <Messenger.h>
#include <OS.h>
#include <ObjectList.h>
#include <Query.h>
#include <String.h>

#include "LauncherDefs.h"


struct SearchJob {
	BString text;
	int32 generation;
	int32* latestGeneration;
	BMessenger target;
	bool enabled[kGroupCount];
	bool actionsEnabled;
	BObjectList<Result, false> results;
	BQuery* queries[kGroupCount];

	SearchJob();
	~SearchJob();

	bool IsCancelled() const;
};

int32 SearchThread(void* data);


#endif	// SEARCH_JOB_H
