/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NetworkCardText.h"

#include "NocturneTest.h"


static void
TestState()
{
	NOCTURNE_CHECK(InterfaceStateOf(false, false, false) == kInterfaceDown);
	// an interface that is down has no link worth speaking of, loopback or not
	NOCTURNE_CHECK(InterfaceStateOf(false, true, false) == kInterfaceDown);
	NOCTURNE_CHECK(InterfaceStateOf(false, false, true) == kInterfaceDown);
	NOCTURNE_CHECK(InterfaceStateOf(true, true, false) == kInterfaceUp);
	NOCTURNE_CHECK(InterfaceStateOf(true, false, false) == kInterfaceNoLink);
	// the loopback has no cable: it is up when it is on
	NOCTURNE_CHECK(InterfaceStateOf(true, false, true) == kInterfaceUp);

	NOCTURNE_CHECK_STRING(InterfaceStateText(kInterfaceDown), "Down");
	NOCTURNE_CHECK_STRING(InterfaceStateText(kInterfaceUp), "Up");
	NOCTURNE_CHECK_STRING(InterfaceStateText(kInterfaceNoLink), "No link");

	NOCTURNE_CHECK_STRING(InterfaceKindText(true, false), "Loopback");
	NOCTURNE_CHECK_STRING(InterfaceKindText(true, true), "Loopback");
	NOCTURNE_CHECK_STRING(InterfaceKindText(false, true), "Wi-Fi");
	NOCTURNE_CHECK_STRING(InterfaceKindText(false, false), "Ethernet");
}


static void
TestTitle()
{
	NOCTURNE_CHECK_STRING(InterfaceTitle("/dev/net/ipro1000/0", false).String(), "ipro1000/0");
	NOCTURNE_CHECK_STRING(InterfaceTitle("/dev/net/virtio/1", false).String(), "virtio/1");
	// the loopback and names that are not in /dev/net stay as they are
	NOCTURNE_CHECK_STRING(InterfaceTitle("loop", true).String(), "loop");
	NOCTURNE_CHECK_STRING(InterfaceTitle("/dev/net/loop", true).String(), "/dev/net/loop");
	NOCTURNE_CHECK_STRING(InterfaceTitle("wlan0", false).String(), "wlan0");
	NOCTURNE_CHECK_STRING(InterfaceTitle("/dev/other/x", false).String(), "/dev/other/x");
	NOCTURNE_CHECK_STRING(InterfaceTitle("", false).String(), "");
}


static void
TestAddress()
{
	BString text;
	NOCTURNE_CHECK(InterfaceAddressText("192.168.1.5", 24, text));
	NOCTURNE_CHECK_STRING(text.String(), "192.168.1.5/24");
	NOCTURNE_CHECK(InterfaceAddressText("fe80::1", 64, text));
	NOCTURNE_CHECK_STRING(text.String(), "fe80::1/64");
	// no prefix length known
	NOCTURNE_CHECK(InterfaceAddressText("10.0.0.2", 0, text));
	NOCTURNE_CHECK_STRING(text.String(), "10.0.0.2");
	NOCTURNE_CHECK(InterfaceAddressText("10.0.0.2", -1, text));
	NOCTURNE_CHECK_STRING(text.String(), "10.0.0.2");
	// an address that says nothing
	NOCTURNE_CHECK(!InterfaceAddressText("", 24, text));
	NOCTURNE_CHECK(!InterfaceAddressText("0.0.0.0", 0, text));
	NOCTURNE_CHECK(!InterfaceAddressText("::", 64, text));
}


static void
TestLists()
{
	std::vector<BString> items;
	NOCTURNE_CHECK_STRING(JoinList(items, ", ").String(), "");
	items.push_back("8.8.8.8");
	NOCTURNE_CHECK_STRING(JoinList(items, ", ").String(), "8.8.8.8");
	items.push_back("1.1.1.1");
	items.push_back("9.9.9.9");
	NOCTURNE_CHECK_STRING(JoinList(items, ", ").String(), "8.8.8.8, 1.1.1.1, 9.9.9.9");

	NOCTURNE_CHECK_STRING(WifiConnectionText("home", 70).String(), "home, signal 70 %");
	NOCTURNE_CHECK_STRING(WifiConnectionText("", 0).String(), ", signal 0 %");

	BString traffic = TrafficText(0, 0);
	NOCTURNE_CHECK(traffic.EndsWith(" sent"));
	NOCTURNE_CHECK(traffic.FindFirst(" received, ") > 0);
}


static void
TestHosts()
{
	std::vector<HostEntry> hosts;
	ParseHostsFile("# the hosts\n127.0.0.1 localhost\n\n  ::1\tlocalhost ip6-localhost  \n"
		"nonsense\n10.0.0.5   server   alias\n", 12, hosts);
	NOCTURNE_CHECK(hosts.size() == 3);
	NOCTURNE_CHECK_STRING(hosts[0].address.String(), "127.0.0.1");
	NOCTURNE_CHECK_STRING(hosts[0].names.String(), "localhost");
	NOCTURNE_CHECK_STRING(hosts[1].address.String(), "::1");
	NOCTURNE_CHECK_STRING(hosts[1].names.String(), "localhost ip6-localhost");
	NOCTURNE_CHECK_STRING(hosts[2].address.String(), "10.0.0.5");
	NOCTURNE_CHECK_STRING(hosts[2].names.String(), "server   alias");

	// the limit, and a last line without a line end
	hosts.clear();
	ParseHostsFile("1.1.1.1 a\n2.2.2.2 b\n3.3.3.3 c", 2, hosts);
	NOCTURNE_CHECK(hosts.size() == 2);
	hosts.clear();
	ParseHostsFile("1.1.1.1 a\n2.2.2.2 b\n3.3.3.3 c", 12, hosts);
	NOCTURNE_CHECK(hosts.size() == 3);
	NOCTURNE_CHECK_STRING(hosts[2].names.String(), "c");

	hosts.clear();
	ParseHostsFile("", 12, hosts);
	NOCTURNE_CHECK(hosts.empty());
	ParseHostsFile("# only a comment", 12, hosts);
	NOCTURNE_CHECK(hosts.empty());
}


int
main()
{
	TestState();
	TestTitle();
	TestAddress();
	TestLists();
	TestHosts();
	return NocturneTestResult();
}
