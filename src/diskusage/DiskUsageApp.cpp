/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "DiskUsageApp.h"

#include <Alert.h>

#include "DiskUsageWindow.h"


static const char* const kSignature = "application/x-vnd.Nocturne-DiskUsage";


DiskUsageApp::DiskUsageApp()
	:
	BApplication(kSignature)
{
}


void
DiskUsageApp::ReadyToRun()
{
	(new DiskUsageWindow())->Show();
}


void
DiskUsageApp::AboutRequested()
{
	BAlert* alert = new BAlert("About", "Disk Usage\n\nWhat takes up room on a disk.\n"
		"Part of Nocturne.", "OK");
	alert->Go(NULL);
}
