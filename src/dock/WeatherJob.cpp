/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "WeatherJob.h"

#include <vector>

#include <Message.h>
#include <Messenger.h>
#include <String.h>
#include <SupportDefs.h>

#include "DockDefs.h"
#include "NocturneUpdates.h"


using namespace Nocturne;


// Runs the update check away from the window thread, because pkgman waits for the network.
int32
UpdateCheckThread(void* data)
{
	BMessenger* target = static_cast<BMessenger*>(data);
	std::vector<UpdateItem> items;
	BString error;
	status_t status = CheckForUpdates(items, error);
	if (status == B_OK)
		SaveUpdateState(static_cast<int32>(items.size()));
	BMessage done(kTopBarMsgUpdates);
	done.AddInt32("status", status);
	target->SendMessage(&done);
	delete target;
	return 0;
}


int32
WeatherThread(void* data)
{
	WeatherJob* job = static_cast<WeatherJob*>(data);
	BString error;
	bool changed = UpdateWeather(job->force, error);
	BMessage done(kTopBarMsgWeather);
	done.AddBool("changed", changed);
	done.AddString("error", error);
	job->target.SendMessage(&done);
	delete job;
	return 0;
}
