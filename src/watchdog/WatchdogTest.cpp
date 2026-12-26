/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Checks the rules of Nocturne Watchdog without a roster or a window: `make test`, then
// ./WatchdogTest.


#include "NocturneTest.h"
#include "WatchPolicy.h"


static const bigtime_t kSecond = 1000000;


static WatchSample
Sample(bool running, bool responding, int32 windows)
{
	WatchSample sample;
	sample.running = running;
	sample.responding = responding;
	sample.windows = windows;
	return sample;
}


static void
TestHealthy()
{
	WatchItem dock("NocturneDock", 2);
	for (int32 i = 0; i < 100; i++)
		NOCTURNE_CHECK(dock.Check(Sample(true, true, 2), i * 3 * kSecond) == kWatchNothing);
	NOCTURNE_CHECK(dock.Restarts() == 0);
}


static void
TestDown()
{
	WatchItem dock("NocturneDock", 2);
	// one look is not enough: the program may be being replaced
	NOCTURNE_CHECK(dock.Check(Sample(false, false, 0), 0) == kWatchNothing);
	NOCTURNE_CHECK(dock.Check(Sample(false, false, 0), 3 * kSecond) == kWatchStart);
	NOCTURNE_CHECK(dock.Restarts() == 1);

	// it has time to come up
	NOCTURNE_CHECK(dock.Check(Sample(false, false, 0), 6 * kSecond) == kWatchNothing);
	NOCTURNE_CHECK(dock.Check(Sample(false, false, 0), 9 * kSecond) == kWatchNothing);
	NOCTURNE_CHECK(dock.Check(Sample(true, true, 2), 12 * kSecond) == kWatchNothing);

	// a program that is back resets the count
	NOCTURNE_CHECK(dock.Check(Sample(false, false, 0), 100 * kSecond) == kWatchNothing);
	NOCTURNE_CHECK(dock.Check(Sample(true, true, 2), 103 * kSecond) == kWatchNothing);
	NOCTURNE_CHECK(dock.Check(Sample(false, false, 0), 106 * kSecond) == kWatchNothing);
}


static void
TestIncomplete()
{
	// the dock without its top bar
	WatchItem dock("NocturneDock", 2);
	NOCTURNE_CHECK(dock.Check(Sample(true, true, 1), 0) == kWatchNothing);
	NOCTURNE_CHECK(dock.Check(Sample(true, true, 1), 3 * kSecond) == kWatchNothing);
	NOCTURNE_CHECK(dock.Check(Sample(true, true, 1), 6 * kSecond) == kWatchRestart);

	// a program that needs no window is not incomplete
	WatchItem tracker("Tracker", 0);
	for (int32 i = 0; i < 10; i++)
		NOCTURNE_CHECK(tracker.Check(Sample(true, true, 0), i * 3 * kSecond) == kWatchNothing);
}


static void
TestHung()
{
	WatchItem dock("NocturneDock", 2);
	for (int32 i = 0; i < kWatchHungChecks - 1; i++)
		NOCTURNE_CHECK(dock.Check(Sample(true, false, 0), i * 3 * kSecond) == kWatchNothing);
	NOCTURNE_CHECK(dock.Check(Sample(true, false, 0), 12 * kSecond) == kWatchRestart);

	// one slow answer in between starts the count again
	WatchItem launcher("NocturneLauncher", 0);
	for (int32 i = 0; i < 4; i++)
		launcher.Check(Sample(true, false, 0), i * 3 * kSecond);
	NOCTURNE_CHECK(launcher.Check(Sample(true, true, 0), 12 * kSecond) == kWatchNothing);
	NOCTURNE_CHECK(launcher.Check(Sample(true, false, 0), 15 * kSecond) == kWatchNothing);
}


