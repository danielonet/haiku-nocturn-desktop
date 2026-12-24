/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "FolderGuardLogic.h"
#include "NocturneTest.h"


int
main()
{
	NOCTURNE_CHECK(IsFolderWindowTitle("/boot/home/Downloads", "/boot/home/Desktop"));
	NOCTURNE_CHECK(IsFolderWindowTitle("/boot", "/boot/home/Desktop"));
	NOCTURNE_CHECK(!IsFolderWindowTitle("Tracker status", "/boot/home/Desktop"));
	NOCTURNE_CHECK(!IsFolderWindowTitle("Haiku", "/boot/home/Desktop"));
	NOCTURNE_CHECK(!IsFolderWindowTitle("", "/boot/home/Desktop"));
	NOCTURNE_CHECK(!IsFolderWindowTitle(NULL, "/boot/home/Desktop"));
	// the desktop window stays
	NOCTURNE_CHECK(!IsFolderWindowTitle("/boot/home/Desktop", "/boot/home/Desktop"));
	NOCTURNE_CHECK(IsFolderWindowTitle("/boot/home/Desktop/stuff", "/boot/home/Desktop"));
	return NocturneTestResult();
}
