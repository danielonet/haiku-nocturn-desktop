/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "FilesApp.h"

#include <Entry.h>
#include <FindDirectory.h>
#include <Path.h>

#include "FilesWindow.h"
#include "RecentList.h"


static const char* const kSignature = "application/x-vnd.Nocturne-Files";


FilesApp::FilesApp()
	:
	BApplication(kSignature),
	fShown(false)
{
}


void
FilesApp::ReadyToRun()
{
	Nocturne::Log::Info("ready");
	if (fShown)
		return;
	BPath home;
	find_directory(B_USER_DIRECTORY, &home);
	(new FilesWindow(home.Path()))->Show();
	fShown = true;
}


void
FilesApp::_ShowPath(const char* path)
{
	(new FilesWindow(path))->Show();
	fShown = true;
}


void
FilesApp::_Show(const entry_ref& ref)
{
	BEntry entry(&ref, true);
	BPath path;
	if (entry.GetPath(&path) != B_OK)
		return;
	if (entry.IsDirectory()) {
		RecentList::Add(path.Path());
		_ShowPath(path.Path());
		return;
	}
	// a file: show the folder it is in, with the file selected
	BPath parent;
	if (path.GetParent(&parent) != B_OK)
		return;
	(new FilesWindow(parent.Path(), path.Leaf()))->Show();
	fShown = true;
}


void
FilesApp::RefsReceived(BMessage* message)
{
	entry_ref ref;
	for (int32 i = 0; message->FindRef("refs", i, &ref) == B_OK; i++)
		_Show(ref);
}


void
FilesApp::ArgvReceived(int32 argc, char** argv)
{
	for (int32 i = 1; i < argc; i++) {
		entry_ref ref;
		if (get_ref_for_path(argv[i], &ref) == B_OK)
			_Show(ref);
	}
}
