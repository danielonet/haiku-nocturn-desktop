/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NetworkFiles.h"

#include <vector>

#include <Directory.h>
#include <File.h>
#include <FindDirectory.h>
#include <Message.h>
#include <Messenger.h>
#include <Path.h>
#include <String.h>
#include <SupportDefs.h>

#include "NetworkDefs.h"


BString
ReadWholeFile(const char* path)
{
	BString content;
	BFile file(path, B_READ_ONLY);
	if (file.InitCheck() != B_OK)
		return content;
	off_t size = 0;
	file.GetSize(&size);
	if (size <= 0 || size > 1024 * 1024)
		return content;
	char* buffer = content.LockBuffer(size);
	ssize_t read = file.Read(buffer, size);
	content.UnlockBuffer(read > 0 ? read : 0);
	return content;
}


// Haiku keeps its network settings in the system settings folder, and net_server watches the
// files there: writing them is how changes are applied.
BString
SettingsFile(const char* leaf)
{
	BPath path;
	find_directory(B_SYSTEM_SETTINGS_DIRECTORY, &path, true);
	path.Append("network");
	create_directory(path.Path(), 0755);
	path.Append(leaf);
	return BString(path.Path());
}


status_t
WriteWholeFile(const char* path, const BString& text)
{
	BFile file(path, B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	status_t status = file.InitCheck();
	if (status != B_OK)
		return status;
	ssize_t written = file.Write(text.String(), text.Length());
	return written == text.Length() ? B_OK : B_ERROR;
}


// The name servers and search domain from Haiku's resolv.conf.
void
ReadDnsServers(std::vector<BString>& servers, BString& domain)
{
	BString content = ReadWholeFile("/boot/system/settings/network/resolv.conf");
	int32 start = 0;
	while (start < content.Length()) {
		int32 end = content.FindFirst('\n', start);
		if (end < 0)
			end = content.Length();
		BString line;
		content.CopyInto(line, start, end - start);
		line.Trim();
		start = end + 1;
		if (line.StartsWith("nameserver")) {
			line.Remove(0, 10);
			line.Trim();
			if (line.Length() > 0)
				servers.push_back(line);
		} else if (line.StartsWith("domain") || line.StartsWith("search")) {
			line.Remove(0, 6);
			line.Trim();
			if (domain.Length() == 0)
				domain = line;
		}
	}
}


status_t
SaveHostName(const BString& name)
{
	BString text(name);
	text << "\n";
	status_t status = WriteWholeFile(SettingsFile("hostname").String(), text);
	if (status == B_OK)
		sethostname(name.String(), name.Length());
	return status;
}


status_t
SaveDns(const std::vector<BString>& servers, const BString& domain)
{
	BMessage message(kMsgConfigureResolver);
	for (size_t i = 0; i < servers.size(); i++)
		message.AddString("nameserver", servers[i]);
	if (domain.Length() > 0)
		message.AddString("domain", domain);
	BMessenger server(kNetServerSignature);
	if (!server.IsValid())
		return B_NAME_NOT_FOUND;
	BMessage reply;
	status_t status = server.SendMessage(&message, &reply, 3000000, 3000000);
	if (status != B_OK)
		return status;
	int32 result = B_OK;
	reply.FindInt32("status", &result);
	return result;
}
