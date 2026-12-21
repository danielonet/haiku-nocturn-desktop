/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef UPDATES_JOBS_H
#define UPDATES_JOBS_H


#include <Messenger.h>
#include <String.h>


struct CheckJob {
	BMessenger target;
};


struct InstallJob {
	BMessenger target;
	BString command;
};


int32 CheckThread(void* data);
int32 InstallThread(void* data);


#endif	// UPDATES_JOBS_H
