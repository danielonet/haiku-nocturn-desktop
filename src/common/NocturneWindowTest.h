/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_WINDOW_TEST_H
#define NOCTURNE_WINDOW_TEST_H


// Builds a window of an app the way the app does, shows it off screen, lets it draw and quits
// it. It finds crashes in constructors, layouts and the first draw without a person, and checks
// that the window has a size. A test program makes one BApplication (WindowTestApplication) and
// calls ShowAndQuit() for each window, then ends with "return NocturneWindowTest::Finish();". It
// needs the window server, so it runs on Haiku, on the desktop of the VM.

#include <stdio.h>
#include <string.h>

#include <Application.h>
#include <Screen.h>
#include <View.h>
#include <Window.h>

#include <OS.h>

#include "NocturneTest.h"


namespace NocturneWindowTest {


// The threads of the program that are neither its main thread nor the thread of a window (a
// window thread is named "w>" and the title). What is left are the jobs the windows started.
static inline int32
JobThreadCount()
{
	team_info team;
	if (get_team_info(B_CURRENT_TEAM, &team) != B_OK)
		return 0;

	int32 count = 0;
	thread_info info;
	int32 cookie = 0;
	while (get_next_thread_info(B_CURRENT_TEAM, &cookie, &info) == B_OK) {
		if (info.thread == team.team || strncmp(info.name, "w>", 2) == 0)
			continue;
		count++;
	}
	return count;
}


class WindowTestApplication : public BApplication {
public:
	WindowTestApplication()
		:
		BApplication("application/x-vnd.Nocturne-WindowTest")
	{
	}
};


// How long a window gets to lay out and draw before it is looked at.
static const bigtime_t kDrawTime = 400000;


// The window is shown far outside the screen, so the test does not flash windows on the
// desktop of the VM. `name` is for the report.
static inline void
ShowAndQuit(BWindow* window, const char* name)
{
	char what[256];
	if (window == NULL) {
		snprintf(what, sizeof(what), "%s could be built", name);
		NocturneTestReport(false, __FILE__, __LINE__, what);
		return;
	}

	window->MoveTo(-6000, -6000);
	window->Show();
	snooze(kDrawTime);

	if (window->Lock()) {
		BRect bounds = window->Bounds();
		snprintf(what, sizeof(what), "%s has a size (%.0f x %.0f)", name, bounds.Width() + 1,
			bounds.Height() + 1);
		NocturneTestReport(bounds.IsValid() && bounds.Width() >= 20 && bounds.Height() >= 20,
			__FILE__, __LINE__, what);

		snprintf(what, sizeof(what), "%s is not hidden", name);
		NocturneTestReport(!window->IsHidden(), __FILE__, __LINE__, what);

		window->Quit();
	} else {
		snprintf(what, sizeof(what), "%s could be locked", name);
		NocturneTestReport(false, __FILE__, __LINE__, what);
	}
}


// Ends the test. A window starts jobs (the launcher scans the applications in a thread of its
// own), and a program that returns from main() while one still runs can hang in its exit, with
// the main thread and the job both waiting (seen on RenkuOS in 14 of 40 runs of
// LauncherWindowsTest). So this waits, up to 30 seconds, until the jobs are gone, and notes it
// when one is not.
static inline int
Finish()
{
	bigtime_t end = system_time() + 30000000;
	while (JobThreadCount() > 0 && system_time() < end)
		snooze(100000);
	// a job that waits for the network can outlast this and is not an error of the window
	if (JobThreadCount() > 0)
		printf("note: %d job thread(s) still run after 30 seconds\n", (int)JobThreadCount());
	return NocturneTestResult();
}


}	// namespace NocturneWindowTest


#endif	// NOCTURNE_WINDOW_TEST_H
