/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "FilesLogic.h"

#include <string.h>
#include <strings.h>
#include <time.h>

#include "NocturneFormat.h"


void
SplitPath(const char* path, std::vector<BString>& parts)
{
	parts.clear();
	BString part;
	for (const char* c = path; *c != '\0'; c++) {
		if (*c == '/') {
			if (part.Length() > 0)
				parts.push_back(part);
			part = "";
		} else
			part << *c;
	}
	if (part.Length() > 0)
		parts.push_back(part);
}


BString
JoinPath(const std::vector<BString>& parts, size_t count)
{
	BString path;
	for (size_t i = 0; i < count && i < parts.size(); i++)
		path << '/' << parts[i];
	if (path.Length() == 0)
		path = "/";
	return path;
}


BString
ParentPath(const char* path)
{
	std::vector<BString> parts;
	SplitPath(path, parts);
	if (parts.empty())
		return BString("/");
	return JoinPath(parts, parts.size() - 1);
}


bool
IsInside(const char* path, const char* folder)
{
	std::vector<BString> pathParts;
	std::vector<BString> folderParts;
	SplitPath(path, pathParts);
	SplitPath(folder, folderParts);
	if (folderParts.size() > pathParts.size())
		return false;
	for (size_t i = 0; i < folderParts.size(); i++) {
		if (pathParts[i] != folderParts[i])
			return false;
	}
	return true;
}


bool
NameBefore(const char* first, const char* second)
{
	int result = strcasecmp(first, second);
	if (result != 0)
		return result < 0;
	return strcmp(first, second) < 0;
}


BString
FormatDate(time_t when)
{
	struct tm local;
	char buffer[64];
	if (localtime_r(&when, &local) == NULL
		|| strftime(buffer, sizeof(buffer), "%b %d, %Y", &local) == 0)
		return BString("-");
	return BString(buffer);
}


BString
SummaryText(int32 items, int32 selected, off_t selectedBytes)
{
	BString text;
	text << items << (items == 1 ? " item" : " items");
	if (selected > 0) {
		text << ", " << selected << " selected";
		if (selectedBytes > 0)
			text << " (" << Nocturne::FormatBytes(static_cast<double>(selectedBytes)) << ")";
	}
	return text;
}


BString
FreeName(const char* base, bool (*taken)(const char* name, void* context), void* context)
{
	BString name(base);
	for (int32 number = 2; taken(name.String(), context); number++) {
		name = base;
		name << ' ' << number;
	}
	return name;
}


void
AddRecent(std::vector<BString>& list, const char* path, size_t maximum)
{
	for (size_t i = 0; i < list.size(); i++) {
		if (list[i] == path) {
			list.erase(list.begin() + i);
			break;
		}
	}
	list.insert(list.begin(), BString(path));
	if (list.size() > maximum)
		list.resize(maximum);
}


void
SplitList(const char* text, std::vector<BString>& items)
{
	items.clear();
	BString all(text);
	int32 start = 0;
	while (start < all.Length()) {
		int32 end = all.FindFirst('\t', start);
		if (end < 0)
			end = all.Length();
		BString item;
		all.CopyInto(item, start, end - start);
		start = end + 1;
		if (item.Length() > 0)
			items.push_back(item);
	}
}


BString
JoinList(const std::vector<BString>& items)
{
	BString text;
	for (size_t i = 0; i < items.size(); i++) {
		if (i > 0)
			text << '\t';
		text << items[i];
	}
	return text;
}
