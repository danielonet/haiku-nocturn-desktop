/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "LaunchTracker.h"

#include <math.h>


void
LaunchTracker::Start(const BString& key, bigtime_t now)
{
	for (size_t i = 0; i < fEntries.size(); i++) {
		if (fEntries[i].key == key) {
			fEntries[i].start = now;
			return;
		}
	}
	Entry entry;
	entry.key = key;
	entry.start = now;
	fEntries.push_back(entry);
}


void
LaunchTracker::Finish(const BString& key)
{
	for (size_t i = 0; i < fEntries.size(); i++) {
		if (fEntries[i].key == key) {
			fEntries.erase(fEntries.begin() + i);
			return;
		}
	}
}


bool
LaunchTracker::IsLaunching(const BString& key, bigtime_t now) const
{
	for (size_t i = 0; i < fEntries.size(); i++) {
		if (fEntries[i].key == key)
			return now - fEntries[i].start < kLaunchTimeout;
	}
	return false;
}


bool
LaunchTracker::AnyLaunching(bigtime_t now) const
{
	for (size_t i = 0; i < fEntries.size(); i++) {
		if (now - fEntries[i].start < kLaunchTimeout)
			return true;
	}
	return false;
}


bool
LaunchTracker::Expire(bigtime_t now)
{
	for (size_t i = fEntries.size(); i > 0; i--) {
		if (now - fEntries[i - 1].start >= kLaunchTimeout)
			fEntries.erase(fEntries.begin() + (i - 1));
	}
	return !fEntries.empty();
}


std::vector<BString>
LaunchTracker::Keys() const
{
	std::vector<BString> keys;
	for (size_t i = 0; i < fEntries.size(); i++)
		keys.push_back(fEntries[i].key);
	return keys;
}


float
LaunchTracker::Visibility(bigtime_t now)
{
	float phase = static_cast<float>(now % kLaunchBlinkPeriod) / kLaunchBlinkPeriod;
	float wave = 0.5f + 0.5f * cosf(phase * 2 * static_cast<float>(M_PI));
	return 0.35f + 0.65f * wave;
}
