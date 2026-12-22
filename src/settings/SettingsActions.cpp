/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "SettingsActions.h"

#include <algorithm>
#include <stdlib.h>
#include <string.h>
#include <vector>

#include <DecoratorPrivate.h>
#include <Directory.h>
#include <Entry.h>
#include <FindDirectory.h>
#include <InterfacePrivate.h>
#include <Messenger.h>
#include <OS.h>
#include <Path.h>
#include <Roster.h>
#include <SupportDefs.h>

#include "NocturnePaths.h"
#include "NocturneSettings.h"
#include "NocturneSystem.h"
#include "SettingsDefs.h"


using namespace Nocturne;


void
ApplyNocturneLook(bool nocturne)
{
	BPath decor, look;
	FindNocturneFile("add-ons/decorators/Nocturne", decor);
	FindNocturneFile("add-ons/control_look/NocturneControlLook", look);
	BPrivate::set_decorator(BString(nocturne ? decor.Path() : "Default"));
	BPrivate::set_control_look(BString(nocturne ? look.Path() : ""));
}


// The Nocturne wallpaper folder's Milky Way photo, or a random photo of that folder when the
// Milky Way is not in it. Returns false when the folder has no photo at all.
bool
NocturneWallpaperPath(BPath& photo)
{
	BPath folder;
	FindNocturneFile("data/artwork/wallpaper/nocturne", folder);
	photo = folder;
	photo.Append("Milky Way (Brett Ritchie).jpg");
	if (BEntry(photo.Path()).Exists())
		return true;

	std::vector<BString> photos;
	BDirectory directory(folder.Path());
	BEntry entry;
	char name[B_FILE_NAME_LENGTH];
	while (directory.GetNextEntry(&entry) == B_OK) {
		BString text;
		if (entry.GetName(name) == B_OK) {
			text = name;
			if (IsPictureName(text))
				photos.push_back(text);
		}
	}
	if (photos.empty())
		return false;
	photo = folder;
	srand(static_cast<unsigned int>(system_time()));
	photo.Append(photos[rand() % photos.size()].String());
	return true;
}


// The pictures in the Nocturne wallpaper folder, by name: the four desktops first.
void
ListWallpapers(std::vector<BPath>& pictures)
{
	BPath folder;
	FindNocturneFile("data/artwork/wallpaper/nocturne", folder);
	BDirectory directory(folder.Path());
	BEntry entry;
	char name[B_FILE_NAME_LENGTH];
	std::vector<BString> names;
	while (directory.GetNextEntry(&entry) == B_OK) {
		if (entry.GetName(name) != B_OK)
			continue;
		BString text = name;
		if (IsPictureName(text))
			names.push_back(text);
	}
	std::sort(names.begin(), names.end(),
		[](const BString& a, const BString& b) { return a.Compare(b) < 0; });
	for (size_t i = 0; i < names.size(); i++) {
		BPath picture(folder.Path());
		picture.Append(names[i].String());
		pictures.push_back(picture);
	}
}


// The picture of each desktop: the user's choice, else the default of this system for that number.
// Returns false when the choice of a desktop is missing and the folder has no such picture.
bool
WallpaperChoices(BPath choices[])
{
	Settings wallpaper("wallpaper");
	wallpaper.Load();
	BPath folder;
	FindNocturneFile("data/artwork/wallpaper/nocturne", folder);
	bool complete = true;
	for (int32 i = 0; i < kDesktops; i++) {
		BString key("desktop");
		key << i + 1;
		BString chosen = wallpaper.Get(key.String(), "");
		if (chosen.Length() > 0 && BEntry(chosen.String()).Exists()) {
			choices[i].SetTo(chosen.String());
			continue;
		}
		// the pictures of this system, else the Haiku ones when an older install lacks them
		char name[128];
		DefaultDesktopWallpaper(RunningSystemFlavor(), i, name, sizeof(name));
		choices[i].SetTo(folder.Path());
		choices[i].Append(name);
		if (!BEntry(choices[i].Path()).Exists()) {
			DefaultDesktopWallpaper(kFlavorHaiku, i, name, sizeof(name));
			choices[i].SetTo(folder.Path());
			choices[i].Append(name);
		}
		if (!BEntry(choices[i].Path()).Exists())
			complete = false;
	}
	return complete;
}


