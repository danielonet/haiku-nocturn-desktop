/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Checks the parts of Files that need no window: paths, names, the order of the items and the
// status line. `make test`, then ./FilesTest.


#include <string.h>

#include <vector>

#include "FilesLogic.h"
#include "FolderListing.h"
#include "NocturneTest.h"


static FileItem
MakeItem(const char* name, bool isDirectory, off_t size, time_t modified, const char* type)
{
	FileItem item;
	item.name = name;
	item.isDirectory = isDirectory;
	item.size = size;
	item.modified = modified;
	item.type = type;
	return item;
}


static bool
IsTaken(const char* name, void* context)
{
	const char* const* names = static_cast<const char* const*>(context);
	for (int32 i = 0; names[i] != NULL; i++) {
		if (strcmp(names[i], name) == 0)
			return true;
	}
	return false;
}


static void
TestPaths()
{
	std::vector<BString> parts;
	SplitPath("/boot/home/Documents", parts);
	NOCTURNE_CHECK(parts.size() == 3);
	NOCTURNE_CHECK_STRING(parts[0].String(), "boot");
	NOCTURNE_CHECK_STRING(parts[2].String(), "Documents");

	SplitPath("/", parts);
	NOCTURNE_CHECK(parts.empty());
	SplitPath("//boot//home/", parts);
	NOCTURNE_CHECK(parts.size() == 2);

	SplitPath("/boot/home/Documents", parts);
	NOCTURNE_CHECK_STRING(JoinPath(parts, 2).String(), "/boot/home");
	NOCTURNE_CHECK_STRING(JoinPath(parts, 0).String(), "/");
	NOCTURNE_CHECK_STRING(JoinPath(parts, 9).String(), "/boot/home/Documents");

	NOCTURNE_CHECK_STRING(ParentPath("/boot/home").String(), "/boot");
	NOCTURNE_CHECK_STRING(ParentPath("/boot").String(), "/");
	NOCTURNE_CHECK_STRING(ParentPath("/").String(), "/");

	NOCTURNE_CHECK(IsInside("/boot/home/Documents", "/boot/home"));
	NOCTURNE_CHECK(IsInside("/boot/home", "/boot/home"));
	NOCTURNE_CHECK(!IsInside("/boot/homework", "/boot/home"));
	NOCTURNE_CHECK(!IsInside("/boot", "/boot/home"));
	NOCTURNE_CHECK(IsInside("/boot/home", "/"));
}


static void
TestNames()
{
	NOCTURNE_CHECK(NameBefore("apple", "Banana"));
	NOCTURNE_CHECK(!NameBefore("Banana", "apple"));
	NOCTURNE_CHECK(!NameBefore("same", "same"));
	// letters of either case sit together, upper case first on a tie
	NOCTURNE_CHECK(NameBefore("File", "file"));

	const char* none[] = {NULL};
	NOCTURNE_CHECK_STRING(FreeName("New folder", IsTaken, none).String(), "New folder");
	const char* some[] = {"New folder", "New folder 2", NULL};
	NOCTURNE_CHECK_STRING(FreeName("New folder", IsTaken, some).String(), "New folder 3");
}


static void
TestSummary()
{
	NOCTURNE_CHECK_STRING(SummaryText(1, 0, 0).String(), "1 item");
	NOCTURNE_CHECK_STRING(SummaryText(24, 0, 0).String(), "24 items");
	NOCTURNE_CHECK_STRING(SummaryText(24, 4, 0).String(), "24 items, 4 selected");
	NOCTURNE_CHECK_STRING(SummaryText(24, 2, 2048).String(), "24 items, 2 selected (2.0 KiB)");
	NOCTURNE_CHECK(FormatDate(0).Length() > 0);
}


static void
TestSort()
{
	std::vector<FileItem> items;
	items.push_back(MakeItem("zeta.txt", false, 10, 300, "text/plain"));
	items.push_back(MakeItem("Alpha", true, 0, 100, "application/x-vnd.Be-directory"));
	items.push_back(MakeItem("beta.png", false, 500, 100, "image/png"));
	items.push_back(MakeItem("alpha.txt", false, 30, 200, "text/plain"));
	items.push_back(MakeItem("Zoo", true, 0, 400, "application/x-vnd.Be-directory"));

	SortItems(items, kSortByName, false);
	NOCTURNE_CHECK_STRING(items[0].name.String(), "Alpha");
	NOCTURNE_CHECK_STRING(items[1].name.String(), "Zoo");
	NOCTURNE_CHECK_STRING(items[2].name.String(), "alpha.txt");
	NOCTURNE_CHECK_STRING(items[4].name.String(), "zeta.txt");

	// a reversed order still keeps the folders first
	SortItems(items, kSortByName, true);
	NOCTURNE_CHECK_STRING(items[0].name.String(), "Zoo");
	NOCTURNE_CHECK_STRING(items[2].name.String(), "zeta.txt");
	NOCTURNE_CHECK_STRING(items[4].name.String(), "alpha.txt");

	SortItems(items, kSortBySize, false);
	NOCTURNE_CHECK_STRING(items[2].name.String(), "zeta.txt");
	NOCTURNE_CHECK_STRING(items[4].name.String(), "beta.png");

	SortItems(items, kSortByModified, true);
	NOCTURNE_CHECK_STRING(items[2].name.String(), "zeta.txt");

	SortItems(items, kSortByType, false);
	NOCTURNE_CHECK_STRING(items[2].name.String(), "beta.png");
}


static void
TestRecent()
{
	std::vector<BString> list;
	AddRecent(list, "/a", 3);
	AddRecent(list, "/b", 3);
	AddRecent(list, "/c", 3);
	NOCTURNE_CHECK_STRING(list[0].String(), "/c");

	// the oldest falls off at the end
	AddRecent(list, "/d", 3);
	NOCTURNE_CHECK(list.size() == 3);
	NOCTURNE_CHECK_STRING(list[2].String(), "/b");

	// an item opened again moves to the front and is there once
	AddRecent(list, "/b", 3);
	NOCTURNE_CHECK(list.size() == 3);
	NOCTURNE_CHECK_STRING(list[0].String(), "/b");
	NOCTURNE_CHECK_STRING(list[1].String(), "/d");
}


static void
TestList()
{
	std::vector<BString> items;
	SplitList("/a b\t/c\t\t/d", items);
	NOCTURNE_CHECK(items.size() == 3);
	NOCTURNE_CHECK_STRING(items[0].String(), "/a b");
	NOCTURNE_CHECK_STRING(JoinList(items).String(), "/a b\t/c\t/d");
	SplitList("", items);
	NOCTURNE_CHECK(items.empty());
}


int
main()
{
	TestPaths();
	TestRecent();
	TestList();
	TestNames();
	TestSummary();
	TestSort();
	return NocturneTestResult();
}
