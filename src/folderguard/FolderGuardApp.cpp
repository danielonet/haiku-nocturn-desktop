/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "FolderGuardApp.h"

#include <string.h>

#include <Entry.h>
#include <FindDirectory.h>
#include <Message.h>
#include <Messenger.h>
#include <Path.h>
#include <Roster.h>

#include "FolderGuardLogic.h"
#include "NocturneOpen.h"


static const char* const kSignature = "application/x-vnd.Nocturne-FolderGuard";
static const char* const kTrackerSignature = "application/x-vnd.Be-TRAK";
static const uint32 kMsgCheck = 'fgCh';
static const bigtime_t kInterval = 300000;
static const bigtime_t kTimeout = 300000;


FolderGuardApp::FolderGuardApp()
	:
	BApplication(kSignature),
	fRunner(NULL)
{
}


void
FolderGuardApp::ReadyToRun()
{
	Nocturne::Log::Info("ready");
	// without Files there is nothing to hand the folders to: Tracker is left alone
	entry_ref files;
	if (be_roster->FindApp(Nocturne::kFilesSignature, &files) != B_OK) {
		Nocturne::Log::Error("Nocturne Files is not installed");
		PostMessage(B_QUIT_REQUESTED);
		return;
	}
	BMessage check(kMsgCheck);
	fRunner = new BMessageRunner(this, &check, kInterval);
}


void
FolderGuardApp::MessageReceived(BMessage* message)
{
	if (message->what == kMsgCheck)
		_Check();
	else
		BApplication::MessageReceived(message);
}


void
FolderGuardApp::_Check()
{
	BMessenger tracker(kTrackerSignature);
	if (!tracker.IsValid())
		return;

	BMessage count(B_COUNT_PROPERTIES);
	count.AddSpecifier("Window");
	BMessage reply;
	int32 windows = 0;
	if (tracker.SendMessage(&count, &reply, kTimeout, kTimeout) != B_OK
		|| reply.FindInt32("result", &windows) != B_OK)
		return;

	// Tracker's window of the Desktop folder is the desktop, not a folder to move
	BPath desktop;
	find_directory(B_DESKTOP_DIRECTORY, &desktop);

	// from the last window down, because closing one renumbers the ones after it
	for (int32 i = windows - 1; i >= 0; i--) {
		BMessage get(B_GET_PROPERTY);
		get.AddSpecifier("Title");
		get.AddSpecifier("Window", i);
		BMessage answer;
		const char* title = NULL;
		if (tracker.SendMessage(&get, &answer, kTimeout, kTimeout) != B_OK
			|| answer.FindString("result", &title) != B_OK
			|| !IsFolderWindowTitle(title, desktop.Path()))
			continue;
		_Redirect(i, title);
	}
}


bool
FolderGuardApp::_Redirect(int32 index, const char* path)
{
	entry_ref ref;
	BEntry entry(path, true);
	if (entry.InitCheck() != B_OK || !entry.IsDirectory() || entry.GetRef(&ref) != B_OK)
		return false;

	// a running Files answers that it was already running, after it got the message
	BMessage refs(B_REFS_RECEIVED);
	refs.AddRef("refs", &ref);
	status_t status = be_roster->Launch(Nocturne::kFilesSignature, &refs);
	if (status != B_OK && status != B_ALREADY_RUNNING) {
		Nocturne::Log::Error("cannot show %s in Files: %s", path, strerror(status));
		return false;
	}

	BMessage quit(B_QUIT_REQUESTED);
	quit.AddSpecifier("Window", index);
	BMessenger(kTrackerSignature).SendMessage(&quit);
	Nocturne::Log::Info("%s moved from Tracker to Files", path);
	return true;
}
