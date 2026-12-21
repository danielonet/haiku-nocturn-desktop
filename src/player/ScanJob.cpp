/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "ScanJob.h"

#include <string.h>

#include <Directory.h>
#include <Entry.h>
#include <Message.h>
#include <Node.h>
#include <Path.h>
#include <String.h>
#include <SupportDefs.h>

#include "PlayerDefs.h"
#include "PlayerLibrary.h"


static void
ReadString(BNode& node, const char* name, BString& value)
{
	char buffer[512];
	ssize_t length = node.ReadAttr(name, B_STRING_TYPE, 0, buffer, sizeof(buffer) - 1);
	if (length > 0) {
		buffer[length] = '\0';
		value = buffer;
	}
}


static bool
IsAudioFile(BNode& node, const char* name)
{
	char type[B_MIME_TYPE_LENGTH];
	ssize_t length = node.ReadAttr("BEOS:TYPE", B_MIME_STRING_TYPE, 0, type, sizeof(type) - 1);
	if (length > 0) {
		type[length] = '\0';
		return strncmp(type, "audio/", 6) == 0;
	}
	// a file that was never typed is judged by its extension
	return HasAudioExtension(name);
}


// The queries cannot be used here: Haiku does not index the file type on every system. The
// music folders are walked instead.
static void
ScanFolder(BDirectory& directory, BMessage& found, int32 depth)
{
	entry_ref ref;
	while (directory.GetNextRef(&ref) == B_OK) {
		BEntry entry(&ref, true);
		if (entry.IsDirectory()) {
			BDirectory child(&entry);
			if (depth < 8 && child.InitCheck() == B_OK)
				ScanFolder(child, found, depth + 1);
			continue;
		}
		BNode node(&ref);
		if (node.InitCheck() != B_OK || !IsAudioFile(node, ref.name))
			continue;
		BPath path(&ref);
		if (path.InitCheck() != B_OK)
			continue;

		BString title;
		BString artist;
		BString album;
		ReadString(node, "Media:Title", title);
		ReadString(node, "Media:Artist", artist);
		ReadString(node, "Media:Album", album);
		if (title.Length() == 0)
			ReadString(node, "Audio:Title", title);
		if (artist.Length() == 0)
			ReadString(node, "Audio:Artist", artist);
		if (album.Length() == 0)
			ReadString(node, "Audio:Album", album);
		if (title.Length() == 0)
			title = ref.name;
		int32 number = 0;
		node.ReadAttr("Media:Track", B_INT32_TYPE, 0, &number, sizeof(number));
		found.AddString("path", path.Path());
		found.AddString("title", title);
		found.AddString("artist", artist);
		found.AddString("album", album);
		found.AddInt32("number", number);
	}
}


int32
ScanThread(void* data)
{
	ScanJob* job = static_cast<ScanJob*>(data);
	BMessage found(kMsgScanned);
	for (size_t i = 0; i < job->folders.size(); i++) {
		BDirectory directory(job->folders[i].String());
		if (directory.InitCheck() == B_OK)
			ScanFolder(directory, found, 0);
	}
	job->target.SendMessage(&found);
	delete job;
	return 0;
}
