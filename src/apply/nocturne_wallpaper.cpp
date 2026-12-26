/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// nocturne_wallpaper: sets the desktop background the same way the Backgrounds
// preferences do, by writing Tracker's background attribute on the Desktop folder.
//   nocturne_wallpaper <image>   show the image, scaled to fill the screen
//   nocturne_wallpaper <image> <image> ...   one image for each desktop (workspace), in order
//   nocturne_wallpaper stock     back to Haiku's logo on blue

#include <stdio.h>
#include <string.h>
#include <vector>

#include <Application.h>
#include <Directory.h>
#include <FindDirectory.h>
#include <Message.h>
#include <Messenger.h>
#include <Node.h>
#include <Path.h>
#include <Point.h>
#include <String.h>

#include <be_apps/Tracker/Background.h>

#include "NocturneLog.h"
#include "WallpaperInfo.h"


static const char* kTrackerSignature = "application/x-vnd.Be-TRAK";


static int
Run(int argc, char** argv)
{
	if (argc < 2) {
		fprintf(stderr, "usage: nocturne_wallpaper <image>...|stock\n");
		return 1;
	}

	bool stock = strcmp(argv[1], "stock") == 0;
	for (int32 i = 1; i < argc && !stock; i++) {
		BEntry imageEntry(argv[i]);
		if (!imageEntry.Exists()) {
			fprintf(stderr, "nocturne_wallpaper: %s does not exist\n", argv[i]);
			return 1;
		}
	}

	// Backgrounds stores one entry per image: the image, the workspaces it covers (a bit mask),
	// its mode and its origin. With one image it covers all workspaces.
	std::vector<BString> images;
	for (int32 i = 1; i < argc && !stock; i++)
		images.push_back(argv[i]);
	BMessage info;
	Nocturne::MakeBackgroundInfo(&info, images, stock);

	BPath desktopPath;
	find_directory(B_DESKTOP_DIRECTORY, &desktopPath);
	BNode desktop(desktopPath.Path());
	if (desktop.InitCheck() != B_OK) {
		fprintf(stderr, "nocturne_wallpaper: cannot open the Desktop folder\n");
		return 1;
	}

	ssize_t size = info.FlattenedSize();
	char* buffer = new char[size];
	status_t status = info.Flatten(buffer, size);
	if (status == B_OK) {
		ssize_t written = desktop.WriteAttr(B_BACKGROUND_INFO, B_MESSAGE_TYPE, 0, buffer, size);
		if (written != size)
			status = B_ERROR;
	}
	delete[] buffer;
	if (status != B_OK) {
		fprintf(stderr, "nocturne_wallpaper: could not write the background attribute\n");
		return 1;
	}

	// ask Tracker to show the new background at once
	BApplication application("application/x-vnd.Nocturne-Wallpaper");
	BMessenger(kTrackerSignature).SendMessage(B_RESTORE_BACKGROUND_IMAGE);
	return 0;
}


int
main(int argc, char** argv)
{
	Nocturne::Log::Start("nocturne_wallpaper");
	BString arguments;
	for (int32 i = 1; i < argc; i++)
		arguments << " " << argv[i];
	Nocturne::Log::Info("run:%s", arguments.String());
	int result = 1;
	try {
		result = Run(argc, argv);
	} catch (...) {
		Nocturne::Log::Exception("main");
	}
	if (result != 0)
		Nocturne::Log::Error("failed with status %d", static_cast<int>(result));
	Nocturne::Log::Stop();
	return result;
}