// Haiku's own logo on blue, or a Nocturne photo. The work is done by nocturne_wallpaper, which
// writes the Desktop folder's background attribute like Backgrounds.
void
ApplyNocturneWallpaper(bool nocturne)
{
	BPath tool;
	FindNocturneFile("bin/nocturne_wallpaper", tool);
	BString command("'");
	command << tool.Path() << "' ";
	if (nocturne) {
		BPath choices[kDesktops];
		if (WallpaperChoices(choices)) {
			for (int32 i = 0; i < kDesktops; i++)
				command << "'" << choices[i].Path() << "' ";
		} else {
			BPath photo;
			if (!NocturneWallpaperPath(photo))
				return;
			command << "'" << photo.Path() << "'";
		}
	} else
		command << "stock";
	system(command.String());
}


// Runs one of the tools the installer put in non-packaged/bin.
void
RunNocturneTool(const char* tool, const char* arguments)
{
	BString relative("bin/");
	relative << tool;
	BPath path;
	FindNocturneFile(relative.String(), path);
	BString command("'");
	command << path.Path() << "' " << arguments;
	system(command.String());
}


// The launcher waits in the background for its shortcut, as nocturne_start starts it at login.
void
StartLauncher()
{
	if (be_roster->IsRunning(kLauncherSignature))
		return;
	BPath path;
	FindNocturneFile("apps/Nocturne/NocturneLauncher", path);
	BString command("'");
	command << path.Path() << "' --hidden &";
	system(command.String());
}


void
QuitApp(const char* signature)
{
	BMessenger(signature).SendMessage(B_QUIT_REQUESTED);
}


// Waits until the application with this signature runs or has quit. The dock and the Deskbar
// share a signature, so starting one right after stopping the other would look at the old one.
void
WaitForApplication(const char* signature, bool running, int32 tenthsOfSeconds)
{
	for (int32 i = 0; i < tenthsOfSeconds && be_roster->IsRunning(signature) != running; i++)
		snooze(100000);
}


// The Deskbar is a launch_daemon service, so quitting it only makes the daemon
// start it again. launch_roster stop/start keeps it stopped or brings it back.
void
ApplyNocturneLayout(bool dock)
{
	if (dock) {
		system("launch_roster stop x-vnd.Be-TSKB");
		WaitForApplication(kDockSignature, false, 20);

		// A Deskbar that was started by hand is not the service's job, so stopping the job
		// leaves it running. It is asked to quit instead.
		if (be_roster->IsRunning(kDockSignature)) {
			QuitApp(kDockSignature);
			WaitForApplication(kDockSignature, false);
		}
		BPath dockPath;
		FindNocturneFile("apps/Nocturne/NocturneDock", dockPath);
		entry_ref dockRef;
		if (get_ref_for_path(dockPath.Path(), &dockRef) == B_OK)
			be_roster->Launch(&dockRef);
	} else {
		QuitApp(kDockSignature);
		WaitForApplication(kDockSignature, false);
		system("launch_roster start x-vnd.Be-TSKB");
		WaitForApplication(kDockSignature, true, 20);

		// After "launch_roster stop" the service can stay idle and not start again: then the
		// Deskbar is started like any application, so the stock menu always comes back.
		if (!be_roster->IsRunning(kDockSignature)) {
			BPath deskbarPath;
			find_directory(B_SYSTEM_DIRECTORY, &deskbarPath);
			deskbarPath.Append("Deskbar");
			entry_ref deskbarRef;
			if (get_ref_for_path(deskbarPath.Path(), &deskbarRef) == B_OK)
				be_roster->Launch(&deskbarRef);
		}
	}
}


// True when every package of the space separated list is installed, in the system or the user's
// packages folder.
bool
PackagesInstalled(const char* packages)
{
	BString list(packages);
	int32 start = 0;
	while (start < list.Length()) {
		int32 end = list.FindFirst(' ', start);
		if (end < 0)
			end = list.Length();
		BString prefix;
		list.CopyInto(prefix, start, end - start);
		prefix << "-";
		start = end + 1;

		bool found = false;
		directory_which folders[] = {B_SYSTEM_PACKAGES_DIRECTORY, B_USER_PACKAGES_DIRECTORY};
		for (int32 i = 0; i < 2 && !found; i++) {
			BPath path;
			if (find_directory(folders[i], &path) != B_OK)
				continue;
			BDirectory directory(path.Path());
			BEntry entry;
			char name[B_FILE_NAME_LENGTH];
			while (!found && directory.GetNextEntry(&entry) == B_OK) {
				if (entry.GetName(name) == B_OK
					&& strncmp(name, prefix.String(), prefix.Length()) == 0) {
					found = true;
				}
			}
		}
		if (!found)
			return false;
	}
	return true;
}


bool
IsPictureName(const BString& name)
{
	if (name.Length() < 4)
		return false;
	return name.IFindLast(".jpg") == name.Length() - 4
		|| name.IFindLast(".png") == name.Length() - 4;
}
