/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NocturneFileIconTable.h"


namespace Nocturne {


namespace {

// The lines of a text, without the line ends (a Windows line end too), in order.
void
SplitLines(const char* text, std::vector<BString>& lines)
{
	BString rest(text);
	while (rest.Length() > 0) {
		int32 end = rest.FindFirst('\n');
		BString line;
		if (end < 0) {
			line = rest;
			rest = "";
		} else {
			rest.CopyInto(line, 0, end);
			rest.Remove(0, end + 1);
		}
		line.RemoveAll("\r");
		lines.push_back(line);
	}
}

}	// namespace


void
ParseFileIconTable(const char* text, std::vector<FileIconEntry>& entries)
{
	std::vector<BString> lines;
	SplitLines(text, lines);
	for (size_t i = 0; i < lines.size(); i++) {
		int32 tab = lines[i].FindFirst('\t');
		if (tab <= 0)
			continue;
		FileIconEntry entry;
		lines[i].CopyInto(entry.type, 0, tab);
		lines[i].CopyInto(entry.name, tab + 1, lines[i].Length() - tab - 1);
		entries.push_back(entry);
	}
}


void
ParseTypeList(const char* text, std::vector<BString>& types)
{
	std::vector<BString> lines;
	SplitLines(text, lines);
	for (size_t i = 0; i < lines.size(); i++) {
		if (lines[i].Length() > 0)
			types.push_back(lines[i]);
	}
}


BString
FileNameForType(const BString& type)
{
	BString name(type);
	name.ReplaceAll('/', '_');
	return name;
}


BString
HvifFileName(const BString& base)
{
	BString name(base);
	name << ".hvif";
	return name;
}


}	// namespace Nocturne
