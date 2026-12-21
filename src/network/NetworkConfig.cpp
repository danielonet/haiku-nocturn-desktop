/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NetworkConfig.h"

#include <stdlib.h>
#include <vector>

#include <String.h>
#include <SupportDefs.h>

#include "NetworkFiles.h"
#include "NetworkText.h"


// Finds the "interface DEVICE { ... }" block in the lines; first and last are line indexes.
bool
FindInterfaceBlock(const std::vector<BString>& lines, const BString& device, size_t& first,
	size_t& last)
{
	for (size_t i = 0; i < lines.size(); i++) {
		BString line = Trimmed(lines[i]);
		if (!line.StartsWith("interface "))
			continue;
		line.Remove(0, 10);
		int32 brace = line.FindFirst('{');
		if (brace >= 0)
			line.Truncate(brace);
		line.Trim();
		line.RemoveAll("\"");
		if (line != device)
			continue;
		// the brace may be on the next line
		int32 depth = 0;
		bool opened = false;
		for (size_t j = i; j < lines.size(); j++) {
			depth += CountChar(lines[j], '{') - CountChar(lines[j], '}');
			opened |= CountChar(lines[j], '{') > 0;
			if (opened && depth <= 0) {
				first = i;
				last = j;
				return true;
			}
		}
	}
	return false;
}


InterfaceConfig
ParseInterfaceConfig(const std::vector<BString>& lines, const BString& device)
{
	InterfaceConfig config;
	size_t first, last;
	if (!FindInterfaceBlock(lines, device, first, last))
		return config;
	bool inet = false;
	bool sawIpv6 = false;
	for (size_t i = first; i <= last; i++) {
		BString line = Trimmed(lines[i]);
		if (line.StartsWith("family")) {
			inet = line.FindFirst("inet6") < 0;
			sawIpv6 |= !inet;
			continue;
		}
		if (line.StartsWith("disabled") && line.FindFirst("false") < 0) {
			config.disabled = true;
			continue;
		}
		if (line.StartsWith("mtu")) {
			config.mtu = atoi(line.String() + 3);
			continue;
		}
		// "address {" opens a block, it is not an address
		if (!inet || line.EndsWith("{") || line == "}")
			continue;
		BString value;
		int32 space = line.FindFirst(' ');
		if (space < 0)
			space = line.FindFirst('\t');
		if (space > 0) {
			line.CopyInto(value, space, line.Length() - space);
			value.Trim();
			line.Truncate(space);
		}
		if (line == "auto_config")
			config.automatic = value != "false";
		else if (line == "address") {
			config.address = value;
			config.automatic = false;
		} else if (line == "mask")
			config.mask = value;
		else if (line == "gateway")
			config.gateway = value;
	}
	config.ipv6 = sawIpv6;
	return config;
}


InterfaceConfig
LoadInterfaceConfig(const BString& device)
{
	std::vector<BString> lines;
	SplitLines(ReadWholeFile(SettingsFile("interfaces").String()), lines);
	return ParseInterfaceConfig(lines, device);
}


BString
InterfaceBlockText(const BString& device, const InterfaceConfig& config)
{
	BString text;
	text << "interface " << device << " {\n";
	if (config.disabled)
		text << "\tdisabled true\n";
	if (config.mtu > 0)
		text << "\tmtu " << config.mtu << "\n";
	text << "\taddress {\n\t\tfamily inet\n";
	if (config.automatic)
		text << "\t\tauto_config true\n";
	else {
		text << "\t\taddress " << config.address << "\n";
		text << "\t\tmask " << config.mask << "\n";
		if (config.gateway.Length() > 0)
			text << "\t\tgateway " << config.gateway << "\n";
	}
	text << "\t}\n";
	if (config.ipv6)
		text << "\taddress {\n\t\tfamily inet6\n\t\tauto_config true\n\t}\n";
	text << "}\n";
	return text;
}


BString
ReplaceInterfaceBlock(const BString& current, const BString& device,
	const InterfaceConfig& config)
{
	std::vector<BString> lines;
	SplitLines(current, lines);
	size_t first, last;
	if (FindInterfaceBlock(lines, device, first, last))
		lines.erase(lines.begin() + first, lines.begin() + last + 1);
	if (!lines.empty() && Trimmed(lines.back()).Length() > 0)
		lines.push_back(BString());
	BString text = JoinLines(lines);
	text << InterfaceBlockText(device, config);
	return text;
}


// Replaces the device's block in the interfaces file, or adds one.
status_t
SaveInterfaceConfig(const BString& device, const InterfaceConfig& config)
{
	BString path = SettingsFile("interfaces");
	return WriteWholeFile(path.String(),
		ReplaceInterfaceBlock(ReadWholeFile(path.String()), device, config));
}
