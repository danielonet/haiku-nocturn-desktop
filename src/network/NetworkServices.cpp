/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NetworkServices.h"

#include <vector>

#include <OS.h>
#include <String.h>
#include <SupportDefs.h>

#include "NetworkFiles.h"
#include "NetworkText.h"


// True when a team runs a program whose name is the command's program name.
bool
IsProgramRunning(const BString& command)
{
	BString program = command;
	int32 space = program.FindFirst(' ');
	if (space > 0)
		program.Truncate(space);
	int32 slash = program.FindLast('/');
	if (slash >= 0)
		program.Remove(0, slash + 1);
	if (program.Length() == 0)
		return false;
	int32 cookie = 0;
	team_info team;
	while (get_next_team_info(&cookie, &team) == B_OK) {
		BString arguments(team.args);
		int32 firstSpace = arguments.FindFirst(' ');
		if (firstSpace > 0)
			arguments.Truncate(firstSpace);
		int32 lastSlash = arguments.FindLast('/');
		if (lastSlash >= 0)
			arguments.Remove(0, lastSlash + 1);
		if (arguments == program)
			return true;
	}
	return false;
}


// Reads the "service NAME { launch COMMAND }" blocks. A block is switched off when its lines are
// commented out, as Haiku's own file ships telnet and ftp, or when it has "disabled true".
void
ParseServices(const std::vector<BString>& lines, std::vector<ServiceInfo>& services)
{
	ServiceInfo service;
	bool inBlock = false;
	for (size_t i = 0; i < lines.size(); i++) {
		BString line = Trimmed(lines[i]);
		bool commented = line.ByteAt(0) == '#';
		if (commented) {
			line.Remove(0, 1);
			line.Trim();
		}
		if (!inBlock && line.StartsWith("service ")) {
			line.Remove(0, 8);
			int32 brace = line.FindFirst('{');
			if (brace >= 0)
				line.Truncate(brace);
			line.Trim();
			service = ServiceInfo();
			service.name = line;
			service.enabled = !commented;
			service.commented = commented;
			service.first = i;
			inBlock = true;
		} else if (inBlock && line.StartsWith("launch")) {
			line.Remove(0, 6);
			line.Trim();
			service.command = line;
		} else if (inBlock && line.StartsWith("disabled")) {
			line.Remove(0, 8);
			line.Trim();
			if (line != "false" && !commented)
				service.enabled = false;
		} else if (inBlock && line == "}") {
			service.last = i;
			services.push_back(service);
			inBlock = false;
		}
	}
}


std::vector<ServiceInfo>
LoadServices()
{
	std::vector<BString> lines;
	SplitLines(ReadWholeFile(SettingsFile("services").String()), lines);
	std::vector<ServiceInfo> services;
	ParseServices(lines, services);
	return services;
}


// Switches a service on or off in the lines of the services file.
status_t
SwitchService(std::vector<BString>& lines, const BString& name, bool enabled)
{
	std::vector<ServiceInfo> services;
	ParseServices(lines, services);
	for (size_t i = 0; i < services.size(); i++) {
		const ServiceInfo& service = services[i];
		if (service.name != name)
			continue;
		if (enabled) {
			for (size_t j = service.first; j <= service.last; j++) {
				BString trimmed = Trimmed(lines[j]);
				if (service.commented && trimmed.ByteAt(0) == '#') {
					int32 hash = lines[j].FindFirst('#');
					lines[j].Remove(hash, 1);
				}
			}
			// drop a "disabled true" line
			for (size_t j = service.last; j > service.first; j--) {
				BString trimmed = Trimmed(lines[j]);
				if (trimmed.StartsWith("disabled") && trimmed.FindFirst("false") < 0)
					lines.erase(lines.begin() + j);
			}
		} else if (!service.commented) {
			bool present = false;
			for (size_t j = service.first; j <= service.last; j++)
				if (Trimmed(lines[j]).StartsWith("disabled"))
					present = true;
			if (!present)
				lines.insert(lines.begin() + service.last, BString("\tdisabled true"));
		}
		return B_OK;
	}
	return B_NAME_NOT_FOUND;
}


// Switches a service on or off in Haiku's services file. net_server watches the file and starts
// or stops the service itself.
status_t
SetServiceEnabled(const BString& name, bool enabled)
{
	BString path = SettingsFile("services");
	std::vector<BString> lines;
	SplitLines(ReadWholeFile(path.String()), lines);
	status_t status = SwitchService(lines, name, enabled);
	if (status != B_OK)
		return status;
	return WriteWholeFile(path.String(), JoinLines(lines));
}
