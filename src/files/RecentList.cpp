/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "RecentList.h"

#include "FilesDefs.h"
#include "FilesLogic.h"
#include "NocturneSettings.h"


/*static*/ void
RecentList::Load(std::vector<BString>& paths)
{
	Nocturne::Settings settings("files");
	settings.Load();
	SplitList(settings.Get("recent").String(), paths);
	if (paths.size() > kRecentCount)
		paths.resize(kRecentCount);
}


/*static*/ void
RecentList::Add(const char* path)
{
	std::vector<BString> paths;
	Load(paths);
	AddRecent(paths, path, kRecentCount);

	Nocturne::Settings settings("files");
	settings.Load();
	settings.Set("recent", JoinList(paths).String());
	settings.Save();
}


/*static*/ void
RecentList::Clear()
{
	Nocturne::Settings settings("files");
	settings.Load();
	settings.Set("recent", "");
	settings.Save();
}
