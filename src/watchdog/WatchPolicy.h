/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef WATCH_POLICY_H
#define WATCH_POLICY_H


// The rules of Nocturne Watchdog: what to watch, and when what it sees means that a program has
// to be started again. No roster, no windows and no clock here, so it can be tested.

#include <vector>

#include <OS.h>
#include <String.h>
#include <SupportDefs.h>


// A problem has to be seen on this many checks in a row before anything is done, so that a
// program that is only being replaced (an upgrade, a switch of the layout) is left alone.
static const int32 kWatchDownChecks = 2;
static const int32 kWatchIncompleteChecks = 3;
static const int32 kWatchHungChecks = 5;

// After a start the program has this long to come up before it is judged again.
static const bigtime_t kWatchStartupGrace = 15000000;

// A program that has to be started more than kWatchMaxRestarts times in kWatchLoopWindow is
// crashing as it starts: it is left alone for kWatchGiveUpTime, and the bar is replaced.
static const int32 kWatchMaxRestarts = 5;
static const bigtime_t kWatchLoopWindow = 300000000;
static const bigtime_t kWatchGiveUpTime = 600000000;


enum WatchAction {
	kWatchNothing = 0,
	// not running: start it
	kWatchStart,
	// running but wrong (hung, or part of it is missing): stop it, then start it
	kWatchRestart,
	// it keeps crashing: stop trying for a while
	kWatchGiveUp
};


// What one look at a program found.
struct WatchSample {
	// the right program is running (not another program with the same signature)
	bool running;
	// it answered a request in time
	bool responding;
	// how many windows it has
	int32 windows;
};


// One program that is watched.
class WatchItem {
public:
								WatchItem(const char* name, int32 minimumWindows);

			const BString&		Name() const;

			// Call once for every look. Returns what to do about it.
			WatchAction			Check(const WatchSample& sample, bigtime_t now);

			int32				Restarts() const;
			bool				GaveUp() const;

private:
			BString				fName;
			int32				fMinimumWindows;
			int32				fBadChecks;
			bigtime_t			fQuietUntil;
			std::vector<bigtime_t> fRestartTimes;
			bool				fGaveUp;
			int32				fRestarts;
};


// What has to be there: a program, how to find it and how to start it.
struct WatchEntry {
	BString		name;
	BString		signature;
	// where the program is, relative to the Nocturne apps folder, or an absolute path
	BString		path;
	int32		minimumWindows;
	// the program holds the signature of another one: the Deskbar's
	bool		sharesSignature;
};

// The programs for the settings: the layout ("dock" or "deskbar") and the look ("nocturne" or
// "stock"). The bar is the dock and the top bar in one program, or the Deskbar. Tracker always.
// The launcher and the folder guard only belong to the Nocturne look.
std::vector<WatchEntry> WatchedPrograms(const char* layout, const char* look);

// True when the program found under the signature is the one meant: the dock runs under the
// signature of the Deskbar, so the signature alone does not tell them apart.
bool IsRightProgram(const WatchEntry& entry, const char* runningName);


#endif	// WATCH_POLICY_H
