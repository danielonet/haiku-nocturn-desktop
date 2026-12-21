/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Checks the logic of the Nocturne dock and top bar that needs neither a window nor the window
// server: the window list text, the windows of one desktop and the key map abbreviation:
// `make test`, then ./DockTest.


#include "DockWindows.h"
#include "Keymaps.h"

#include "NocturneTest.h"


static WindowEntry
MakeWindow(int32 token, const char* name, uint32 workspaces, bool minimized)
{
	WindowEntry entry;
	entry.token = token;
	entry.team = 1;
	entry.name = name;
	entry.workspaces = workspaces;
	entry.minimized = minimized;
	return entry;
}


static void
TestWindowSignature()
{
	std::vector<WindowEntry> windows;
	NOCTURNE_CHECK_STRING(WindowSignature(windows, 0).String(), "desktop 0\n");
	NOCTURNE_CHECK_STRING(WindowSignature(windows, 3).String(), "desktop 3\n");

	windows.push_back(MakeWindow(12, "Terminal", 1, false));
	windows.push_back(MakeWindow(15, "Notes", 2, true));
	NOCTURNE_CHECK_STRING(WindowSignature(windows, 1).String(),
		"desktop 1\n12@1:Terminal\n15m@2:Notes\n");

	// each of the changes the dock reacts to gives another text
	BString before = WindowSignature(windows, 0);
	NOCTURNE_CHECK(before != WindowSignature(windows, 1));
	windows[0].name = "Terminal 2";
	NOCTURNE_CHECK(before != WindowSignature(windows, 0));
	windows[0].name = "Terminal";
	NOCTURNE_CHECK(before == WindowSignature(windows, 0));
	windows[1].minimized = false;
	NOCTURNE_CHECK(before != WindowSignature(windows, 0));
	windows[1].minimized = true;
	windows[1].workspaces = 4;
	NOCTURNE_CHECK(before != WindowSignature(windows, 0));
	windows.pop_back();
	NOCTURNE_CHECK(before != WindowSignature(windows, 0));
}


static void
TestWindowsOnDesktop()
{
	std::vector<WindowEntry> windows;
	windows.push_back(MakeWindow(1, "first", 1, false));
	windows.push_back(MakeWindow(2, "second", 2, false));
	windows.push_back(MakeWindow(3, "both", 3, false));
	windows.push_back(MakeWindow(4, "all", 0xffffffff, false));
	windows.push_back(MakeWindow(5, "fourth", 8, false));

	std::vector<WindowEntry> here = WindowsOnDesktop(windows, 0);
	NOCTURNE_CHECK(here.size() == 3);
	NOCTURNE_CHECK(here[0].token == 1 && here[1].token == 3 && here[2].token == 4);

	here = WindowsOnDesktop(windows, 1);
	NOCTURNE_CHECK(here.size() == 3);
	NOCTURNE_CHECK(here[0].token == 2 && here[1].token == 3);

	here = WindowsOnDesktop(windows, 3);
	NOCTURNE_CHECK(here.size() == 2);
	NOCTURNE_CHECK(here[0].token == 4 && here[1].token == 5);

	here = WindowsOnDesktop(windows, 2);
	NOCTURNE_CHECK(here.size() == 1);
	NOCTURNE_CHECK(WindowsOnDesktop(std::vector<WindowEntry>(), 0).empty());
}


static void
TestKeymapAbbreviation()
{
	NOCTURNE_CHECK_STRING(KeymapAbbreviation("US-International").String(), "US");
	NOCTURNE_CHECK_STRING(KeymapAbbreviation("German").String(), "GER");
	NOCTURNE_CHECK_STRING(KeymapAbbreviation("Brazilian (ABNT2)").String(), "BRA");
	NOCTURNE_CHECK_STRING(KeymapAbbreviation("de").String(), "DE");
	NOCTURNE_CHECK_STRING(KeymapAbbreviation("French Canadian").String(), "FRE");
	NOCTURNE_CHECK_STRING(KeymapAbbreviation("").String(), "");
	NOCTURNE_CHECK_STRING(KeymapAbbreviation("-x").String(), "");
}


int
main()
{
	TestWindowSignature();
	TestWindowsOnDesktop();
	TestKeymapAbbreviation();
	return NocturneTestResult();
}
