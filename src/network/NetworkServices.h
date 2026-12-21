/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NETWORK_SERVICES_H
#define NETWORK_SERVICES_H


#include <vector>

#include <String.h>
#include <SupportDefs.h>


struct ServiceInfo {
	BString name;
	BString command;
	bool enabled;
	size_t first;
	size_t last;
	bool commented;
};


// True when a team runs a program whose name is the command's program name.
bool IsProgramRunning(const BString& command);
// Reads the "service NAME { launch COMMAND }" blocks. A block is switched off when its lines are
// commented out, as Haiku's own file ships telnet and ftp, or when it has "disabled true".
void ParseServices(const std::vector<BString>& lines, std::vector<ServiceInfo>& services);
std::vector<ServiceInfo> LoadServices();
// Edits the lines of the services file so that the service is on or off. B_NAME_NOT_FOUND when
// there is no service of that name.
status_t SwitchService(std::vector<BString>& lines, const BString& name, bool enabled);
// Switches a service on or off in Haiku's services file. net_server watches the file and starts
// or stops the service itself.
status_t SetServiceEnabled(const BString& name, bool enabled);


#endif	// NETWORK_SERVICES_H
