/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NetworkText.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

#include <String.h>
#include <SupportDefs.h>
#include <arpa/inet.h>
#include <netinet/in.h>


BString
TrimmedFirstLine(const BString& text)
{
	BString line = text;
	int32 end = line.FindFirst('\n');
	if (end >= 0)
		line.Truncate(end);
	line.Trim();
	return line;
}


void
SplitLines(const BString& text, std::vector<BString>& lines)
{
	int32 start = 0;
	while (start < text.Length()) {
		int32 end = text.FindFirst('\n', start);
		if (end < 0)
			end = text.Length();
		BString line;
		text.CopyInto(line, start, end - start);
		lines.push_back(line);
		start = end + 1;
	}
}


BString
JoinLines(const std::vector<BString>& lines)
{
	BString text;
	for (size_t i = 0; i < lines.size(); i++)
		text << lines[i] << "\n";
	return text;
}


BString
Trimmed(const BString& text)
{
	BString copy = text;
	copy.Trim();
	return copy;
}


int32
CountChar(const BString& text, char c)
{
	int32 count = 0;
	for (int32 i = 0; i < text.Length(); i++)
		if (text.ByteAt(i) == c)
			count++;
	return count;
}


bool
IsIPv4(const BString& text)
{
	in_addr address;
	return text.Length() > 0 && inet_pton(AF_INET, text.String(), &address) == 1;
}


// "24" or "255.255.255.0": the mask in dotted form.
BString
MaskFromText(const BString& text)
{
	if (IsIPv4(text))
		return text;
	// only digits make a prefix length; "abc" is not 0
	if (text.Length() == 0 || text.FindFirst(' ') >= 0 || strspn(text.String(), "0123456789")
			!= static_cast<size_t>(text.Length()))
		return BString();
	int32 prefix = atoi(text.String());
	if (prefix > 32)
		return BString();
	uint32 mask = prefix == 0 ? 0 : (0xffffffffU << (32 - prefix));
	char buffer[32];
	snprintf(buffer, sizeof(buffer), "%u.%u.%u.%u", (mask >> 24) & 255, (mask >> 16) & 255,
		(mask >> 8) & 255, mask & 255);
	return BString(buffer);
}
