/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "DockWindow.h"

#include <SupportDefs.h>
#include <Window.h>

#include "DockDefs.h"
#include "DockView.h"


DockWindow::DockWindow()
	:
	BWindow(BRect(0, 0, 400, 66), "Nocturne Dock", B_NO_BORDER_WINDOW_LOOK,
		B_FLOATING_ALL_WINDOW_FEEL,
		B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_AVOID_FOCUS | B_ASYNCHRONOUS_CONTROLS,
		B_ALL_WORKSPACES)
{
	AddChild(new DockView());
}


void
DockWindow::WorkspaceActivated(int32 workspace, bool active)
{
	// the dock lists the apps of the desktop shown, so it does not wait for its next check
	if (active)
		PostMessage(kDockMsgWatchWindows, ChildAt(0));
}
