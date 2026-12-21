/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef SETTINGS_ACTIONS_H
#define SETTINGS_ACTIONS_H


#include <vector>

#include <Path.h>
#include <String.h>
#include <SupportDefs.h>


void ApplyNocturneLook(bool nocturne);
// The Nocturne wallpaper folder's Milky Way photo, or a random photo of that folder when the
// Milky Way is not in it. Returns false when the folder has no photo at all.
bool NocturneWallpaperPath(BPath& photo);
// The pictures in the Nocturne wallpaper folder, by name: the four desktops first.
void ListWallpapers(std::vector<BPath>& pictures);
// The picture of each desktop: the user's choice, else the Nocturne desktop of that number.
// Returns false when the choice of a desktop is missing and the folder has no such picture.
bool WallpaperChoices(BPath choices[]);
// Haiku's own logo on blue, or a Nocturne photo. The work is done by nocturne_wallpaper, which
// writes the Desktop folder's background attribute like Backgrounds.
void ApplyNocturneWallpaper(bool nocturne);
// Runs one of the tools the installer put in non-packaged/bin.
void RunNocturneTool(const char* tool, const char* arguments = "");
// The launcher waits in the background for its shortcut, as nocturne_start starts it at login.
void StartLauncher();
void QuitApp(const char* signature);
// Waits until the application with this signature runs or has quit. The dock and the Deskbar
// share a signature, so starting one right after stopping the other would look at the old one.
void WaitForApplication(const char* signature, bool running, int32 tenthsOfSeconds = 50);
// The Deskbar is a launch_daemon service, so quitting it only makes the daemon
// start it again. launch_roster stop/start keeps it stopped or brings it back.
void ApplyNocturneLayout(bool dock);
// True when every package of the space separated list is installed, in the system or the user's
// packages folder.
bool PackagesInstalled(const char* packages);

// Whether the file name is one of a picture the wallpaper pages list: .jpg or .png.
bool IsPictureName(const BString& name);


#endif	// SETTINGS_ACTIONS_H
