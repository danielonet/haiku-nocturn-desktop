/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NocturneOwnIcon.h"

#include <AppFileInfo.h>
#include <Application.h>
#include <Bitmap.h>
#include <File.h>
#include <Roster.h>


namespace Nocturne {

BBitmap*
OwnIcon(int32 size)
{
	app_info info;
	if (be_app == NULL || be_app->GetAppInfo(&info) != B_OK)
		return NULL;

	BFile file(&info.ref, B_READ_ONLY);
	BAppFileInfo appFileInfo(&file);
	if (file.InitCheck() != B_OK)
		return NULL;

	BBitmap* icon = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGBA32);
	if (appFileInfo.GetIcon(icon, static_cast<icon_size>(size)) != B_OK) {
		delete icon;
		return NULL;
	}
	return icon;
}

}	// namespace Nocturne
