/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NETWORK_WIFI_H
#define NETWORK_WIFI_H


#include <vector>

#include <NetworkDevice.h>
#include <String.h>


// The first wireless interface, if the computer has one.
bool FindWirelessDevice(BString& name);
const char* SecurityText(const wireless_network& network);
bool NetworkIsOpen(const wireless_network& network);
// The networks the last scan found: one entry per name, strongest signal first.
void ListNetworks(const BString& deviceName, std::vector<wireless_network>& networks);
BString ConnectedNetworkName(const BString& deviceName);


#endif	// NETWORK_WIFI_H
