/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "FolderListing.h"

#include <string.h>

#include <algorithm>
#include <map>

#include <Directory.h>
#include <MimeType.h>
#include <Node.h>
#include <NodeInfo.h>

#include "FilesLogic.h"


static const char* const kDirectoryType = "application/x-vnd.Be-directory";


status_t
ReadFolder(const entry_ref& folder, bool showHidden, std::vector<FileItem>& items)
{
	items.clear();
	BDirectory directory(&folder);
	status_t status = directory.InitCheck();
	if (status != B_OK)
		return status;

	for (;;) {
		BEntry entry;
		if (directory.GetNextEntry(&entry, false) != B_OK)
			break;
		FileItem item;
		if (entry.GetRef(&item.ref) != B_OK)
			continue;
		item.name = item.ref.name;
		if (!showHidden && item.name.ByteAt(0) == '.')
			continue;

		// follow a link to see what it points to, but keep the link's own entry
		BEntry target(&item.ref, true);
		struct stat stat;
		if (target.GetStat(&stat) != B_OK && entry.GetStat(&stat) != B_OK)
			continue;
		item.isDirectory = S_ISDIR(stat.st_mode);
		item.size = item.isDirectory ? 0 : stat.st_size;
		item.modified = stat.st_mtime;

		if (item.isDirectory)
			item.type = kDirectoryType;
		else {
			char type[B_MIME_TYPE_LENGTH];
			type[0] = '\0';
			BNode node(&item.ref);
			BNodeInfo info(&node);
			if (info.GetType(type) == B_OK)
				item.type = type;
		}
		items.push_back(item);
	}
	return B_OK;
}


namespace {

struct ItemOrder {
	SortKey	key;
	bool	reverse;

	bool
	operator()(const FileItem& first, const FileItem& second) const
	{
		if (first.isDirectory != second.isDirectory)
			return first.isDirectory;

		int result = 0;
		switch (key) {
			case kSortBySize:
				result = first.size < second.size ? -1 : (first.size > second.size ? 1 : 0);
				break;
			case kSortByModified:
				result = first.modified < second.modified
					? -1 : (first.modified > second.modified ? 1 : 0);
				break;
			case kSortByType:
				result = strcasecmp(first.type.String(), second.type.String());
				break;
			case kSortByName:
				break;
		}
		if (result != 0)
			return reverse ? result > 0 : result < 0;
		if (key == kSortByName && reverse)
			return NameBefore(second.name.String(), first.name.String());
		return NameBefore(first.name.String(), second.name.String());
	}
};

}	// namespace


void
SortItems(std::vector<FileItem>& items, SortKey key, bool reverse)
{
	ItemOrder order = {key, reverse};
	std::stable_sort(items.begin(), items.end(), order);
}


BString
TypeDescription(const char* mimeType)
{
	static std::map<BString, BString> sCache;
	if (mimeType == NULL || mimeType[0] == '\0')
		return BString("File");

	std::map<BString, BString>::const_iterator found = sCache.find(BString(mimeType));
	if (found != sCache.end())
		return found->second;

	char description[B_MIME_TYPE_LENGTH];
	BString text;
	if (strcmp(mimeType, kDirectoryType) == 0)
		text = "Folder";
	else if (BMimeType(mimeType).GetShortDescription(description) == B_OK
		&& description[0] != '\0')
		text = description;
	else
		text = mimeType;
	sCache[BString(mimeType)] = text;
	return text;
}
