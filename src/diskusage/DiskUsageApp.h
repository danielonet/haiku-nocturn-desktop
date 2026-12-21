/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef DISK_USAGE_APP_H
#define DISK_USAGE_APP_H


#include <Application.h>

#include "NocturneLog.h"


class DiskUsageApp : public BApplication {
public:
	NOCTURNE_GUARDED_DISPATCH(BApplication, "DiskUsageApp")

	DiskUsageApp();
	virtual void ReadyToRun();
	virtual void AboutRequested();
};


#endif	// DISK_USAGE_APP_H
