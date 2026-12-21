/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "Scanner.h"

#include <string.h>

#include <Directory.h>
#include <Entry.h>
#include <Message.h>
#include <Volume.h>

#include "NocturneLog.h"


static int
CompareSize(const Node* a, const Node* b)
{
	if (a->size == b->size)
		return a->name.ICompare(b->name);
	return a->size > b->size ? -1 : 1;
}


bool
IsProtectedPath(const BString& path)
{
	static const char* const kTrees[] = {"/boot/system", "/boot/home/config", "/boot/trash"};
	for (size_t i = 0; i < B_COUNT_OF(kTrees); i++) {
		if (path == kTrees[i] || path.StartsWith(BString(kTrees[i]) << "/"))
			return true;
	}
	return path == "/boot/home" || path == "/boot/home/Desktop";
}


Node::Node(const char* name, Node* parent, bool folder)
	:
	name(name),
	size(0),
	files(0),
	folder(folder),
	parent(parent),
	children(10)
{
}


BString
Node::Path() const
{
	if (parent == NULL)
		return name;
	BString path = parent->Path();
	if (!path.EndsWith("/"))
		path << "/";
	path << name;
	return path;
}


void
Node::Remove(Node* node)
{
	for (Node* above = this; above != NULL; above = above->parent) {
		above->size -= node->size;
		above->files -= node->folder ? node->files : 1;
	}
	children.RemoveItem(node);
}


Scan::Scan(const char* path, const BMessenger& target)
	:
	fPath(path),
	fTarget(target),
	fThread(-1),
	fCancel(0),
	fDone(0),
	fResult(NULL),
	fFiles(0),
	fBytes(0),
	fLastReport(0)
{
}


Scan::~Scan()
{
	atomic_set(&fCancel, 1);
	if (fThread >= 0) {
		status_t result;
		wait_for_thread(fThread, &result);
	}
	delete fResult;
}


status_t
Scan::Start()
{
	fThread = spawn_thread(_Run, "disk scan", B_LOW_PRIORITY, this);
	if (fThread < 0)
		return fThread;
	return resume_thread(fThread);
}


Node*
Scan::TakeResult()
{
	if (atomic_get(&fDone) == 0)
		return NULL;
	Node* result = fResult;
	fResult = NULL;
	return result;
}


int32
Scan::_Run(void* data)
{
	Scan* scan = static_cast<Scan*>(data);
	try {
		Node* root = new Node(scan->fPath, NULL, true);
		BEntry entry(scan->fPath);
		struct stat info;
		if (entry.GetStat(&info) == B_OK)
			scan->_Read(scan->fPath, root, info.st_dev, false);
		scan->fResult = root;
	} catch (...) {
		Nocturne::Log::Exception("disk scan");
	}
	atomic_set(&scan->fDone, 1);
	// with a time limit: the window may be waiting for this thread to end
	BMessage message(kMsgScanDone);
	message.AddPointer("scan", scan);
	scan->fTarget.SendMessage(&message, static_cast<BHandler*>(NULL), 500000);
	return 0;
}


void
Scan::_Read(const char* path, Node* folder, dev_t device, bool mounted)
{
	BDirectory directory(path);
	if (directory.InitCheck() != B_OK)
		return;
	_Report(path);

	BEntry entry;
	while (atomic_get(&fCancel) == 0 && directory.GetNextEntry(&entry) == B_OK) {
		struct stat info;
		char name[B_FILE_NAME_LENGTH];
		if (entry.GetStat(&info) != B_OK || entry.GetName(name) != B_OK)
			continue;

		bool isFolder = S_ISDIR(info.st_mode);
		bool otherVolume = info.st_dev != device;
		// packagefs is mounted over parts of the boot volume, and only the folders that shine
		// through it (they keep the boot volume's device) take up room there. Other volumes
		// are disks of their own.
		if (otherVolume && (mounted || !isFolder || BVolume(info.st_dev).Capacity() > 0))
			continue;

		Node* child = new Node(name, folder, isFolder);
		if (isFolder) {
			BString childPath(path);
			if (!childPath.EndsWith("/"))
				childPath << "/";
			childPath << name;
			_Read(childPath, child, device, otherVolume);
		} else {
			child->size = info.st_size;
			fFiles++;
			fBytes += info.st_size;
		}
		folder->size += child->size;
		folder->files += isFolder ? child->files : 1;
		folder->children.AddItem(child);
	}
	folder->children.SortItems(CompareSize);
}


void
Scan::_Report(const char* path)
{
	bigtime_t now = system_time();
	if (now - fLastReport < 200000)
		return;
	fLastReport = now;
	BMessage message(kMsgScanProgress);
	message.AddPointer("scan", this);
	message.AddString("path", path);
	message.AddInt32("files", fFiles);
	message.AddInt64("bytes", fBytes);
	fTarget.SendMessage(&message, static_cast<BHandler*>(NULL), 0);
}
