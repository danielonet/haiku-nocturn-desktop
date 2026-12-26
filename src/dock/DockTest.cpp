/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Checks the logic of the Nocturne dock and top bar that needs neither a window nor the window
// server: the window list text, the windows of one desktop and the key map abbreviation:
// `make test`, then ./DockTest.


#include <math.h>

#include "DockMagnifier.h"
#include "DockWindows.h"
#include "Keymaps.h"
#include "LaunchTracker.h"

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
	entry.zoomable = true;
	return entry;
}


static void
TestHasOwnTile()
{
	std::vector<WindowEntry> windows;
	windows.push_back(MakeWindow(1, "Depot", 1, false));
	windows.push_back(MakeWindow(2, "Details", 1, false));
	windows[1].zoomable = false;
	NOCTURNE_CHECK(HasOwnTile(windows, 0));
	NOCTURNE_CHECK(!HasOwnTile(windows, 1));

	// a dialog of another app, or an app that has nothing else, keeps its tile
	windows[1].team = 2;
	NOCTURNE_CHECK(HasOwnTile(windows, 1));
	windows[1].team = 1;
	windows[0].zoomable = false;
	NOCTURNE_CHECK(HasOwnTile(windows, 0));
	NOCTURNE_CHECK(HasOwnTile(windows, 1));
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


static bool
Near(float actual, float expected)
{
	return fabsf(actual - expected) < 0.01f;
}


// The start tile, a separator and six tiles, 38 wide with 6 between them, like the dock.
static std::vector<MagnifySlot>
MakeSlots()
{
	std::vector<MagnifySlot> slots;
	float left = 40;
	for (int32 i = 0; i < 8; i++) {
		MagnifySlot slot;
		slot.valid = true;
		slot.grows = i != 1;
		slot.left = left;
		slot.width = i == 1 ? 1 : 38;
		left += slot.width + 6;
		slots.push_back(slot);
	}
	return slots;
}


// Runs the animation to its end.
static void
Settle(DockMagnifier& magnifier)
{
	for (int32 i = 0; i < 1000 && magnifier.Step(0.1f); i++)
		;
}


static void
TestMagnifierWave()
{
	std::vector<MagnifySlot> slots = MakeSlots();
	DockMagnifier magnifier;
	magnifier.SetGrowth(14);
	magnifier.SetSlots(slots);

	// nothing under the mouse: every tile is where it is at rest
	NOCTURNE_CHECK(magnifier.IsResting());
	NOCTURNE_CHECK(!magnifier.Step(0.1f));
	for (int32 i = 0; i < 8; i++) {
		MagnifiedSlot slot = magnifier.SlotAt(i);
		NOCTURNE_CHECK(Near(slot.left, slots[i].left) && Near(slot.width, slots[i].width));
		NOCTURNE_CHECK(Near(slot.extra, 0));
	}

	// the tile in the middle grows by the whole growth, the next ones by half and a fifth
	magnifier.SetCenter(5);
	NOCTURNE_CHECK(!magnifier.IsResting());
	Settle(magnifier);
	NOCTURNE_CHECK(magnifier.IsResting());
	NOCTURNE_CHECK(Near(magnifier.SlotAt(5).extra, 14));
	NOCTURNE_CHECK(Near(magnifier.SlotAt(4).extra, 7) && Near(magnifier.SlotAt(6).extra, 7));
	NOCTURNE_CHECK(Near(magnifier.SlotAt(3).extra, 2.8f) && Near(magnifier.SlotAt(7).extra, 2.8f));
	NOCTURNE_CHECK(Near(magnifier.SlotAt(2).extra, 0) && Near(magnifier.SlotAt(0).extra, 0));
	NOCTURNE_CHECK(Near(magnifier.SlotAt(5).width, 52));

	// the tiles touch no more than before: the gap between neighbours stays the same
	for (int32 i = 2; i < 7; i++) {
		MagnifiedSlot first = magnifier.SlotAt(i);
		MagnifiedSlot second = magnifier.SlotAt(i + 1);
		NOCTURNE_CHECK(Near(second.left - (first.left + first.width), 6));
	}

	// the row stays inside the room the bar keeps at both ends, which is what keeps the bar
	// from changing its width
	float slack = DockMagnifier::SlackFor(14);
	NOCTURNE_CHECK(Near(slack, 33.6f));
	for (int32 center = 0; center < 8; center++) {
		if (center == 1)
			continue;
		magnifier.SetCenter(center);
		Settle(magnifier);
		MagnifiedSlot first = magnifier.SlotAt(0);
		MagnifiedSlot last = magnifier.SlotAt(7);
		NOCTURNE_CHECK(first.left >= slots[0].left - slack / 2 - 0.01f);
		NOCTURNE_CHECK(
			last.left + last.width <= slots[7].left + slots[7].width + slack / 2 + 0.01f);
	}

	// a tile in the middle of the row does not move under the mouse, one at the end only a little
	magnifier.SetCenter(4);
	Settle(magnifier);
	float restMiddle = slots[4].left + slots[4].width / 2;
	MagnifiedSlot grown = magnifier.SlotAt(4);
	NOCTURNE_CHECK(fabsf(grown.left + grown.width / 2 - restMiddle) < 5);
	magnifier.SetCenter(0);
	Settle(magnifier);
	grown = magnifier.SlotAt(0);
	NOCTURNE_CHECK(fabsf(grown.left + grown.width / 2 - (slots[0].left + slots[0].width / 2)) < 8);

	// the mouse leaves: back to rest
	magnifier.SetCenter(-1);
	Settle(magnifier);
	for (int32 i = 0; i < 8; i++)
		NOCTURNE_CHECK(Near(magnifier.SlotAt(i).left, slots[i].left));
}


static void
TestMagnifierRules()
{
	std::vector<MagnifySlot> slots = MakeSlots();
	DockMagnifier magnifier;
	magnifier.SetGrowth(14);
	magnifier.SetSlots(slots);

	// a separator is no center, and it does not count as a step away from the center
	magnifier.SetCenter(1);
	NOCTURNE_CHECK(magnifier.Center() == -1);
	magnifier.SetCenter(0);
	Settle(magnifier);
	NOCTURNE_CHECK(Near(magnifier.SlotAt(2).extra, 7));
	NOCTURNE_CHECK(Near(magnifier.SlotAt(1).extra, 0));
	NOCTURNE_CHECK(Near(magnifier.SlotAt(3).extra, 2.8f));
	magnifier.SetCenter(99);
	NOCTURNE_CHECK(magnifier.Center() == -1);

	// a tile that is not in sight takes no part
	slots[7].valid = false;
	magnifier.SetSlots(slots);
	magnifier.SetCenter(6);
	Settle(magnifier);
	NOCTURNE_CHECK(Near(magnifier.SlotAt(7).extra, 0));
	NOCTURNE_CHECK(Near(magnifier.SlotAt(6).extra, 14));
	magnifier.SetCenter(7);
	NOCTURNE_CHECK(magnifier.Center() == -1);

	// a step covers part of the way, and the size is never overshot
	slots[7].valid = true;
	magnifier.SetSlots(slots);
	magnifier.SetCenter(3);
	NOCTURNE_CHECK(magnifier.Step(0.05f));
	float part = magnifier.SlotAt(3).extra;
	NOCTURNE_CHECK(part > 0 && part < 14);
	NOCTURNE_CHECK(magnifier.Step(0.0f));
	NOCTURNE_CHECK(Near(magnifier.SlotAt(3).extra, part));
	Settle(magnifier);
	NOCTURNE_CHECK(Near(magnifier.SlotAt(3).extra, 14));

	// the same tiles after a rebuild keep their sizes, so the row does not jump
	magnifier.SetSlots(slots);
	NOCTURNE_CHECK(magnifier.IsResting());
	NOCTURNE_CHECK(Near(magnifier.SlotAt(3).extra, 14));

	// no growth: the fisheye is off and needs no room
	magnifier.SetGrowth(0);
	Settle(magnifier);
	NOCTURNE_CHECK(Near(magnifier.SlotAt(3).extra, 0));
	NOCTURNE_CHECK(Near(DockMagnifier::SlackFor(0), 0));
	NOCTURNE_CHECK(Near(DockMagnifier::SlackFor(-3), 0));
}


static void
TestLaunchTracker()
{
	LaunchTracker tracker;
	BString terminal("application/x-vnd.Haiku-Terminal");
	BString files("application/x-vnd.Nocturne-Files");
	NOCTURNE_CHECK(!tracker.AnyLaunching(0));

	// no second click starts anything while one app starts
	tracker.Start(terminal, 1000);
	NOCTURNE_CHECK(tracker.IsLaunching(terminal, 2000));
	NOCTURNE_CHECK(!tracker.IsLaunching(files, 2000));
	NOCTURNE_CHECK(tracker.AnyLaunching(2000));

	// starting the same app again does not make it twice
	tracker.Start(terminal, 3000);
	NOCTURNE_CHECK(tracker.Keys().size() == 1);

	// a window, a quit or a failed start ends the wait
	tracker.Finish(terminal);
	NOCTURNE_CHECK(!tracker.AnyLaunching(4000));
	tracker.Finish(files);

	// an app that never shows anything is given up after the timeout
	tracker.Start(files, 0);
	NOCTURNE_CHECK(tracker.AnyLaunching(kLaunchTimeout - 1));
	NOCTURNE_CHECK(!tracker.AnyLaunching(kLaunchTimeout));
	NOCTURNE_CHECK(!tracker.IsLaunching(files, kLaunchTimeout));
	NOCTURNE_CHECK(!tracker.Expire(kLaunchTimeout));
	NOCTURNE_CHECK(tracker.Keys().empty());

	// the blink stays visible and does go down
	float lowest = 1;
	float highest = 0;
	for (bigtime_t t = 0; t < kLaunchBlinkPeriod; t += 10000) {
		float visibility = LaunchTracker::Visibility(t);
		lowest = visibility < lowest ? visibility : lowest;
		highest = visibility > highest ? visibility : highest;
	}
	NOCTURNE_CHECK(lowest >= 0.34f && lowest < 0.4f);
	NOCTURNE_CHECK(highest > 0.99f && highest <= 1.0f);
}


int
main()
{
	TestLaunchTracker();
	TestWindowSignature();
	TestHasOwnTile();
	TestWindowsOnDesktop();
	TestKeymapAbbreviation();
	TestMagnifierWave();
	TestMagnifierRules();
	return NocturneTestResult();
}
