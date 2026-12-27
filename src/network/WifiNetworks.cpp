/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "WifiNetworks.h"

#include <algorithm>
#include <string.h>


const char*
SecurityText(const wireless_network& network)
{
	switch (network.authentication_mode) {
		case B_NETWORK_AUTHENTICATION_NONE:
			return (network.flags & B_NETWORK_IS_ENCRYPTED) != 0 ? "Protected" : "Open";
		case B_NETWORK_AUTHENTICATION_WEP:
			return "WEP";
		case B_NETWORK_AUTHENTICATION_WPA:
			return "WPA";
		case B_NETWORK_AUTHENTICATION_WPA2:
			return "WPA2";
		case B_NETWORK_AUTHENTICATION_EAP:
			return "WPA Enterprise";
	}
	return "Unknown";
}


bool
NetworkIsOpen(const wireless_network& network)
{
	return network.authentication_mode == B_NETWORK_AUTHENTICATION_NONE
		&& (network.flags & B_NETWORK_IS_ENCRYPTED) == 0;
}


void
MergeNetworks(const wireless_network* found, uint32 count,
	std::vector<wireless_network>& networks)
{
	for (uint32 i = 0; i < count; i++) {
		if (found[i].name[0] == '\0')
			continue;
		bool known = false;
		for (size_t j = 0; j < networks.size(); j++) {
			if (strncmp(networks[j].name, found[i].name, sizeof(found[i].name)) != 0)
				continue;
			known = true;
			if (found[i].signal_strength > networks[j].signal_strength)
				networks[j] = found[i];
			break;
		}
		if (!known)
			networks.push_back(found[i]);
	}
	// an insertion sort keeps networks of the same strength in the order they were found
	for (size_t i = 1; i < networks.size(); i++) {
		for (size_t j = i; j > 0
				&& networks[j].signal_strength > networks[j - 1].signal_strength; j--)
			std::swap(networks[j], networks[j - 1]);
	}
}
