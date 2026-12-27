/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NETWORK_CARD_TEXT_H
#define NETWORK_CARD_TEXT_H


// The words of the network cards (NetworkCards.cpp), apart from the system calls that find
// the numbers: the state of an interface, its name, its addresses, the hosts file, the traffic.

#include <vector>

#include <String.h>
#include <SupportDefs.h>


enum InterfaceState {
	kInterfaceDown,
	kInterfaceUp,
	kInterfaceNoLink
};


// A loopback interface is up when it is switched on, it has no cable to look at.
InterfaceState InterfaceStateOf(bool up, bool link, bool loopback);

// "Down", "Up" or "No link".
const char* InterfaceStateText(InterfaceState state);

// "Loopback", "Wi-Fi" or "Ethernet".
const char* InterfaceKindText(bool loopback, bool wireless);

// "/dev/net/ipro1000/0" reads better as "ipro1000/0". The loopback and other names stay.
BString InterfaceTitle(const BString& name, bool loopback);

// An address with its prefix length ("192.168.1.5/24"). False for an address that says nothing:
// empty, "0.0.0.0" or "::". A prefix length of 0 or less is left out.
bool InterfaceAddressText(const BString& address, int32 prefixLength, BString& text);

// "one, two, three"
BString JoinList(const std::vector<BString>& items, const char* separator);

// "name, signal 70 %"
BString WifiConnectionText(const char* name, int32 signal);

// "1.5 MB received, 20 KB sent"
BString TrafficText(double received, double sent);


struct HostEntry {
	BString	address;
	BString	names;
};


// The lines of a hosts file that say something: an address, a space or a tab and the names.
// Empty lines, comments and lines of one word are left out. At most "limit" entries.
void ParseHostsFile(const BString& content, size_t limit, std::vector<HostEntry>& hosts);


#endif	// NETWORK_CARD_TEXT_H
