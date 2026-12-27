/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// The folder operations of Nocturne Files in a folder of its own. MoveToTrash is not run: it
// would put a file in the Trash of the person who runs the test.

#include "FolderOperations.h"

#include <stdio.h>
#include <stdlib.h>

#include <Directory.h>
#include <File.h>
#include <Path.h>
#include <String.h>

#include "NocturneTest.h"


static entry_ref
RefOf(const BPath& folder, const char* name)
{
	BPath path(folder.Path(), name);
	entry_ref ref;
	get_ref_for_path(path.Path(), &ref);
	return ref;
}


static bool
Exists(const BPath& folder, const char* name)
{
	BPath path(folder.Path(), name);
	return BEntry(path.Path()).Exists();
}


static void
MakeFile(const BPath& folder, const char* name)
{
	BPath path(folder.Path(), name);
	BFile file(path.Path(), B_WRITE_ONLY | B_CREATE_FILE);
}


static void
TestCreateAndTaken(const BPath& folder)
{
	entry_ref parent = RefOf(folder, "");
	NOCTURNE_CHECK(!NameTaken(parent, "made"));
	NOCTURNE_CHECK(CreateFolder(parent, "made") == B_OK);
	NOCTURNE_CHECK(Exists(folder, "made"));
	NOCTURNE_CHECK(NameTaken(parent, "made"));
	// the folder that is there already is not made again
	NOCTURNE_CHECK(CreateFolder(parent, "made") != B_OK);
}


static void
TestRename(const BPath& folder)
{
	MakeFile(folder, "old");
	MakeFile(folder, "other");
	NOCTURNE_CHECK(RenameItem(RefOf(folder, "old"), "new") == B_OK);
	NOCTURNE_CHECK(!Exists(folder, "old"));
	NOCTURNE_CHECK(Exists(folder, "new"));
	// a name that is taken is not taken over
	NOCTURNE_CHECK(RenameItem(RefOf(folder, "new"), "other") == B_FILE_EXISTS);
	NOCTURNE_CHECK(Exists(folder, "new"));
	NOCTURNE_CHECK(Exists(folder, "other"));
}


static void
TestMove(const BPath& folder)
{
	MakeFile(folder, "item");
	NOCTURNE_CHECK(CreateFolder(RefOf(folder, ""), "box") == B_OK);

	NOCTURNE_CHECK(MoveIntoFolder(RefOf(folder, "item"), RefOf(folder, "box")) == B_OK);
	NOCTURNE_CHECK(!Exists(folder, "item"));
	BPath box(folder.Path(), "box");
	NOCTURNE_CHECK(Exists(box, "item"));

	// the name is taken in the folder
	MakeFile(folder, "item");
	NOCTURNE_CHECK(MoveIntoFolder(RefOf(folder, "item"), RefOf(folder, "box")) == B_FILE_EXISTS);
	NOCTURNE_CHECK(Exists(folder, "item"));

	// a folder into itself, and into a folder inside it
	NOCTURNE_CHECK(MoveIntoFolder(RefOf(folder, "box"), RefOf(folder, "box")) == B_BAD_VALUE);
	NOCTURNE_CHECK(CreateFolder(RefOf(folder, "box"), "deeper") == B_OK);
	NOCTURNE_CHECK(MoveIntoFolder(RefOf(folder, "box"), RefOf(box, "deeper")) == B_BAD_VALUE);
	NOCTURNE_CHECK(Exists(folder, "box"));

	// an item that is not there
	NOCTURNE_CHECK(MoveIntoFolder(RefOf(folder, "ghost"), RefOf(folder, "box")) != B_OK);
}


int
main()
{
	char pattern[] = "/tmp/nocturne-folder-test.XXXXXX";
	if (mkdtemp(pattern) == NULL) {
		printf("cannot make a folder to test in\n");
		return 1;
	}
	BPath folder(pattern);

	TestCreateAndTaken(folder);
	TestRename(folder);
	TestMove(folder);

	BString command("rm -rf '");
	command << pattern << "'";
	system(command.String());
	return NocturneTestResult();
}
