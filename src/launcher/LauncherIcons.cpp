/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "LauncherIcons.h"

#include <string.h>

#include <Bitmap.h>
#include <Entry.h>
#include <Mime.h>
#include <NodeInfo.h>
#include <Path.h>
#include <Roster.h>
#include <Volume.h>
#include <VolumeRoster.h>

#include "NocturneSystemIcons.h"


BBitmap*
IconFor(const entry_ref& ref, icon_size size)
{
	BBitmap* systemIcon = Nocturne::SystemIconFor(ref, size);
	if (systemIcon != NULL)
		return systemIcon;

	BBitmap* icon = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGBA32);
	if (BNodeInfo::GetTrackerIcon(&ref, icon, size) != B_OK) {
		delete icon;
		return NULL;
	}
	return icon;
}


BBitmap*
IconForAction(const Action& action)
{
	entry_ref ref;
	if (action.signature != NULL) {
		if (be_roster->FindApp(action.signature, &ref) != B_OK)
			return NULL;
		return IconFor(ref);
	}
	if (strcmp(action.path, "restart") == 0 || strcmp(action.path, "shutdown") == 0) {
		// these have no file of their own: use the boot volume's icon
		BVolume boot;
		BVolumeRoster().GetBootVolume(&boot);
		BBitmap* icon = new BBitmap(BRect(0, 0, B_LARGE_ICON - 1, B_LARGE_ICON - 1), B_RGBA32);
		if (boot.GetIcon(icon, B_LARGE_ICON) != B_OK) {
			delete icon;
			return NULL;
		}
		return icon;
	}
	if (get_ref_for_path(action.path, &ref) != B_OK)
		return NULL;
	return IconFor(ref);
}
