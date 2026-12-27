/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NocturneFileIconTable.h"

#include "NocturneTest.h"

using namespace Nocturne;


static void
TestTable()
{
	std::vector<FileIconEntry> entries;
	ParseFileIconTable("application/x-vnd.Be-directory\tfolder\ntext/plain\ttext\n", entries);
	NOCTURNE_CHECK(entries.size() == 2);
	NOCTURNE_CHECK_STRING(entries[0].type.String(), "application/x-vnd.Be-directory");
	NOCTURNE_CHECK_STRING(entries[0].name.String(), "folder");
	NOCTURNE_CHECK_STRING(entries[1].type.String(), "text/plain");
	NOCTURNE_CHECK_STRING(entries[1].name.String(), "text");

	// no line end at the end, a Windows line end, a line without a tab, a tab first, an empty line
	entries.clear();
	ParseFileIconTable("a/b\tone\r\nno tab here\n\n\tnameless\nc/d\ttwo", entries);
	NOCTURNE_CHECK(entries.size() == 2);
	NOCTURNE_CHECK_STRING(entries[0].type.String(), "a/b");
	NOCTURNE_CHECK_STRING(entries[0].name.String(), "one");
	NOCTURNE_CHECK_STRING(entries[1].type.String(), "c/d");
	NOCTURNE_CHECK_STRING(entries[1].name.String(), "two");

	// a type with nothing after the tab has an empty name; the second tab belongs to the name
	entries.clear();
	ParseFileIconTable("x/y\t\nz/w\tone\ttwo\n", entries);
	NOCTURNE_CHECK(entries.size() == 2);
	NOCTURNE_CHECK_STRING(entries[0].name.String(), "");
	NOCTURNE_CHECK_STRING(entries[1].name.String(), "one\ttwo");

	entries.clear();
	ParseFileIconTable("", entries);
	NOCTURNE_CHECK(entries.empty());
}


static void
TestTypeList()
{
	std::vector<BString> types;
	ParseTypeList("text/plain\napplication/pdf\n", types);
	NOCTURNE_CHECK(types.size() == 2);
	NOCTURNE_CHECK_STRING(types[0].String(), "text/plain");
	NOCTURNE_CHECK_STRING(types[1].String(), "application/pdf");

	types.clear();
	ParseTypeList("one\r\n\n\ntwo", types);
	NOCTURNE_CHECK(types.size() == 2);
	NOCTURNE_CHECK_STRING(types[0].String(), "one");
	NOCTURNE_CHECK_STRING(types[1].String(), "two");

	types.clear();
	ParseTypeList("", types);
	NOCTURNE_CHECK(types.empty());
}


static void
TestNames()
{
	NOCTURNE_CHECK_STRING(FileNameForType("text/x-source-code").String(), "text_x-source-code");
	NOCTURNE_CHECK_STRING(FileNameForType("application/x-vnd.Be-directory").String(),
		"application_x-vnd.Be-directory");
	NOCTURNE_CHECK_STRING(FileNameForType("text").String(), "text");
	NOCTURNE_CHECK_STRING(HvifFileName("folder").String(), "folder.hvif");
	NOCTURNE_CHECK_STRING(HvifFileName(FileNameForType("image/png")).String(), "image_png.hvif");
}


int
main()
{
	TestTable();
	TestTypeList();
	TestNames();
	return NocturneTestResult();
}
