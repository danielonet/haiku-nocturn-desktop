/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Checks the logic behind the programs of src/apply that needs neither the window server nor
// Tracker: the command lines, where the Desktop icons go, the bytes of Tracker's pose info, the
// keys of the saved icon positions and the Backgrounds message. `make test`, then ./ApplyTest.


#include <string.h>

#include <vector>

#include <Message.h>
#include <Point.h>
#include <String.h>

#include <be_apps/Tracker/Background.h>

#include "ApplyArguments.h"
#include "IconBackup.h"
#include "IconLayout.h"
#include "LookArguments.h"
#include "PoseInfo.h"
#include "WallpaperInfo.h"

#include "NocturneTest.h"

using namespace Nocturne;


static ApplyRequest
Apply(const char* first = NULL, const char* second = NULL, const char* third = NULL)
{
	const char* arguments[4] = {"nocturne_apply", first, second, third};
	int count = first == NULL ? 1 : second == NULL ? 2 : third == NULL ? 3 : 4;
	return ParseApplyArguments(count, arguments);
}


static LookRequest
Look(const char* first = NULL, const char* second = NULL)
{
	const char* arguments[3] = {"nocturne_look", first, second};
	int count = first == NULL ? 1 : second == NULL ? 2 : 3;
	return ParseLookArguments(count, arguments);
}


static void
TestApplyArguments()
{
	NOCTURNE_CHECK(Apply().action == kApplySaved);
	NOCTURNE_CHECK(Apply("stock").action == kApplyStock);
	NOCTURNE_CHECK(Apply("saver").action == kApplySaver);

	ApplyRequest fonts = Apply("fonts", "2");
	NOCTURNE_CHECK(fonts.action == kApplyFonts);
	NOCTURNE_CHECK(fonts.fontSet == 2);

	ApplyRequest dark = Apply("dark");
	NOCTURNE_CHECK(dark.action == kApplyPalette);
	NOCTURNE_CHECK_STRING(dark.palette.String(), "dark");
	NOCTURNE_CHECK_STRING(dark.accent.String(), "");

	ApplyRequest sepia = Apply("sepia", "Blue");
	NOCTURNE_CHECK(sepia.action == kApplyPalette);
	NOCTURNE_CHECK_STRING(sepia.palette.String(), "sepia");
	NOCTURNE_CHECK_STRING(sepia.accent.String(), "Blue");
	NOCTURNE_CHECK(Apply("dracula").action == kApplyPalette);
	NOCTURNE_CHECK(Apply("Dracula", "amber").action == kApplyPalette);
}


// A command line that is not understood must not change anything: it used to be taken for a
// palette name and saved as the palette.
static void
TestApplyArgumentsRefused()
{
	// the font set needs a number
	NOCTURNE_CHECK(Apply("fonts").action == kApplyInvalid);
	NOCTURNE_CHECK(Apply("fonts", "abc").action == kApplyInvalid);
	NOCTURNE_CHECK(Apply("fonts", "-1").action == kApplyInvalid);
	NOCTURNE_CHECK(Apply("fonts", "2x").action == kApplyInvalid);
	NOCTURNE_CHECK(Apply("fonts", "").action == kApplyInvalid);
	NOCTURNE_CHECK(Apply("fonts", "0").action == kApplyFonts);

	// a palette and an accent that exist
	NOCTURNE_CHECK(Apply("purple").action == kApplyInvalid);
	NOCTURNE_CHECK(Apply("--help").action == kApplyInvalid);
	NOCTURNE_CHECK(Apply("dark", "Chartreuse").action == kApplyInvalid);
	NOCTURNE_CHECK(Apply("dark", "Amber").action == kApplyPalette);

	// and it says what was wrong
	NOCTURNE_CHECK(Apply("purple").problem.Length() > 0);
}


static void
TestLookArguments()
{
	NOCTURNE_CHECK(Look().action == kLookInvalid);
	NOCTURNE_CHECK(Look("nocturne").action == kLookNocturne);
	NOCTURNE_CHECK(Look("stock").action == kLookStock);
	NOCTURNE_CHECK(Look("sepia").action == kLookInvalid);

	LookRequest decorator = Look("decorator", "Nocturne");
	NOCTURNE_CHECK(decorator.action == kLookDecorator);
	NOCTURNE_CHECK_STRING(decorator.value.String(), "Nocturne");
	LookRequest controlLook = Look("controllook", "/boot/x/NocturneControlLook");
	NOCTURNE_CHECK(controlLook.action == kLookControlLook);
	NOCTURNE_CHECK_STRING(controlLook.value.String(), "/boot/x/NocturneControlLook");

	// both need a name or a path
	NOCTURNE_CHECK(Look("decorator").action == kLookInvalid);
	NOCTURNE_CHECK(Look("controllook").action == kLookInvalid);
}


