/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "KeymapBytes.h"


// the size of struct key_map: 14 numbers and 12 tables of 128 numbers, then the dead keys
// (and a length), which the file may or may not have yet
static const size_t kHeaderSize = 14 * 4;
static const size_t kMinimumSize = kHeaderSize + 12 * 128 * 4;

// the codes Haiku gives the keys
static const uint32 kHaikuControl = 0x5c;
static const uint32 kHaikuCommand = 0x5d;


static uint32
ReadNumber(const std::vector<char>& data, size_t index)
{
	const unsigned char* bytes = reinterpret_cast<const unsigned char*>(&data[index * 4]);
	return (static_cast<uint32>(bytes[0]) << 24) | (static_cast<uint32>(bytes[1]) << 16)
		| (static_cast<uint32>(bytes[2]) << 8) | static_cast<uint32>(bytes[3]);
}


static void
WriteNumber(std::vector<char>& data, size_t index, uint32 value)
{
	unsigned char* bytes = reinterpret_cast<unsigned char*>(&data[index * 4]);
	bytes[0] = static_cast<unsigned char>(value >> 24);
	bytes[1] = static_cast<unsigned char>(value >> 16);
	bytes[2] = static_cast<unsigned char>(value >> 8);
	bytes[3] = static_cast<unsigned char>(value);
}


bool
LooksLikeKeymap(const std::vector<char>& data)
{
	return data.size() >= kMinimumSize;
}


uint32
ModifierKeyCode(const std::vector<char>& data, KeymapModifierKey which)
{
	if (!LooksLikeKeymap(data))
		return 0;
	return ReadNumber(data, which);
}


bool
SwapControlAndCommand(std::vector<char>& data)
{
	if (!LooksLikeKeymap(data))
		return false;
	uint32 leftCommand = ReadNumber(data, kLeftCommandKey);
	uint32 rightCommand = ReadNumber(data, kRightCommandKey);
	WriteNumber(data, kLeftCommandKey, ReadNumber(data, kLeftControlKey));
	WriteNumber(data, kRightCommandKey, ReadNumber(data, kRightControlKey));
	WriteNumber(data, kLeftControlKey, leftCommand);
	WriteNumber(data, kRightControlKey, rightCommand);
	return true;
}


bool
ShortcutsSwapped(const std::vector<char>& data)
{
	return ModifierKeyCode(data, kLeftCommandKey) == kHaikuControl
		&& ModifierKeyCode(data, kLeftControlKey) == kHaikuCommand;
}
