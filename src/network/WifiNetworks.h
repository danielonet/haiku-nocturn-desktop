/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef WIFI_NETWORKS_H
#define WIFI_NETWORKS_H


// What the list of Wi-Fi networks says, apart from the device that scanned them: the name of the
// security, whether a password is needed, and the list with one entry for each name.

#include <vector>

#include <NetworkDevice.h>
#include <SupportDefs.h>


const char* SecurityText(const wireless_network& network);

// A network that needs no password: no authentication and no encryption.
bool NetworkIsOpen(const wireless_network& network);

// Adds the networks of a scan to the list: networks without a name are left out, a name that is
// in the list already keeps the stronger signal. The list is then sorted, strongest first.
void MergeNetworks(const wireless_network* found, uint32 count,
	std::vector<wireless_network>& networks);


#endif	// WIFI_NETWORKS_H