static void
TestIconPositions()
{
	BRect screen(0, 0, 1919, 1079);
	BRect none(0, 0, -1, -1);

	NOCTURNE_CHECK(IconPositions(screen, none, 0).empty());

	// down the first column, centered in it, below the top bar
	std::vector<BPoint> positions = IconPositions(screen, none, 14);
	NOCTURNE_CHECK(positions.size() == 14);
	NOCTURNE_CHECK(positions[0] == BPoint(68, 46));
	NOCTURNE_CHECK(positions[1] == BPoint(68, 122));
	// 13 fit in a column of this height, the 14th starts the next
	NOCTURNE_CHECK(positions[12] == BPoint(68, 958));
	NOCTURNE_CHECK(positions[13] == BPoint(204, 46));

	// an icon never goes under the dock, the rows it covers are skipped
	BRect dock(0, 500, 200, 700);
	positions = IconPositions(screen, dock, 12);
	NOCTURNE_CHECK(positions.size() == 12);
	BRect keepOut = dock;
	keepOut.InsetBy(-kIconMargin, -kIconMargin);
	for (size_t i = 0; i < positions.size(); i++) {
		BRect slot(positions[i].x - (kIconColumnWidth - kIconWidth) / 2, positions[i].y,
			positions[i].x - (kIconColumnWidth - kIconWidth) / 2 + kIconColumnWidth - 1,
			positions[i].y + kIconRowHeight - 1);
		NOCTURNE_CHECK(!keepOut.Intersects(slot));
	}
	NOCTURNE_CHECK(positions[0] == BPoint(68, 46));

	// a full screen takes no more: two columns of four on this one
	positions = IconPositions(BRect(0, 0, 299, 399), none, 20);
	NOCTURNE_CHECK(positions.size() == 8);
	NOCTURNE_CHECK(positions[4] == BPoint(204, 46));

	NOCTURNE_CHECK(CornerPosition(screen) == BPoint(68, 987));
}


static void
TestPoseInfo()
{
	char buffer[kPoseInfoSize];
	memset(buffer, 0x55, sizeof(buffer));
	ino_t folder = 0x0102030405060708LL;
	MakePoseInfo(buffer, folder, BPoint(10.5f, 20.25f));

	// nothing in front of the folder's node, then the node, then the two floats
	for (int i = 0; i < 8; i++)
		NOCTURNE_CHECK(buffer[i] == 0);
	ino_t readFolder;
	memcpy(&readFolder, buffer + 8, sizeof(readFolder));
	NOCTURNE_CHECK(readFolder == folder);
	float x, y;
	memcpy(&x, buffer + 16, sizeof(x));
	memcpy(&y, buffer + 20, sizeof(y));
	NOCTURNE_CHECK(x == 10.5f && y == 20.25f);

	// only the four and the four bytes of the position change
	char extended[kExtendedPoseInfoSize];
	memset(extended, 0xaa, sizeof(extended));
	StorePosition(extended, kExtendedLocationOffset, BPoint(1, 2));
	for (ssize_t i = 0; i < kExtendedPoseInfoSize; i++) {
		bool inside = i >= kExtendedLocationOffset && i < kExtendedLocationOffset + 8;
		NOCTURNE_CHECK(inside || static_cast<unsigned char>(extended[i]) == 0xaa);
	}
	memcpy(&x, extended + kExtendedLocationOffset, sizeof(x));
	memcpy(&y, extended + kExtendedLocationOffset + 4, sizeof(y));
	NOCTURNE_CHECK(x == 1 && y == 2);
}


