/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_WINDOW_TEST_H
#define NOCTURNE_WINDOW_TEST_H


// Builds a window of an app the way the app does, shows it off screen, lets it draw and quits
// it. It finds crashes in constructors, layouts and the first draw without a person, and checks
// that the window has a size. A test program makes one BApplication (WindowTestApplication) and
// calls ShowAndQuit() for each window, then ends with "return NocturneTestResult();". It needs
// the window server, so it runs on Haiku, on the desktop of the VM.

#include <Application.h>
#include <Screen.h>
#include <View.h>
#include <Window.h>

#include <OS.h>

#include "NocturneTest.h"


namespace NocturneWindowTest {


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


}	// namespace NocturneWindowTest


#endif	// NOCTURNE_WINDOW_TEST_H
