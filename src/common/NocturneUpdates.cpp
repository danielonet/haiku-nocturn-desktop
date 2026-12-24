/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NocturneUpdates.h"

#include <stdio.h>
#include <string.h>

#include <algorithm>

#include <Entry.h>
#include <ObjectList.h>
#include <package/PackageInfo.h>
#include <package/PackageResolvable.h>
#include <package/PackageRoster.h>
#include <package/RepositoryCache.h>
#include <StringList.h>

#include "NocturneLog.h"
#include "NocturneSettings.h"


namespace Nocturne {


static const char* const kUpgradeLine = "upgrade package ";


int32
ParseUpdateOutput(const char* output, std::vector<UpdateItem>& items)
{
	int32 found = 0;
	BString text(output);
	int32 start = 0;
	while (start < text.Length()) {
		int32 end = text.FindFirst('\n', start);
		if (end < 0)
			end = text.Length();
		BString line;
		text.CopyInto(line, start, end - start);
		start = end + 1;

		int32 at = line.FindFirst(kUpgradeLine);
		if (at < 0)
			continue;
		// "upgrade package NAME-OLD to NEW from repository REPOSITORY"
		BString rest;
		line.CopyInto(rest, at + strlen(kUpgradeLine), line.Length());
		int32 to = rest.FindFirst(" to ");
		int32 from = rest.FindFirst(" from repository ");
		int32 dash = rest.FindFirst('-');
		if (to < 0 || from < to || dash < 0 || dash > to)
			continue;

		UpdateItem item;
		rest.CopyInto(item.name, 0, dash);
		rest.CopyInto(item.oldVersion, dash + 1, to - dash - 1);
		rest.CopyInto(item.newVersion, to + 4, from - to - 4);
		rest.CopyInto(item.repository, from + 17, rest.Length());
		item.repository.Trim();
		item.kind = kUpdateOther;
		// only the boot loader and the system package itself ask for a restart
		item.needsRestart = item.name == "haiku" || item.name == "haiku_loader";
		if (item.needsRestart)
			item.kind = kUpdateSystem;
		items.push_back(item);
		found++;
	}
	return found;
}


namespace {


// System first, then apps, tools, libraries and the rest; by name inside each.
bool
UpdateComesBefore(const UpdateItem& left, const UpdateItem& right)
{
	static const int32 kOrder[] = {1, 0, 2, 3, 4};
	int32 leftRank = kOrder[left.kind];
	int32 rightRank = kOrder[right.kind];
	if (leftRank != rightRank)
		return leftRank < rightRank;
	return left.name < right.name;
}


struct SummaryContext {
	std::vector<UpdateItem>* items;
	BString repository;
};


bool
FillFromInfo(void* data, const BPackageKit::BPackageInfo& info)
{
	SummaryContext* context = static_cast<SummaryContext*>(data);
	for (size_t i = 0; i < context->items->size(); i++) {
		UpdateItem& item = (*context->items)[i];
		if (item.name != info.Name() || item.repository != context->repository)
			continue;

		item.summary = info.Summary();
		bool hasCommand = false;
		bool hasLibrary = false;
		const BObjectList<BPackageKit::BPackageResolvable, true>& provides = info.ProvidesList();
		for (int32 index = 0; index < provides.CountItems(); index++) {
			const BString& provided = provides.ItemAt(index)->Name();
			if (provided.StartsWith("app:"))
				provided.CopyInto(item.applicationName, 4, provided.Length());
			else if (provided.StartsWith("cmd:"))
				hasCommand = true;
			else if (provided.StartsWith("lib:") || provided.StartsWith("devel:"))
				hasLibrary = true;
		}
		if (item.kind == kUpdateSystem)
			break;
		if (item.name.StartsWith("haiku") && item.repository == "Haiku")
			item.kind = kUpdateSystem;
		else if (item.applicationName.Length() > 0)
			item.kind = kUpdateApplication;
		else if (hasLibrary || item.name.FindLast("_devel") >= 0)
			item.kind = kUpdateLibrary;
		else if (hasCommand)
			item.kind = kUpdateTool;
		break;
	}
	return true;
}


}	// namespace


status_t
CheckForUpdates(std::vector<UpdateItem>& items, BString& error)
{
	items.clear();
	error = "";

	// timeout cannot find "pkgman" through the PATH an app gets when the dock or the launcher
	// starts it, so the full path is used
	FILE* pipe = popen("echo n | timeout 120 /boot/system/bin/pkgman update 2>&1", "r");
	if (pipe == NULL) {
		error = "Could not run pkgman.";
		Log::Error("updates: %s", error.String());
		return B_ERROR;
	}
	BString output;
	char buffer[1024];
	for (;;) {
		size_t size = fread(buffer, 1, sizeof(buffer) - 1, pipe);
		if (size == 0)
			break;
		buffer[size] = '\0';
		output << buffer;
	}
	pclose(pipe);

	ParseUpdateOutput(output.String(), items);
	if (items.empty()) {
		// pkgman says "Nothing to do" when everything is current; any other text without a
		// list of changes means the check itself failed, usually because of the network
		if (output.FindFirst("Nothing to do") < 0
			&& output.FindFirst("The following changes") < 0) {
			int32 end = output.FindLast('\n');
			if (end >= 0 && end == output.Length() - 1)
				output.Truncate(end);
			int32 last = output.FindLast('\n');
			output.Remove(0, last + 1);
			error = output.Length() > 0 ? output : "pkgman gave no answer.";
			Log::Error("updates: the check failed: %s", error.String());
			return B_ERROR;
		}
		return B_OK;
	}

	BPackageKit::BPackageRoster roster;
	BStringList names;
	if (roster.GetRepositoryNames(names) == B_OK) {
		for (int32 i = 0; i < names.CountStrings(); i++) {
			BPackageKit::BRepositoryCache cache;
			if (roster.GetRepositoryCache(names.StringAt(i), &cache) != B_OK)
				continue;
			SummaryContext context;
			context.items = &items;
			context.repository = names.StringAt(i);
			cache.GetPackageInfos(FillFromInfo, &context);
		}
	}
	std::sort(items.begin(), items.end(), UpdateComesBefore);
	return B_OK;
}


bool
ParseDownloadedPackage(const char* line, BString& name)
{
	// "  100% gcc-15.3.0_2026_10_11-2-x86_64.hpkg [128.4 MiB]"
	BString text(line);
	text.Trim();
	if (!text.StartsWith("100% ") || text.FindFirst(".hpkg") < 0)
		return false;
	text.Remove(0, 5);
	int32 dash = text.FindFirst('-');
	if (dash <= 0)
		return false;
	text.Truncate(dash);
	name = text;
	return true;
}


void
SaveUpdateState(int32 count)
{
	Settings state("updates");
	state.SetInt("count", count);
	state.SetInt("checked", static_cast<int32>(time(NULL)));
	state.Save();
}


int32
LoadUpdateCount(time_t* checked)
{
	Settings state("updates");
	state.Load();
	if (checked != NULL)
		*checked = state.GetInt("checked", 0);
	return state.GetInt("count", 0);
}


}	// namespace Nocturne
