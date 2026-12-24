/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef FOLDER_GUARD_LOGIC_H
#define FOLDER_GUARD_LOGIC_H


// True when the title of a Tracker window is the path of a folder. Tracker shows the full path
// in the title bar when its setting for that is on (nocturne_tracker turns it on). The other
// windows of Tracker, its status window, are not titled with a path. The desktop is: it is
// Tracker's window of the Desktop folder, "desktop" is the path of that folder, and it stays.
bool IsFolderWindowTitle(const char* title, const char* desktop);


#endif	// FOLDER_GUARD_LOGIC_H
