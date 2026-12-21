/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "UpdatesJobs.h"

#include <stdio.h>
#include <vector>

#include <Message.h>
#include <String.h>

#include "UpdatesDefs.h"


using namespace Nocturne;


int32
CheckThread(void* data)
{
	CheckJob* job = static_cast<CheckJob*>(data);
	std::vector<UpdateItem>* items = new std::vector<UpdateItem>;
	BString error;
	status_t status = CheckForUpdates(*items, error);
	BMessage done(kMsgChecked);
	done.AddPointer("items", items);
	done.AddInt32("status", status);
	done.AddString("error", error);
	job->target.SendMessage(&done);
	delete job;
	return 0;
}


int32
InstallThread(void* data)
{
	InstallJob* job = static_cast<InstallJob*>(data);
	int32 result = -1;
	FILE* pipe = popen(job->command.String(), "r");
	if (pipe != NULL) {
		char buffer[1024];
		while (fgets(buffer, sizeof(buffer), pipe) != NULL) {
			BMessage line(kMsgLine);
			line.AddString("line", buffer);
			job->target.SendMessage(&line);
		}
		result = pclose(pipe);
	}
	BMessage done(kMsgInstallDone);
	done.AddInt32("result", result);
	job->target.SendMessage(&done);
	delete job;
	return 0;
}
