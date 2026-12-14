/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NocturneApps.h"

#include <string.h>

#include <AppFileInfo.h>
#include <Directory.h>
#include <File.h>
#include <FindDirectory.h>
#include <NodeInfo.h>
#include <Path.h>

namespace Nocturne {

static const char* const kGroupNames[kAppGroupCount] = {
	"Internet and Mail",
	"Sound and Video",
	"Images and Documents",
	"Writing and Code",
	"Tools",
	"Disks and System",
	"Software",
	"Settings",
	"Games and Demos",
	"Nocturne",
	"Other"
};


struct KnownApp {
	const char* name;
	int32 group;
};


static const KnownApp kKnownApps[] = {
	{"WebPositive", kAppGroupInternet},
	{"Mail", kAppGroupInternet},
	{"Vision", kAppGroupInternet},
	{"People", kAppGroupInternet},
	{"RemoteDesktop", kAppGroupInternet},
	{"MediaPlayer", kAppGroupMedia},
	{"MidiPlayer", kAppGroupMedia},
	{"SoundRecorder", kAppGroupMedia},
	{"CodyCam", kAppGroupMedia},
	{"MediaConverter", kAppGroupMedia},
	{"ShowImage", kAppGroupDocuments},
	{"BePDF", kAppGroupDocuments},
	{"Icon-O-Matic", kAppGroupDocuments},
	{"WonderBrush", kAppGroupDocuments},
	{"Screenshot", kAppGroupDocuments},
	{"StyledEdit", kAppGroupWriting},
	{"Pe", kAppGroupWriting},
	{"Terminal", kAppGroupWriting},
	{"Debugger", kAppGroupWriting},
	{"TextSearch", kAppGroupWriting},
	{"GLInfo", kAppGroupWriting},
	{"DeskCalc", kAppGroupTools},
	{"CharacterMap", kAppGroupTools},
	{"Expander", kAppGroupTools},
	{"Magnify", kAppGroupTools},
	{"SerialConnect", kAppGroupTools},
	{"LaunchBox", kAppGroupTools},
	{"DriveSetup", kAppGroupSystem},
	{"DiskUsage", kAppGroupSystem},
	{"DiskProbe", kAppGroupSystem},
	{"Installer", kAppGroupSystem},
	{"BootManager", kAppGroupSystem},
	{"Devices", kAppGroupSystem},
	{"ActivityMonitor", kAppGroupSystem},
	{"ProcessController", kAppGroupSystem},
	{"PowerStatus", kAppGroupSystem},
	{"NetworkStatus", kAppGroupSystem},
	{"AboutSystem", kAppGroupSystem},
	{"Workspaces", kAppGroupSystem},
	{"AutoRaise", kAppGroupSystem},
	{"PoorMan", kAppGroupSystem},
	{"HaikuDepot", kAppGroupSoftware},
	{"SoftwareUpdater", kAppGroupSoftware},
	{"LegacyPackageInstaller", kAppGroupSoftware},
	{"Vitals", kAppGroupNocturne}
};

static const int32 kKnownAppCount = sizeof(kKnownApps) / sizeof(kKnownApps[0]);


static BBitmap*
LoadIcon(const entry_ref& ref)
{
	BBitmap* icon = new BBitmap(BRect(0, 0, B_LARGE_ICON - 1, B_LARGE_ICON - 1), B_RGBA32);
	// packaged applications have no icon attribute, only the resource: read it first
	BFile file(&ref, B_READ_ONLY);
	BAppFileInfo appFileInfo(&file);
	if (file.InitCheck() == B_OK && appFileInfo.GetIcon(icon, B_LARGE_ICON) == B_OK)
		return icon;
	if (BNodeInfo::GetTrackerIcon(&ref, icon, B_LARGE_ICON) == B_OK)
		return icon;
	delete icon;
	return NULL;
}


static int
CompareApps(const AppEntry* first, const AppEntry* second)
{
	return first->name.ICompare(second->name);
}


AppCatalog::AppCatalog()
	:
	fApps(100)
{
}


AppCatalog::~AppCatalog()
{
	for (int32 i = 0; i < fApps.CountItems(); i++)
		delete fApps.ItemAt(i)->icon;
}


void
AppCatalog::Scan()
{
	for (int32 i = 0; i < fApps.CountItems(); i++)
		delete fApps.ItemAt(i)->icon;
	fApps.MakeEmpty();

	_ScanFolder("/boot/system/apps", -1, 0);
	_ScanFolder("/boot/system/preferences", kAppGroupSettings, 0);
	_ScanFolder("/boot/system/demos", kAppGroupGames, 0);

	BPath path;
	if (find_directory(B_USER_DIRECTORY, &path) == B_OK) {
		BPath apps(path.Path(), "config/apps");
		_ScanFolder(apps.Path(), -1, 0);
	}
	if (find_directory(B_USER_NONPACKAGED_DIRECTORY, &path) == B_OK) {
		BPath apps(path.Path(), "apps");
		_ScanFolder(apps.Path(), -1, 0);
	}
	if (find_directory(B_SYSTEM_NONPACKAGED_DIRECTORY, &path) == B_OK) {
		BPath apps(path.Path(), "apps");
		_ScanFolder(apps.Path(), -1, 0);
	}
	fApps.SortItems(CompareApps);
}


int32
AppCatalog::CountApps() const
{
	return fApps.CountItems();
}


const AppEntry*
AppCatalog::AppAt(int32 index) const
{
	return fApps.ItemAt(index);
}


const char*
AppCatalog::GroupName(int32 group)
{
	if (group < 0 || group >= kAppGroupCount)
		return "";
	return kGroupNames[group];
}


// Applications sit in a folder or one folder deeper (BePDF, Nocturne, a user's own app with
// its documentation next to it).
void
AppCatalog::_ScanFolder(const char* path, int32 forcedGroup, int32 depth)
{
	BDirectory directory(path);
	if (directory.InitCheck() != B_OK)
		return;

	BEntry entry;
	while (directory.GetNextEntry(&entry, false) == B_OK) {
		entry_ref ref;
		if (entry.GetRef(&ref) != B_OK || ref.name[0] == '.')
			continue;
		if (entry.IsDirectory()) {
			if (depth < 1) {
				BPath child;
				entry.GetPath(&child);
				_ScanFolder(child.Path(), forcedGroup, depth + 1);
			}
		} else if (entry.IsFile())
			_AddApp(ref, forcedGroup);
	}
}


void
AppCatalog::_AddApp(const entry_ref& ref, int32 forcedGroup)
{
	BFile file(&ref, B_READ_ONLY);
	BAppFileInfo appFileInfo(&file);
	char signature[B_MIME_TYPE_LENGTH];
	if (file.InitCheck() != B_OK || appFileInfo.GetSignature(signature) != B_OK)
		return;

	// the dock and the launcher are the shell around the folders, not something to start
	if (strcmp(ref.name, "NocturneDock") == 0 || strcmp(ref.name, "NocturneLauncher") == 0)
		return;
	if (_HasSignature(signature))
		return;

	int32 group = forcedGroup;
	if (group < 0) {
		group = kAppGroupOther;
		if (strncmp(ref.name, "Nocturne", 8) == 0)
			group = kAppGroupNocturne;
		for (int32 i = 0; i < kKnownAppCount; i++) {
			if (strcmp(kKnownApps[i].name, ref.name) == 0)
				group = kKnownApps[i].group;
		}
	}

	AppEntry* app = new AppEntry;
	app->name = ref.name;
	app->signature = signature;
	app->ref = ref;
	app->group = group;
	app->icon = LoadIcon(ref);
	fApps.AddItem(app);
}


bool
AppCatalog::_HasSignature(const BString& signature) const
{
	for (int32 i = 0; i < fApps.CountItems(); i++) {
		if (fApps.ItemAt(i)->signature == signature)
			return true;
	}
	return false;
}

}	// namespace Nocturne
