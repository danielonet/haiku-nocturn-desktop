/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef INSTALL_JOB_H
#define INSTALL_JOB_H


#include <Messenger.h>
#include <String.h>
#include <SupportDefs.h>


// Runs pkgman without a terminal and reports what it prints to the window: each finished line
// as the status text and, when the line has a percentage, the progress. pkgman redraws its
// progress with carriage returns, so those end a line too.
struct InstallJob {
	BMessenger	target;
	BString		packages;
	// when it is not empty, this shell command runs instead of pkgman
	BString		command;
};

int32 InstallPackages(void* data);


#endif	// INSTALL_JOB_H
