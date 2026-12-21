/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "TopBarWindow.h"

#include <Screen.h>
#include <Window.h>

#include "TopBarView.h"


TopBarWindow::TopBarWindow()
	:
	BWindow(BRect(0, 0, BScreen().Frame().Width(), 29), "Nocturne Top Bar",
		B_NO_BORDER_WINDOW_LOOK, B_FLOATING_ALL_WINDOW_FEEL,
		B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_AVOID_FOCUS | B_ASYNCHRONOUS_CONTROLS,
		B_ALL_WORKSPACES)
{
	AddChild(new TopBarView(Bounds()));
}
