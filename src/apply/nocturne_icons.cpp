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
//   nocturne_icons --restore     put the positions back that the first arrangement replaced
//   nocturne_icons --corner PATH place an item that is about to be moved into the Desktop folder
//                                in the bottom-left corner; every other icon stays

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <vector>

#include <Application.h>
#include <fs_attr.h>
#include <File.h>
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

#include "NocturneLog.h"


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


// The positions before Nocturne's first arrangement, kept so that "stock" can bring them back.
// The key of an entry is the path of the item, a newline and the name of the attribute.
static BString
BackupPath()
{
	BPath path;
	find_directory(B_USER_SETTINGS_DIRECTORY, &path);
	path.Append("Nocturne/icons-backup");
	return BString(path.Path());
}


static void
KeepOriginal(BMessage& backup, const char* path, const char* attribute)
{
	BString key(path);
	key << "\n" << attribute;
	BNode node(path);
	attr_info info;
	if (node.GetAttrInfo(attribute, &info) != B_OK) {
		backup.AddBool(BString(key) << "\nnone", true);
		return;
	}
	char buffer[kExtendedPoseInfoSize];
	if (info.size > static_cast<off_t>(sizeof(buffer)))
		return;
	if (node.ReadAttr(attribute, B_RAW_TYPE, 0, buffer, info.size) == info.size)
		backup.AddData(key.String(), B_RAW_TYPE, buffer, info.size);
}


static void
RestoreOriginals()
{
	BFile file(BackupPath().String(), B_READ_ONLY);
	BMessage backup;
	if (file.InitCheck() != B_OK || backup.Unflatten(&file) != B_OK) {
		printf("no saved icon positions\n");
		return;
	}
	char* name;
	type_code type;
	for (int32 i = 0; backup.GetInfo(B_ANY_TYPE, i, &name, &type) == B_OK; i++) {
		BString key(name);
		bool none = key.IFindLast("\nnone") == key.Length() - 5;
		if (none)
			key.Truncate(key.Length() - 5);
		int32 split = key.FindFirst('\n');
		if (split < 0)
			continue;
		BString path, attribute;
		key.CopyInto(path, 0, split);
		key.CopyInto(attribute, split + 1, key.Length() - split - 1);
		BNode node(path.String());
		if (node.InitCheck() != B_OK)
			continue;
		if (none) {
			node.RemoveAttr(attribute.String());
			continue;
		}
		const void* data;
		ssize_t size;
		if (backup.FindData(name, B_RAW_TYPE, &data, &size) == B_OK)
			node.WriteAttr(attribute.String(), B_RAW_TYPE, 0, data, size);
	}
	unlink(BackupPath().String());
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


// Writes the position on an item before it is moved into the Desktop folder: Tracker reads it
// when the item appears there, so Tracker does not have to be restarted.
static int
PlaceInCorner(const char* path)
{
	BPath desktop;
	find_directory(B_DESKTOP_DIRECTORY, &desktop);
	node_ref desktopRef;
	BNode node(path);
	if (node.InitCheck() != B_OK || BNode(desktop.Path()).GetNodeRef(&desktopRef) != B_OK)
		return 1;

	BRect screen = BScreen().Frame();
	// the dock is in the middle of the bottom edge, so the corner is free of it
	BPoint where(kMargin + (kColumnWidth - kIconWidth) / 2, screen.bottom - kMargin - kRowHeight);
	// Tracker's pose info: visible, then the folder the position is for, then the position
	char buffer[kPoseInfoSize];
	memset(buffer, 0, sizeof(buffer));
	memcpy(buffer + 8, &desktopRef.node, sizeof(ino_t));
	memcpy(buffer + 16, &where.x, sizeof(float));
	memcpy(buffer + 20, &where.y, sizeof(float));
	ssize_t written = node.WriteAttr("_trk/pinfo_le", B_RAW_TYPE, 0, buffer, sizeof(buffer));
	return written == kPoseInfoSize ? 0 : 1;
}


static int
Run(int argc, char** argv)
{
	BApplication application("application/x-vnd.Nocturne-Icons");
	if (argc > 2 && strcmp(argv[1], "--corner") == 0)
		return PlaceInCorner(argv[2]);

	bool restart = !(argc > 1 && strcmp(argv[1], "--no-restart") == 0);
	if (argc > 1 && strcmp(argv[1], "--restore") == 0) {
		// Tracker keeps the positions in memory and saves them when it quits
		StopTracker();
		RestoreOriginals();
		system("launch_roster start x-vnd.Be-TRAK");
		return 0;
	}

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

	// the first arrangement keeps what was there
	BMessage backup;
	bool keepBackup = !BEntry(BackupPath().String()).Exists();
	if (keepBackup) {
		for (size_t i = 0; i < items.size(); i++) {
			KeepOriginal(backup, items[i].path.String(), items[i].attribute);
			if (items[i].extendedAttribute != NULL)
				KeepOriginal(backup, items[i].path.String(), items[i].extendedAttribute);
		}
		BFile file(BackupPath().String(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
		if (file.InitCheck() == B_OK)
			backup.Flatten(&file);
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


int
main(int argc, char** argv)
{
	Nocturne::Log::Start("nocturne_icons");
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
