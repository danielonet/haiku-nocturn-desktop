/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "WifiNetworks.h"

#include <string.h>

#include "NocturneTest.h"


static wireless_network
Network(const char* name, uint8 signal, uint32 authentication = B_NETWORK_AUTHENTICATION_NONE,
	uint32 flags = 0)
{
	wireless_network network;
	memset(&network, 0, sizeof(network));
	strlcpy(network.name, name, sizeof(network.name));
	network.signal_strength = signal;
	network.authentication_mode = authentication;
	network.flags = flags;
	return network;
}


static void
TestSecurity()
{
	NOCTURNE_CHECK_STRING(SecurityText(Network("a", 0)), "Open");
	NOCTURNE_CHECK_STRING(SecurityText(
		Network("a", 0, B_NETWORK_AUTHENTICATION_NONE, B_NETWORK_IS_ENCRYPTED)), "Protected");
	NOCTURNE_CHECK_STRING(SecurityText(Network("a", 0, B_NETWORK_AUTHENTICATION_WEP)), "WEP");
	NOCTURNE_CHECK_STRING(SecurityText(Network("a", 0, B_NETWORK_AUTHENTICATION_WPA)), "WPA");
	NOCTURNE_CHECK_STRING(SecurityText(Network("a", 0, B_NETWORK_AUTHENTICATION_WPA2)), "WPA2");
	NOCTURNE_CHECK_STRING(SecurityText(Network("a", 0, B_NETWORK_AUTHENTICATION_EAP)),
		"WPA Enterprise");
	NOCTURNE_CHECK_STRING(SecurityText(Network("a", 0, 0x7fff)), "Unknown");
}


static void
TestOpen()
{
	NOCTURNE_CHECK(NetworkIsOpen(Network("a", 0)));
	// encrypted without an authentication mode needs a password too
	NOCTURNE_CHECK(!NetworkIsOpen(
		Network("a", 0, B_NETWORK_AUTHENTICATION_NONE, B_NETWORK_IS_ENCRYPTED)));
	NOCTURNE_CHECK(!NetworkIsOpen(Network("a", 0, B_NETWORK_AUTHENTICATION_WPA2)));
	NOCTURNE_CHECK(!NetworkIsOpen(Network("a", 0, B_NETWORK_AUTHENTICATION_WEP)));
}


static void
TestMerge()
{
	wireless_network found[] = {
		Network("cafe", 30), Network("home", 90), Network("", 99), Network("cafe", 70),
		Network("work", 50), Network("home", 10)
	};
	std::vector<wireless_network> networks;
	MergeNetworks(found, 6, networks);

	// no name is left out; a name appears once, with its stronger signal; strongest first
	NOCTURNE_CHECK(networks.size() == 3);
	NOCTURNE_CHECK_STRING(networks[0].name, "home");
	NOCTURNE_CHECK(networks[0].signal_strength == 90);
	NOCTURNE_CHECK_STRING(networks[1].name, "cafe");
	NOCTURNE_CHECK(networks[1].signal_strength == 70);
	NOCTURNE_CHECK_STRING(networks[2].name, "work");

	// a second scan is merged into the list of the first
	wireless_network again[] = { Network("work", 95), Network("new", 85) };
	MergeNetworks(again, 2, networks);
	NOCTURNE_CHECK(networks.size() == 4);
	NOCTURNE_CHECK_STRING(networks[0].name, "work");
	NOCTURNE_CHECK_STRING(networks[1].name, "home");
	NOCTURNE_CHECK_STRING(networks[2].name, "new");

	// the same strength keeps the order of the scan
	std::vector<wireless_network> tied;
	wireless_network equal[] = { Network("one", 50), Network("two", 50), Network("three", 50) };
	MergeNetworks(equal, 3, tied);
	NOCTURNE_CHECK_STRING(tied[0].name, "one");
	NOCTURNE_CHECK_STRING(tied[1].name, "two");
	NOCTURNE_CHECK_STRING(tied[2].name, "three");

	// nothing found, and nothing to merge into
	std::vector<wireless_network> none;
	MergeNetworks(NULL, 0, none);
	NOCTURNE_CHECK(none.empty());
}


int
main()
{
	TestSecurity();
	TestOpen();
	TestMerge();
	return NocturneTestResult();
}
