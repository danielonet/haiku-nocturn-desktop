/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NetworkCardText.h"

#include "NocturneFormat.h"

using namespace Nocturne;


InterfaceState
InterfaceStateOf(bool up, bool link, bool loopback)
{
	if (!up)
		return kInterfaceDown;
	return (link || loopback) ? kInterfaceUp : kInterfaceNoLink;
}


const char*
InterfaceStateText(InterfaceState state)
{
	switch (state) {
		case kInterfaceDown:
			return "Down";
		case kInterfaceUp:
			return "Up";
		case kInterfaceNoLink:
			return "No link";
	}
	return "Down";
}


const char*
InterfaceKindText(bool loopback, bool wireless)
{
	return loopback ? "Loopback" : (wireless ? "Wi-Fi" : "Ethernet");
}


BString
InterfaceTitle(const BString& name, bool loopback)
{
	static const char* const kPrefix = "/dev/net/";
	if (loopback || !name.StartsWith(kPrefix))
		return name;
	BString title;
	name.CopyInto(title, 9, name.Length() - 9);
	return title;
}


bool
InterfaceAddressText(const BString& address, int32 prefixLength, BString& text)
{
	if (address.Length() == 0 || address == "0.0.0.0" || address == "::")
		return false;
	text = address;
	if (prefixLength > 0)
		text << "/" << prefixLength;
	return true;
}


BString
JoinList(const std::vector<BString>& items, const char* separator)
{
	BString joined;
	for (size_t i = 0; i < items.size(); i++) {
		if (i > 0)
			joined << separator;
		joined << items[i];
	}
	return joined;
}


BString
WifiConnectionText(const char* name, int32 signal)
{
	BString line(name);
	line << ", signal " << signal << " %";
	return line;
}


BString
TrafficText(double received, double sent)
{
	BString traffic;
	traffic << FormatBytes(received) << " received, " << FormatBytes(sent) << " sent";
	return traffic;
}


void
ParseHostsFile(const BString& content, size_t limit, std::vector<HostEntry>& hosts)
{
	int32 start = 0;
	while (start < content.Length() && hosts.size() < limit) {
		int32 end = content.FindFirst('\n', start);
		if (end < 0)
			end = content.Length();
		BString line;
		content.CopyInto(line, start, end - start);
		line.Trim();
		start = end + 1;
		if (line.Length() == 0 || line.ByteAt(0) == '#')
			continue;
		// the first space or tab, whichever comes first: hosts files are often written with tabs
		int32 space = line.FindFirst(' ');
		int32 tab = line.FindFirst('\t');
		int32 split = (space < 0 || (tab >= 0 && tab < space)) ? tab : space;
		if (split < 0)
			continue;
		HostEntry entry;
		line.CopyInto(entry.address, 0, split);
		line.CopyInto(entry.names, split, line.Length() - split);
		entry.names.Trim();
		hosts.push_back(entry);
	}
}
