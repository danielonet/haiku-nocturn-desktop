/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NetworkStatus.h"

#include <net/if.h>

#include <NetworkDevice.h>
#include <NetworkInterface.h>
#include <NetworkRoster.h>
#include <String.h>
#include <SupportDefs.h>


NetworkStatus
ReadNetworkStatus()
{
	NetworkStatus status;
	BNetworkRoster& roster = BNetworkRoster::Default();
	uint32 cookie = 0;
	BNetworkInterface interface;
	while (roster.GetNextInterface(&cookie, interface) == B_OK) {
		if ((interface.Flags() & IFF_LOOPBACK) != 0)
			continue;

		bool connected = (interface.Flags() & IFF_UP) != 0 && interface.HasLink();
		BString address;
		int32 index = interface.FindFirstAddress(AF_INET);
		if (index >= 0) {
			BNetworkInterfaceAddress interfaceAddress;
			if (interface.GetAddressAt(index, interfaceAddress) == B_OK)
				address = interfaceAddress.Address().ToString(false);
		}
		connected = connected && address.Length() > 0 && address != "0.0.0.0";

		// a connected interface wins over one that is down
		if (status.known && (status.connected || !connected))
			continue;

		status.known = true;
		status.connected = connected;
		status.address = address;
		status.name = interface.Name();
		BNetworkDevice device(interface.Name());
		status.wireless = device.IsWireless();
		status.signal = 0;
		if (status.wireless && connected) {
			uint32 networkCookie = 0;
			wireless_network network;
			if (device.GetNextAssociatedNetwork(networkCookie, network) == B_OK) {
				status.name = network.name;
				status.signal =
					network.signal_strength > 66 ? 3 : (network.signal_strength > 33 ? 2 : 1);
			} else
				status.signal = 3;
		}
	}
	return status;
}
