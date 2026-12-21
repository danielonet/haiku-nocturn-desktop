/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "CoverJob.h"

#include <Message.h>
#include <String.h>
#include <SupportDefs.h>

#include "NocturneCovers.h"
#include "PlayerDefs.h"


using namespace Nocturne;


int32
CoverThread(void* data)
{
	CoverJob* job = static_cast<CoverJob*>(data);
	BString path;
	status_t status = FindCover(job->artist.String(), job->album.String(),
		job->title.String(), job->folder.String(), job->online, path);
	BMessage reply(kMsgCover);
	reply.AddInt32("token", job->token);
	reply.AddString("key", job->key);
	reply.AddBool("online", job->online);
	if (status == B_OK)
		reply.AddString("path", path);
	job->target.SendMessage(&reply);
	delete job;
	return 0;
}
