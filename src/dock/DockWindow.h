/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef DOCK_WINDOW_H
#define DOCK_WINDOW_H


#include <SupportDefs.h>
#include <Window.h>

#include "NocturneLog.h"


class DockWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "DockWindow")
	DockWindow();
	virtual void WorkspaceActivated(int32 workspace, bool active);
};


#endif	// DOCK_WINDOW_H
