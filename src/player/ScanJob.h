/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef SCAN_JOB_H
#define SCAN_JOB_H


#include <vector>

#include <Messenger.h>
#include <String.h>
#include <SupportDefs.h>


struct ScanJob {
	BMessenger target;
	std::vector<BString> folders;
};


int32 ScanThread(void* data);


#endif	// SCAN_JOB_H
