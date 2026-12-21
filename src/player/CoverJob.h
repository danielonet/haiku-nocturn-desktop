/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef COVER_JOB_H
#define COVER_JOB_H


#include <Messenger.h>
#include <String.h>
#include <SupportDefs.h>


struct CoverJob {
	BMessenger target;
	BString artist;
	BString album;
	BString title;
	BString folder;
	BString key;
	bool online;
	int32 token;
};


int32 CoverThread(void* data);


#endif	// COVER_JOB_H