static void
TestCrashLoop()
{
	WatchItem dock("NocturneDock", 2);
	bigtime_t now = 0;
	int32 starts = 0;
	WatchAction last = kWatchNothing;
	// a program that is down at every look, for ten minutes
	for (int32 i = 0; i < 200; i++) {
		now += 3 * kSecond;
		WatchAction action = dock.Check(Sample(false, false, 0), now);
		if (action == kWatchStart)
			starts++;
		if (action == kWatchGiveUp) {
			last = action;
			break;
		}
	}
	NOCTURNE_CHECK(starts == kWatchMaxRestarts);
	NOCTURNE_CHECK(last == kWatchGiveUp);
	NOCTURNE_CHECK(dock.GaveUp());

	// quiet for the give up time, then it tries again
	NOCTURNE_CHECK(dock.Check(Sample(false, false, 0), now + 60 * kSecond) == kWatchNothing);
	bigtime_t later = now + kWatchGiveUpTime;
	NOCTURNE_CHECK(dock.Check(Sample(false, false, 0), later) == kWatchNothing);
	NOCTURNE_CHECK(dock.Check(Sample(false, false, 0), later + 3 * kSecond) == kWatchStart);
	NOCTURNE_CHECK(!dock.GaveUp());

	// starts that are far apart are not a loop
	WatchItem files("NocturneFiles", 0);
	int32 spaced = 0;
	for (int32 i = 0; i < 20; i++) {
		bigtime_t at = i * 2 * kWatchLoopWindow;
		files.Check(Sample(false, false, 0), at);
		if (files.Check(Sample(false, false, 0), at + 3 * kSecond) == kWatchStart)
			spaced++;
	}
	NOCTURNE_CHECK(spaced == 20);
}


static const WatchEntry*
Find(const std::vector<WatchEntry>& programs, const char* name)
{
	for (size_t i = 0; i < programs.size(); i++) {
		if (programs[i].name == name)
			return &programs[i];
	}
	return NULL;
}


static void
TestWatchedPrograms()
{
	std::vector<WatchEntry> dock = WatchedPrograms("dock", "nocturne");
	NOCTURNE_CHECK(Find(dock, "NocturneDock") != NULL);
	NOCTURNE_CHECK(Find(dock, "Deskbar") == NULL);
	NOCTURNE_CHECK(Find(dock, "NocturneDock")->minimumWindows == 2);
	NOCTURNE_CHECK(Find(dock, "Tracker") != NULL);
	NOCTURNE_CHECK(Find(dock, "NocturneLauncher") != NULL);
	NOCTURNE_CHECK(Find(dock, "NocturneFolderGuard") != NULL);

	std::vector<WatchEntry> deskbar = WatchedPrograms("deskbar", "nocturne");
	NOCTURNE_CHECK(Find(deskbar, "Deskbar") != NULL);
	NOCTURNE_CHECK(Find(deskbar, "NocturneDock") == NULL);

	// Stock Haiku: no launcher and no folder guard, but still a bar and Tracker
	std::vector<WatchEntry> stock = WatchedPrograms("dock", "stock");
	NOCTURNE_CHECK(Find(stock, "NocturneLauncher") == NULL);
	NOCTURNE_CHECK(Find(stock, "NocturneFolderGuard") == NULL);
	NOCTURNE_CHECK(Find(stock, "NocturneDock") != NULL);
	NOCTURNE_CHECK(Find(stock, "Tracker") != NULL);
}


static void
TestRightProgram()
{
	std::vector<WatchEntry> programs = WatchedPrograms("dock", "nocturne");
	const WatchEntry* dock = Find(programs, "NocturneDock");
	// the Deskbar holds the signature the dock needs
	NOCTURNE_CHECK(IsRightProgram(*dock, "NocturneDock"));
	NOCTURNE_CHECK(!IsRightProgram(*dock, "Deskbar"));
	NOCTURNE_CHECK(!IsRightProgram(*dock, NULL));
	const WatchEntry* tracker = Find(programs, "Tracker");
	NOCTURNE_CHECK(IsRightProgram(*tracker, "Tracker"));
	NOCTURNE_CHECK(IsRightProgram(*tracker, NULL));
}


int
main()
{
	TestHealthy();
	TestDown();
	TestIncomplete();
	TestHung();
	TestCrashLoop();
	TestWatchedPrograms();
	TestRightProgram();
	return NocturneTestResult();
}
