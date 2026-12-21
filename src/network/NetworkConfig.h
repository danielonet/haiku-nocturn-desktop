/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NETWORK_CONFIG_H
#define NETWORK_CONFIG_H


#include <vector>

#include <String.h>
#include <SupportDefs.h>


struct InterfaceConfig {
	bool automatic;
	BString address;
	BString mask;
	BString gateway;
	// the interface is switched off in the file
	bool disabled;
	// 0 keeps the driver's size
	int32 mtu;
	bool ipv6;

	InterfaceConfig()
		:
		automatic(true),
		disabled(false),
		mtu(0),
		ipv6(true)
	{
	}
};


// Finds the "interface DEVICE { ... }" block in the lines; first and last are line indexes.
bool FindInterfaceBlock(const std::vector<BString>& lines, const BString& device, size_t& first,
	size_t& last);
// The settings of one interface from the lines of the interfaces file; the defaults when the file
// has no block for it.
InterfaceConfig ParseInterfaceConfig(const std::vector<BString>& lines, const BString& device);
InterfaceConfig LoadInterfaceConfig(const BString& device);
BString InterfaceBlockText(const BString& device, const InterfaceConfig& config);
// Replaces the device's block in the interfaces file, or adds one.
// The text of the interfaces file with the block of the device replaced, or added at the end.
BString ReplaceInterfaceBlock(const BString& current, const BString& device,
	const InterfaceConfig& config);
status_t SaveInterfaceConfig(const BString& device, const InterfaceConfig& config);


#endif	// NETWORK_CONFIG_H
