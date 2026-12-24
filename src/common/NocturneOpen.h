/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_OPEN_H
#define NOCTURNE_OPEN_H


// Opens what a person clicked in the launcher, the dock and the top bar. A folder opens in
// Nocturne Files, whatever program the system has set for folders; anything else opens the way
// the system opens it. Without Nocturne Files installed, a folder opens the system's way too.

#include <Entry.h>
#include <Message.h>
#include <Roster.h>
#include <SupportDefs.h>


namespace Nocturne {


static const char* const kFilesSignature = "application/x-vnd.Nocturne-Files";


inline status_t
OpenRef(const entry_ref& ref)
{
	BEntry entry(&ref, true);
	if (entry.IsDirectory()) {
		entry_ref folder;
		BMessage message(B_REFS_RECEIVED);
		if (entry.GetRef(&folder) == B_OK && message.AddRef("refs", &folder) == B_OK) {
			// a running Files gets the message and answers that it was already running
			status_t status = be_roster->Launch(kFilesSignature, &message);
			if (status == B_OK || status == B_ALREADY_RUNNING)
				return B_OK;
		}
	}
	return be_roster->Launch(&ref);
}


}	// namespace Nocturne


#endif	// NOCTURNE_OPEN_H
