/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NetworkCards.h"

#include <algorithm>
#include <net/if.h>
#include <vector>

#include <NetworkAddress.h>
#include <NetworkDevice.h>
#include <NetworkInterface.h>
#include <NetworkRoster.h>
#include <NetworkRoute.h>
#include <String.h>
#include <SupportDefs.h>

#include "NetworkDefs.h"
#include "NetworkFiles.h"
#include "NetworkServices.h"
#include "NetworkText.h"
#include "NetworkWifi.h"
#include "WifiNetworks.h"
#include "NocturneFormat.h"


using namespace Nocturne;


std::vector<Card>
BuildInterfaceCards()
{
	std::vector<Card> cards;
	std::vector<BString> servers;
	BString searchDomain;
	ReadDnsServers(servers, searchDomain);
	BString dns;
	for (size_t i = 0; i < servers.size(); i++) {
		if (i > 0)
			dns << ", ";
		dns << servers[i];
	}

	BNetworkRoster& roster = BNetworkRoster::Default();
	uint32 cookie = 0;
	BNetworkInterface interface;
	while (roster.GetNextInterface(&cookie, interface) == B_OK) {
		Card card;
		bool loopback = (interface.Flags() & IFF_LOOPBACK) != 0;
		bool up = (interface.Flags() & IFF_UP) != 0;
		bool link = interface.HasLink();
		BNetworkDevice device(interface.Name());
		bool wireless = device.IsWireless();

		card.title = interface.Name();
		int32 slash = card.title.FindLast('/');
		if (slash >= 0 && !loopback) {
			// "/dev/net/ipro1000/0" reads better as "ipro1000/0"
			BString shortName;
			card.title.CopyInto(shortName, 9, card.title.Length() - 9);
			if (card.title.StartsWith("/dev/net/"))
				card.title = shortName;
		}
		card.subtitle = loopback ? "Loopback" : (wireless ? "Wi-Fi" : "Ethernet");
		card.status = !up ? kIdleColor : ((link || loopback) ? kUpColor : kDownColor);

		BString state = !up ? "Down" : ((link || loopback) ? "Up" : "No link");
		card.Add("State", state);

		if (wireless) {
			uint32 networkCookie = 0;
			wireless_network network;
			if (device.GetNextAssociatedNetwork(networkCookie, network) == B_OK) {
				BString line = network.name;
				line << ", signal " << static_cast<int32>(network.signal_strength) << " %";
				card.Add("Wi-Fi network", line);
			}
		}

		BString addresses;
		for (int32 i = 0; i < interface.CountAddresses(); i++) {
			BNetworkInterfaceAddress address;
			if (interface.GetAddressAt(i, address) != B_OK)
				continue;
			BString text = address.Address().ToString(false);
			if (text.Length() == 0 || text == "0.0.0.0" || text == "::")
				continue;
			ssize_t prefix = address.Mask().PrefixLength();
			if (prefix > 0)
				text << "/" << static_cast<int32>(prefix);
			if (addresses.Length() > 0)
				addresses << ", ";
			addresses << text;
		}
		card.Add("Addresses", addresses);

		sockaddr gateway;
		if (BNetworkRoute::GetDefaultGateway(AF_INET, interface.Name(), gateway) == B_OK) {
			BNetworkAddress gatewayAddress(gateway);
			BString text = gatewayAddress.ToString(false);
			if (text.Length() > 0 && text != "0.0.0.0")
				card.Add("Gateway", text);
		}
		if (!loopback && up)
			card.Add("DNS", dns);

		BNetworkAddress hardware;
		if (!loopback && interface.GetHardwareAddress(hardware) == B_OK)
			card.Add("MAC address", hardware.ToString(false));
		BString mtu;
		mtu << static_cast<int32>(interface.MTU());
		card.Add("MTU", mtu);

		ifreq_stats stats;
		if (interface.GetStats(stats) == B_OK) {
			BString traffic;
			traffic << FormatBytes(static_cast<double>(stats.receive.bytes)) << " received, "
				<< FormatBytes(static_cast<double>(stats.send.bytes)) << " sent";
			card.Add("Traffic", traffic);
			if (stats.receive.errors > 0 || stats.send.errors > 0) {
				BString errors;
				errors << stats.receive.errors << " receive, " << stats.send.errors << " send";
				card.Add("Errors", errors);
			}
		}
		cards.push_back(card);
	}
	// physical interfaces first, the loopback last
	std::stable_sort(cards.begin(), cards.end(), [](const Card& a, const Card& b) {
		return (a.subtitle != "Loopback") && (b.subtitle == "Loopback");
	});
	return cards;
}


