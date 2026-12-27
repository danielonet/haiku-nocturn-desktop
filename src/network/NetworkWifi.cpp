/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NetworkWifi.h"

#include <vector>

#include <NetworkDevice.h>
#include <NetworkInterface.h>
#include <NetworkRoster.h>
#include <String.h>
#include <SupportDefs.h>

#include "WifiNetworks.h"


// The first wireless interface, if the computer has one.
bool
FindWirelessDevice(BString& name)
{
	BNetworkRoster& roster = BNetworkRoster::Default();
	uint32 cookie = 0;
	BNetworkInterface interface;
	while (roster.GetNextInterface(&cookie, interface) == B_OK) {
		BNetworkDevice device(interface.Name());
		if (device.IsWireless()) {
			name = interface.Name();
			return true;
		}
	}
	return false;
}


// The networks the last scan found: one entry per name, strongest signal first.
void
ListNetworks(const BString& deviceName, std::vector<wireless_network>& networks)
{
	BNetworkDevice device(deviceName.String());
	wireless_network* found = NULL;
	uint32 count = 0;
	if (device.GetNetworks(found, count) != B_OK)
		return;
	MergeNetworks(found, count, networks);
	delete[] found;
}


BString
ConnectedNetworkName(const BString& deviceName)
{
	BNetworkDevice device(deviceName.String());
	uint32 cookie = 0;
	wireless_network network;
	if (device.GetNextAssociatedNetwork(cookie, network) == B_OK)
		return BString(network.name);
	return BString();
}
