/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// nocturne_icons: arranges the desktop icons in columns down the left side, below the top bar
// and clear of the dock. Tracker only lays icons out in rows, so this writes the icon positions
// the way Tracker does (the _trk/pinfo_le attribute of each item). Tracker keeps the positions in
// memory and saves them when it quits, so it is stopped while they are written and started again
// (its open folder windows close).
//   nocturne_icons               arrange and restart Tracker
//   nocturne_icons --no-restart  only write the positions (Tracker shows them after its next start)
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

#include <Application.h>
#include <Directory.h>
#include <Entry.h>
#include <FindDirectory.h>
#include <Message.h>
#include <Messenger.h>
#include <Node.h>
#include <Path.h>
#include <Point.h>
#include <Rect.h>
#include <Screen.h>
#include <String.h>
#include <VolumeRoster.h>


static const char* kTrackerSignature = "application/x-vnd.Be-TRAK";
static const char* kDockSignature = "application/x-vnd.Be-TSKB";

static const float kMargin = 16;
static const float kRowHeight = 76;
static const float kColumnWidth = 136;
static const float kIconWidth = 32;
static const float kTopBarBottom = 30;

// Tracker's pose info: the position is the last 8 bytes (two little endian floats)
static const ssize_t kPoseInfoSize = 24;
static const ssize_t kExtendedPoseInfoSize = 60;
static const ssize_t kExtendedLocationOffset = 32;

static void
SetPosition(BNode& node, const char* attribute, ssize_t size, ssize_t offset, BPoint where)
{
	char buffer[kExtendedPoseInfoSize];
	memset(buffer, 0, sizeof(buffer));
	ssize_t read = node.ReadAttr(attribute, B_RAW_TYPE, 0, buffer, size);
	if (read != size) {
		// no position stored yet: only the plain pose info can be made from scratch
		if (size != kPoseInfoSize)
			return;
		memset(buffer, 0, size);
	}
	memcpy(buffer + offset, &where.x, sizeof(float));
	memcpy(buffer + offset + sizeof(float), &where.y, sizeof(float));
	node.WriteAttr(attribute, B_RAW_TYPE, 0, buffer, size);
}


static BRect
DockFrame()
{
	BRect frame(0, 0, -1, -1);
	BMessage request(B_GET_PROPERTY);
	request.AddSpecifier("Frame");
	request.AddSpecifier("Window", "Nocturne Dock");
	BMessage reply;
	if (BMessenger(kDockSignature).SendMessage(&request, &reply) == B_OK)
		reply.FindRect("result", &frame);
	return frame;
}


static void
StopTracker()
{
	// Tracker is a launch_daemon service, so a plain quit would start it again at once
	system("launch_roster stop x-vnd.Be-TRAK");
	for (int32 i = 0; i < 50 && BMessenger(kTrackerSignature).IsValid(); i++)
		snooze(100000);
}


int
main(int argc, char** argv)
{
	BApplication application("application/x-vnd.Nocturne-Icons");
	bool restart = !(argc > 1 && strcmp(argv[1], "--no-restart") == 0);

	BRect screen = BScreen().Frame();
	BRect dock = DockFrame();
	if (restart)
		StopTracker();

	if (dock.IsValid())
		dock.InsetBy(-kMargin, -kMargin);

	BPath desktopPath;
	find_directory(B_DESKTOP_DIRECTORY, &desktopPath);
	BDirectory desktop(desktopPath.Path());

	// the boot volume and the Trash come first, then the items of the Desktop folder
	struct Item {
		BString path;
		const char* attribute;
		const char* extendedAttribute;
	};

	std::vector<Item> items;
	BPath bootPath("/boot");
	items.push_back({bootPath.Path(), "_trk/pinfo_le", "_trk/xtpinfo_le"});
	items.push_back({desktopPath.Path(), "_trk/t_pinfo_le", NULL});

	BEntry entry;
	std::vector<BString> names;
	while (desktop.GetNextEntry(&entry) == B_OK) {
		char name[B_FILE_NAME_LENGTH];
		entry.GetName(name);
		names.push_back(name);
	}
	// the names are sorted case insensitive, like Tracker's own order
	for (size_t i = 0; i < names.size(); i++)
		for (size_t j = i + 1; j < names.size(); j++)
			if (names[j].ICompare(names[i]) < 0)
				std::swap(names[i], names[j]);
	for (size_t i = 0; i < names.size(); i++) {
		BPath itemPath(desktopPath.Path(), names[i].String());
		items.push_back({itemPath.Path(), "_trk/pinfo_le", "_trk/xtpinfo_le"});
	}

	float x = kMargin;
	float y = kTopBarBottom + kMargin;
	int32 placed = 0;
	for (size_t i = 0; i < items.size(); i++) {
		// next free slot: down the column, then to the next column, never under the dock
		for (;;) {
			if (y + kRowHeight > screen.bottom - kMargin) {
				y = kTopBarBottom + kMargin;
				x += kColumnWidth;
			}
			BRect slot(x, y, x + kColumnWidth - 1, y + kRowHeight - 1);
			if (!dock.IsValid() || !dock.Intersects(slot))
				break;
			y += kRowHeight;
		}
		if (x + kColumnWidth > screen.right)
			break;

		BNode node(items[i].path.String());
		if (node.InitCheck() == B_OK) {
			// the icon is centered in the column
			BPoint where(x + (kColumnWidth - kIconWidth) / 2, y);
			SetPosition(node, items[i].attribute, kPoseInfoSize, kPoseInfoSize - 8, where);
			if (items[i].extendedAttribute != NULL) {
				SetPosition(node, items[i].extendedAttribute, kExtendedPoseInfoSize,
					kExtendedLocationOffset, where);
			}
			placed++;
		}
		y += kRowHeight;
	}

	if (restart)
		system("launch_roster start x-vnd.Be-TRAK");

	printf("arranged %d desktop icons\n", static_cast<int>(placed));
	return 0;
}
