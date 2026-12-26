/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef LAUNCH_TRACKER_H
#define LAUNCH_TRACKER_H


#include <vector>

#include <OS.h>
#include <String.h>
#include <SupportDefs.h>


// The apps the dock is starting. A tile blinks while its app starts, and a click does not start
// a second app meanwhile. No window and no roster here, so it can be tested.
static const bigtime_t kLaunchTimeout = 20000000;
	// an app that shows nothing for this long is not waited for any more
static const bigtime_t kLaunchBlinkPeriod = 900000;


class LaunchTracker {
public:
	// Begins to wait for the app with the key (its signature).
	void Start(const BString& key, bigtime_t now);

	// The app showed a window, quit or could not be started.
	void Finish(const BString& key);

	// True while the app is waited for. A timeout ends the wait.
	bool IsLaunching(const BString& key, bigtime_t now) const;
	bool AnyLaunching(bigtime_t now) const;

	// Forgets the apps that took too long and returns whether any are left.
	bool Expire(bigtime_t now);

	// The keys still waited for, to look for their windows.
	std::vector<BString> Keys() const;

	// How much of the icon is seen at that time, from 0.35 to 1, going down and up once a period.
	static float Visibility(bigtime_t now);

private:
	struct Entry {
		BString key;
		bigtime_t start;
	};

	std::vector<Entry> fEntries;
};


#endif	// LAUNCH_TRACKER_H
