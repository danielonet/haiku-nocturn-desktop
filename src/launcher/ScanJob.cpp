/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "ScanJob.h"

#include <SupportDefs.h>

#include "LauncherDefs.h"
#include "NocturneApps.h"


int32
ScanThread(void* data)
{
	ScanJob* job = static_cast<ScanJob*>(data);
	Nocturne::AppCatalog* catalog = new Nocturne::AppCatalog();
	catalog->Scan();
	// the same applications as shortcuts in folders, for Tracker and the file panels
	if (job->makeFolders)
		Nocturne::AppFolders::Sync(*catalog);
	BMessage ready(kMsgCatalogReady);
	ready.AddPointer("catalog", catalog);
	if (job->target.SendMessage(&ready) != B_OK)
		delete catalog;
	delete job;
	return 0;
}