static void
TestBackupKey()
{
	NOCTURNE_CHECK_STRING(BackupKey("/boot/home/Desktop/a b", "_trk/pinfo_le", false).String(),
		"/boot/home/Desktop/a b\n_trk/pinfo_le");
	NOCTURNE_CHECK_STRING(BackupKey("/boot/home/Desktop/a b", "_trk/pinfo_le", true).String(),
		"/boot/home/Desktop/a b\n_trk/pinfo_le\nnone");

	BString path, attribute;
	bool none;
	NOCTURNE_CHECK(ParseBackupKey("/boot/home/Desktop/a b\n_trk/pinfo_le", &path, &attribute,
		&none));
	NOCTURNE_CHECK_STRING(path.String(), "/boot/home/Desktop/a b");
	NOCTURNE_CHECK_STRING(attribute.String(), "_trk/pinfo_le");
	NOCTURNE_CHECK(!none);

	BString key = BackupKey("/boot", "_trk/xtpinfo_le", true);
	NOCTURNE_CHECK(ParseBackupKey(key.String(), &path, &attribute, &none));
	NOCTURNE_CHECK_STRING(path.String(), "/boot");
	NOCTURNE_CHECK_STRING(attribute.String(), "_trk/xtpinfo_le");
	NOCTURNE_CHECK(none);

	// a name that merely ends in "none" is not the marker
	key = BackupKey("/boot/home/Desktop/none", "_trk/pinfo_le", false);
	NOCTURNE_CHECK(ParseBackupKey(key.String(), &path, &attribute, &none));
	NOCTURNE_CHECK_STRING(path.String(), "/boot/home/Desktop/none");
	NOCTURNE_CHECK(!none);

	NOCTURNE_CHECK(!ParseBackupKey("no newline here", &path, &attribute, &none));

	// a file name can hold a newline: the attribute is what follows the last one
	key = BackupKey("/boot/home/Desktop/two\nlines", "_trk/pinfo_le", true);
	NOCTURNE_CHECK(ParseBackupKey(key.String(), &path, &attribute, &none));
	NOCTURNE_CHECK_STRING(path.String(), "/boot/home/Desktop/two\nlines");
	NOCTURNE_CHECK_STRING(attribute.String(), "_trk/pinfo_le");
	NOCTURNE_CHECK(none);
}


static void
TestWallpaperInfo()
{
	NOCTURNE_CHECK(WallpaperWorkspaces(0, 1) == static_cast<int32>(0xffffffff));
	NOCTURNE_CHECK(WallpaperWorkspaces(0, 3) == 1);
	NOCTURNE_CHECK(WallpaperWorkspaces(1, 3) == 2);
	NOCTURNE_CHECK(WallpaperWorkspaces(2, 3) == static_cast<int32>(0xfffffffc));

	std::vector<BString> images;
	images.push_back("/boot/home/a.jpg");
	images.push_back("/boot/home/b.jpg");
	BMessage info;
	MakeBackgroundInfo(&info, images, false);
	int32 count = 0;
	info.GetInfo(B_BACKGROUND_IMAGE, NULL, &count);
	NOCTURNE_CHECK(count == 2);
	NOCTURNE_CHECK_STRING(info.GetString(B_BACKGROUND_IMAGE, 1, ""), "/boot/home/b.jpg");
	NOCTURNE_CHECK(info.GetInt32(B_BACKGROUND_WORKSPACES, 0, 0) == 1);
	NOCTURNE_CHECK(info.GetInt32(B_BACKGROUND_WORKSPACES, 1, 0)
		== static_cast<int32>(0xfffffffe));
	NOCTURNE_CHECK(info.GetInt32(B_BACKGROUND_MODE, 0, -1) == B_BACKGROUND_MODE_SCALED);
	NOCTURNE_CHECK(info.GetPoint(B_BACKGROUND_ORIGIN, 0, BPoint(9, 9)) == BPoint(0, 0));

	// Haiku has at most 32 workspaces: more images do not shift the mask out of the number
	std::vector<BString> many;
	for (int i = 0; i < 40; i++)
		many.push_back("/boot/home/a.jpg");
	BMessage crowded;
	MakeBackgroundInfo(&crowded, many, false);
	crowded.GetInfo(B_BACKGROUND_IMAGE, NULL, &count);
	NOCTURNE_CHECK(count == 32);
	NOCTURNE_CHECK(crowded.GetInt32(B_BACKGROUND_WORKSPACES, 30, 0) == 1 << 30);
	NOCTURNE_CHECK(crowded.GetInt32(B_BACKGROUND_WORKSPACES, 31, 0)
		== static_cast<int32>(0x80000000));

	BMessage stock;
	MakeBackgroundInfo(&stock, images, true);
	count = 0;
	stock.GetInfo(B_BACKGROUND_IMAGE, NULL, &count);
	NOCTURNE_CHECK(count == 1);
	BString path = stock.GetString(B_BACKGROUND_IMAGE, 0, "");
	NOCTURNE_CHECK(path.FindFirst("HAIKU logo - white on blue - big.png") >= 0);
	NOCTURNE_CHECK(stock.GetInt32(B_BACKGROUND_MODE, 0, -1) == B_BACKGROUND_MODE_USE_ORIGIN);
	NOCTURNE_CHECK(stock.GetPoint(B_BACKGROUND_ORIGIN, 0, BPoint(0, 0)) == BPoint(258, 519));
	NOCTURNE_CHECK(stock.GetInt32(B_BACKGROUND_WORKSPACES, 0, 0)
		== static_cast<int32>(0xffffffff));
}


int
main()
{
	TestApplyArguments();
	TestApplyArgumentsRefused();
	TestLookArguments();
	TestIconPositions();
	TestPoseInfo();
	TestBackupKey();
	TestWallpaperInfo();
	return NocturneTestResult();
}
