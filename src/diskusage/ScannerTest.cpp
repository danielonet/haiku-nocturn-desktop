/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Reads a small folder tree with the disk scanner and checks the sizes, the order and the
// protected paths: `make test`, then ./ScannerTest. It needs to run on Haiku.


#include "Scanner.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include <Looper.h>

#include "NocturneTest.h"


static void
WriteFile(const BString& path, int32 size)
{
	FILE* file = fopen(path.String(), "w");
	for (int32 i = 0; i < size; i++)
		fputc('x', file);
	fclose(file);
}


// root/a (1000 bytes), root/sub/b (3000), root/sub/c (500), root/empty (a folder)
static BString
MakeTree()
{
	char pattern[] = "/tmp/nocturne-scan-XXXXXX";
	BString root(mkdtemp(pattern));
	BString sub = BString(root) << "/sub";
	mkdir(sub.String(), 0755);
	mkdir((BString(root) << "/empty").String(), 0755);
	WriteFile(BString(root) << "/a", 1000);
	WriteFile(BString(sub) << "/b", 3000);
	WriteFile(BString(sub) << "/c", 500);
	return root;
}


static void
RemoveTree(const BString& root)
{
	unlink((BString(root) << "/sub/b").String());
	unlink((BString(root) << "/sub/c").String());
	unlink((BString(root) << "/a").String());
	rmdir((BString(root) << "/sub").String());
	rmdir((BString(root) << "/empty").String());
	rmdir(root.String());
}


static Node*
ScanFolder(BLooper* looper, const BString& path)
{
	Scan scan(path.String(), BMessenger(NULL, looper));
	if (scan.Start() != B_OK)
		return NULL;
	for (int32 i = 0; i < 200; i++) {
		Node* result = scan.TakeResult();
		if (result != NULL)
			return result;
		snooze(50000);
	}
	return NULL;
}


static void
TestScan(BLooper* looper)
{
	BString path = MakeTree();
	Node* root = ScanFolder(looper, path);
	NOCTURNE_CHECK(root != NULL);
	if (root == NULL) {
		RemoveTree(path);
		return;
	}

	NOCTURNE_CHECK(root->folder);
	NOCTURNE_CHECK(root->parent == NULL);
	NOCTURNE_CHECK(root->size == 4500);
	NOCTURNE_CHECK(root->files == 3);
	NOCTURNE_CHECK(root->children.CountItems() == 3);
	NOCTURNE_CHECK_STRING(root->Path().String(), path.String());

	// the largest comes first
	Node* sub = root->children.ItemAt(0);
	NOCTURNE_CHECK_STRING(sub->name.String(), "sub");
	NOCTURNE_CHECK(sub->folder);
	NOCTURNE_CHECK(sub->size == 3500);
	NOCTURNE_CHECK(sub->files == 2);
	NOCTURNE_CHECK_STRING(root->children.ItemAt(1)->name.String(), "a");
	NOCTURNE_CHECK_STRING(root->children.ItemAt(2)->name.String(), "empty");
	NOCTURNE_CHECK(root->children.ItemAt(2)->size == 0);
	NOCTURNE_CHECK(!root->children.ItemAt(1)->folder);

	NOCTURNE_CHECK_STRING(sub->children.ItemAt(0)->name.String(), "b");
	NOCTURNE_CHECK_STRING(sub->children.ItemAt(0)->Path().String(),
		(BString(path) << "/sub/b").String());

	// taking a file out takes its size off every folder above it
	sub->Remove(sub->children.ItemAt(0));
	NOCTURNE_CHECK(sub->size == 500);
	NOCTURNE_CHECK(sub->files == 1);
	NOCTURNE_CHECK(root->size == 1500);
	NOCTURNE_CHECK(root->files == 2);

	// and so does taking out a folder
	root->Remove(sub);
	NOCTURNE_CHECK(root->size == 1000);
	NOCTURNE_CHECK(root->files == 1);
	NOCTURNE_CHECK(root->children.CountItems() == 2);

	delete root;
	RemoveTree(path);
}


static void
TestPaths()
{
	// the path of the root of a disk does not get a second slash
	Node root("/", NULL, true);
	Node child("boot", &root, true);
	Node leaf("file", &child, false);
	NOCTURNE_CHECK_STRING(root.Path().String(), "/");
	NOCTURNE_CHECK_STRING(child.Path().String(), "/boot");
	NOCTURNE_CHECK_STRING(leaf.Path().String(), "/boot/file");
}


static void
TestMissingFolder(BLooper* looper)
{
	Node* root = ScanFolder(looper, "/tmp/nocturne-no-such-folder");
	NOCTURNE_CHECK(root != NULL);
	if (root != NULL) {
		NOCTURNE_CHECK(root->size == 0);
		NOCTURNE_CHECK(root->children.CountItems() == 0);
		delete root;
	}
}


static void
TestCancel(BLooper* looper)
{
	// ending a scan that has hardly begun must not hang or crash
	Scan scan("/boot/system", BMessenger(NULL, looper));
	NOCTURNE_CHECK(scan.Start() == B_OK);
}


static void
TestProtectedPaths()
{
	NOCTURNE_CHECK(IsProtectedPath("/boot/system"));
	NOCTURNE_CHECK(IsProtectedPath("/boot/system/lib"));
	NOCTURNE_CHECK(IsProtectedPath("/boot/home/config"));
	NOCTURNE_CHECK(IsProtectedPath("/boot/home/config/settings/Nocturne"));
	NOCTURNE_CHECK(IsProtectedPath("/boot/trash"));
	NOCTURNE_CHECK(IsProtectedPath("/boot/home"));
	NOCTURNE_CHECK(IsProtectedPath("/boot/home/Desktop"));

	// a folder whose name only starts like a protected one is not protected
	NOCTURNE_CHECK(!IsProtectedPath("/boot/systemfiles"));
	NOCTURNE_CHECK(!IsProtectedPath("/boot/home/configuration"));
	NOCTURNE_CHECK(!IsProtectedPath("/boot/home/Documents"));
	NOCTURNE_CHECK(!IsProtectedPath("/boot/home/Desktop/stuff"));
	NOCTURNE_CHECK(!IsProtectedPath("/boot"));
	NOCTURNE_CHECK(!IsProtectedPath(""));
}


int
main()
{
	BLooper* looper = new BLooper("scan target");
	looper->Run();

	TestScan(looper);
	TestPaths();
	TestMissingFolder(looper);
	TestCancel(looper);
	TestProtectedPaths();

	looper->Lock();
	looper->Quit();
	return NocturneTestResult();
}
