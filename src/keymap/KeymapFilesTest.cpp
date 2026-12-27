/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// The reading and writing of key map files, in a folder of its own. The parts that need the
// system folders (the lists, "keymap -l") are not run here.

#include "KeymapFiles.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <Path.h>
#include <String.h>

#include "NocturneTest.h"


static void
TestWriteAndRead(const BPath& folder)
{
	BPath path(folder.Path(), "keymap");
	std::vector<char> data;
	for (int i = 0; i < 1000; i++)
		data.push_back(static_cast<char>(i * 7));

	NOCTURNE_CHECK(WriteFileBytes(path.Path(), data) == B_OK);
	std::vector<char> back;
	NOCTURNE_CHECK(ReadFileBytes(path.Path(), back) == B_OK);
	NOCTURNE_CHECK(back == data);

	// writing again replaces the file, it does not append
	std::vector<char> shorter(data.begin(), data.begin() + 10);
	NOCTURNE_CHECK(WriteFileBytes(path.Path(), shorter) == B_OK);
	NOCTURNE_CHECK(ReadFileBytes(path.Path(), back) == B_OK);
	NOCTURNE_CHECK(back == shorter);
}


static void
TestReadErrors(const BPath& folder)
{
	std::vector<char> data(5, 'x');

	// a file that is not there: an error, and nothing left in the data
	BPath missing(folder.Path(), "missing");
	NOCTURNE_CHECK(ReadFileBytes(missing.Path(), data) != B_OK);
	NOCTURNE_CHECK(data.empty());

	// an empty file is not a key map
	BPath empty(folder.Path(), "empty");
	NOCTURNE_CHECK(WriteFileBytes(empty.Path(), std::vector<char>()) == B_OK);
	NOCTURNE_CHECK(ReadFileBytes(empty.Path(), data) == B_BAD_VALUE);
	NOCTURNE_CHECK(data.empty());

	// a key map is a few kilobytes: 64 KiB is the most, one more byte is too much
	BPath limit(folder.Path(), "limit");
	NOCTURNE_CHECK(WriteFileBytes(limit.Path(), std::vector<char>(65536, 'a')) == B_OK);
	NOCTURNE_CHECK(ReadFileBytes(limit.Path(), data) == B_OK);
	NOCTURNE_CHECK(data.size() == 65536);
	BPath large(folder.Path(), "large");
	NOCTURNE_CHECK(WriteFileBytes(large.Path(), std::vector<char>(65537, 'a')) == B_OK);
	NOCTURNE_CHECK(ReadFileBytes(large.Path(), data) == B_BAD_VALUE);
	NOCTURNE_CHECK(data.empty());

	// a folder that is not there cannot be written to
	BPath nowhere(folder.Path(), "no/such/folder/file");
	NOCTURNE_CHECK(WriteFileBytes(nowhere.Path(), std::vector<char>(3, 'a')) != B_OK);
}


int
main()
{
	char pattern[] = "/tmp/nocturne-keymap-test.XXXXXX";
	if (mkdtemp(pattern) == NULL) {
		printf("cannot make a folder to test in\n");
		return 1;
	}
	BPath folder(pattern);

	TestWriteAndRead(folder);
	TestReadErrors(folder);

	BString command("rm -rf '");
	command << pattern << "'";
	system(command.String());
	return NocturneTestResult();
}