std::vector<Card>
BuildNameCards()
{
	std::vector<Card> cards;
	Card names;
	names.title = "Name and DNS";
	names.subtitle = "/boot/system/settings/network";
	names.status = kUpColor;
	names.Add("Host name",
		TrimmedFirstLine(ReadWholeFile("/boot/system/settings/network/hostname")));
	std::vector<BString> servers;
	BString domain;
	ReadDnsServers(servers, domain);
	for (size_t i = 0; i < servers.size(); i++)
		names.Add(i == 0 ? "DNS servers" : "", servers[i]);
	names.Add("Search domain", domain);
	if (names.labels.empty())
		names.Add("Host name", BString("not set"));
	cards.push_back(names);

	Card hosts;
	hosts.title = "Hosts file";
	hosts.subtitle = "/boot/system/settings/network/hosts";
	hosts.status = kIdleColor;
	BString content = ReadWholeFile("/boot/system/settings/network/hosts");
	int32 start = 0;
	while (start < content.Length() && hosts.labels.size() < 12) {
		int32 end = content.FindFirst('\n', start);
		if (end < 0)
			end = content.Length();
		BString line;
		content.CopyInto(line, start, end - start);
		line.Trim();
		start = end + 1;
		if (line.Length() == 0 || line.ByteAt(0) == '#')
			continue;
		int32 split = line.FindFirst(' ');
		if (split < 0)
			split = line.FindFirst('\t');
		if (split < 0)
			continue;
		BString address;
		BString name;
		line.CopyInto(address, 0, split);
		line.CopyInto(name, split, line.Length() - split);
		name.Trim();
		hosts.Add(address.String(), name);
	}
	if (hosts.labels.empty())
		hosts.Add("Entries", BString("none"));
	cards.push_back(hosts);
	return cards;
}


std::vector<Card>
BuildServiceCards()
{
	std::vector<Card> cards;
	std::vector<ServiceInfo> services = LoadServices();
	BString path = SettingsFile("services");
	for (size_t i = 0; i < services.size(); i++) {
		const ServiceInfo& service = services[i];
		Card card;
		card.title = service.name;
		bool running = service.enabled && IsProgramRunning(service.command);
		card.subtitle = !service.enabled ? "Off" : (running ? "Running" : "Stopped");
		card.status = running ? kUpColor : (service.enabled ? kDownColor : kIdleColor);
		card.Add("Command", service.command);
		card.Add("Settings file", path);
		cards.push_back(card);
	}
	return cards;
}


std::vector<Card>
BuildWifiCards()
{
	std::vector<Card> cards;
	BString deviceName;
	if (!FindWirelessDevice(deviceName)) {
		Card card;
		card.title = "No Wi-Fi adapter";
		card.subtitle = "Wi-Fi";
		card.status = kIdleColor;
		card.Add("Status", BString("Haiku found no wireless network device."));
		cards.push_back(card);
		return cards;
	}

	BString connected = ConnectedNetworkName(deviceName);
	std::vector<wireless_network> networks;
	ListNetworks(deviceName, networks);
	if (networks.empty()) {
		Card card;
		card.title = "No networks yet";
		card.subtitle = "Wi-Fi";
		card.status = kIdleColor;
		card.Add("Status", BString("Searching. Press Scan again if the list stays empty."));
		cards.push_back(card);
	}
	for (size_t i = 0; i < networks.size(); i++) {
		const wireless_network& network = networks[i];
		bool isConnected = connected == network.name;
		Card card;
		card.title = network.name;
		card.subtitle = SecurityText(network);
		card.status = isConnected ? kUpColor : kIdleColor;
		BString signal;
		signal << static_cast<int32>(network.signal_strength) << " %";
		card.Add("Signal", signal);
		card.Add("State", BString(isConnected ? "Connected"
			: ((network.flags & B_NETWORK_IS_PERSISTENT) != 0 ? "Saved" : "Available")));
		cards.push_back(card);
	}
	return cards;
}
