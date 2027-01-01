/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "DockMenu.h"

#include <stdlib.h>

#include <Message.h>
#include <Roster.h>

#include "NocturneOpen.h"


void
HandleMenuResult(BMessage* m)
{
	if (m == NULL)
		return;
	switch (m->what) {
	case 'open': {
		entry_ref ref;
		if (m->FindRef("refs", &ref) == B_OK)
			Nocturne::OpenRef(ref);
		break;
	}
	case 'rest':
		system("shutdown -r &");
		break;
	case 'shut':
		system("shutdown &");
		break;
	case 'abou':
		be_roster->Launch("application/x-vnd.Haiku-About");
		break;
	case 'icns':
		// restarts Tracker, so open folder windows close
		system("nocturne_icons &");
		break;
	}
}
