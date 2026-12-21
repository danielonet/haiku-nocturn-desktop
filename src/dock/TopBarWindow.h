/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef TOP_BAR_WINDOW_H
#define TOP_BAR_WINDOW_H


#include <Window.h>

#include "NocturneLog.h"


class TopBarWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "TopBarWindow")
	TopBarWindow();
};


#endif	// TOP_BAR_WINDOW_H
