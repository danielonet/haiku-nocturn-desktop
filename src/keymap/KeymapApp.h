/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef KEYMAP_APP_H
#define KEYMAP_APP_H


#include <Application.h>

#include "NocturneLog.h"


class KeymapApp : public BApplication {
public:
	NOCTURNE_GUARDED_DISPATCH(BApplication, "KeymapApp")
								KeymapApp();

	virtual	void				ReadyToRun();
};


#endif	// KEYMAP_APP_H
