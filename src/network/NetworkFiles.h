/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NETWORK_FILES_H
#define NETWORK_FILES_H


#include <vector>

#include <String.h>
#include <SupportDefs.h>


BString ReadWholeFile(const char* path);
// Haiku keeps its network settings in the system settings folder, and net_server watches the
// files there: writing them is how changes are applied.
BString SettingsFile(const char* leaf);
status_t WriteWholeFile(const char* path, const BString& text);
// The name servers and search domain from Haiku's resolv.conf.
void ReadDnsServers(std::vector<BString>& servers, BString& domain);
status_t SaveHostName(const BString& name);
status_t SaveDns(const std::vector<BString>& servers, const BString& domain);


#endif	// NETWORK_FILES_H
