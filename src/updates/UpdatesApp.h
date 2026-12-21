/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef UPDATES_APP_H
#define UPDATES_APP_H


#include <Application.h>

#include "NocturneLog.h"


class UpdatesApp : public BApplication {
public:
	NOCTURNE_GUARDED_DISPATCH(BApplication, "UpdatesApp")
	UpdatesApp();
	virtual void ReadyToRun();
};


#endif	// UPDATES_APP_H
