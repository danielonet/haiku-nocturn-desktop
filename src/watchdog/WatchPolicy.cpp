/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "WatchPolicy.h"

#include <string.h>


static const char* const kDeskbarSignature = "application/x-vnd.Be-TSKB";
static const char* const kTrackerSignature = "application/x-vnd.Be-TRAK";


WatchItem::WatchItem(const char* name, int32 minimumWindows)
	:
	fName(name),
	fMinimumWindows(minimumWindows),
	fBadChecks(0),
	fQuietUntil(0),
	fGaveUp(false),
	fRestarts(0)
{
}


const BString&
WatchItem::Name() const
{
	return fName;
}


WatchAction
WatchItem::Check(const WatchSample& sample, bigtime_t now)
{
	if (now < fQuietUntil)
		return kWatchNothing;
	fGaveUp = false;

	// a program that does not answer cannot be asked for its windows, so that is judged first
	WatchAction action = kWatchRestart;
	int32 needed = kWatchHungChecks;
	if (!sample.running) {
		action = kWatchStart;
		needed = kWatchDownChecks;
	} else if (sample.responding) {
		if (fMinimumWindows == 0 || sample.windows >= fMinimumWindows) {
			fBadChecks = 0;
			return kWatchNothing;
		}
		needed = kWatchIncompleteChecks;
	}

	fBadChecks++;
	if (fBadChecks < needed)
		return kWatchNothing;
	fBadChecks = 0;

	// the starts of the last few minutes: more than a few mean a crash as it starts
	size_t kept = 0;
	for (size_t i = 0; i < fRestartTimes.size(); i++) {
		if (now - fRestartTimes[i] < kWatchLoopWindow)
			fRestartTimes[kept++] = fRestartTimes[i];
	}
	fRestartTimes.resize(kept);
	if (static_cast<int32>(fRestartTimes.size()) >= kWatchMaxRestarts) {
		fRestartTimes.clear();
		fQuietUntil = now + kWatchGiveUpTime;
		fGaveUp = true;
		return kWatchGiveUp;
	}

	fRestartTimes.push_back(now);
	fRestarts++;
	fQuietUntil = now + kWatchStartupGrace;
	return action;
}


int32
WatchItem::Restarts() const
{
	return fRestarts;
}


bool
WatchItem::GaveUp() const
{
	return fGaveUp;
}


std::vector<WatchEntry>
WatchedPrograms(const char* layout, const char* look)
{
	std::vector<WatchEntry> programs;

	WatchEntry bar;
	bar.sharesSignature = true;
	bar.signature = kDeskbarSignature;
	if (strcmp(layout, "deskbar") == 0) {
		bar.name = "Deskbar";
		bar.path = "/boot/system/Deskbar";
		bar.minimumWindows = 0;
	} else {
		// the dock and the top bar are two windows of one program
		bar.name = "NocturneDock";
		bar.path = "NocturneDock";
		bar.minimumWindows = 2;
	}
	programs.push_back(bar);

	WatchEntry tracker;
	tracker.name = "Tracker";
	tracker.signature = kTrackerSignature;
	tracker.path = "/boot/system/Tracker";
	tracker.minimumWindows = 0;
	tracker.sharesSignature = false;
	programs.push_back(tracker);

	if (strcmp(look, "stock") != 0) {
		WatchEntry launcher;
		launcher.name = "NocturneLauncher";
		launcher.signature = "application/x-vnd.Nocturne-Launcher";
		launcher.path = "NocturneLauncher";
		launcher.minimumWindows = 0;
		launcher.sharesSignature = false;
		programs.push_back(launcher);

		WatchEntry guard;
		guard.name = "NocturneFolderGuard";
		guard.signature = "application/x-vnd.Nocturne-FolderGuard";
		guard.path = "NocturneFolderGuard";
		guard.minimumWindows = 0;
		guard.sharesSignature = false;
		programs.push_back(guard);
	}
	return programs;
}


bool
IsRightProgram(const WatchEntry& entry, const char* runningName)
{
	if (!entry.sharesSignature)
		return true;
	return runningName != NULL && entry.name == runningName;
}
