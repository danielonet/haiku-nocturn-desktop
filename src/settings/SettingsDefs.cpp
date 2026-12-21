/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "SettingsDefs.h"


const char* const kSignature = "application/x-vnd.Nocturne-Settings";

const char* const kPageNames[kPageCount] = {"Appearance", "Layout", "Backgrounds",
	"Weather", "Launcher", "Screen saver", "Apps", "Reset"};
// what else a person may type to find a page
const char* const kPageWords[kPageCount] = {"theme palette accent color font window",
	"dock top bar deskbar transparency", "wallpaper picture desktop image", "city place forecast",
	"search apps mail people files", "saver clock widgets idle", "install package fonts",
	"defaults stock remove uninstall"};


// As large as the design, but never larger than the screen.
