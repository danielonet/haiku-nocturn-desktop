/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef FILES_LOGIC_H
#define FILES_LOGIC_H


// The parts of Nocturne Files that need no window: paths, names, dates and the line in the
// status bar.

#include <sys/types.h>

#include <vector>

#include <String.h>


// "/boot/home/Documents" gives "boot", "home", "Documents". "/" gives nothing.
void SplitPath(const char* path, std::vector<BString>& parts);

// The first "count" parts as a path: "/boot/home". Zero parts give "/".
BString JoinPath(const std::vector<BString>& parts, size_t count);

// The folder above a path; "/" stays "/".
BString ParentPath(const char* path);

// True when "path" is "folder" or lies inside it. "/boot/homework" is not inside "/boot/home".
bool IsInside(const char* path, const char* folder);

// Names in the order a person expects: letters of either case together, numbers as written.
bool NameBefore(const char* first, const char* second);

// "Dec 23, 2026"
BString FormatDate(time_t when);

// "24 items", "24 items, 4 selected (142.8 MiB)"
BString SummaryText(int32 items, int32 selected, off_t selectedBytes);

// The name for a new folder or file that is not taken yet: "New folder", "New folder 2" ...
// "taken" says whether a name is in use.
BString FreeName(const char* base, bool (*taken)(const char* name, void* context), void* context);


#endif	// FILES_LOGIC_H
