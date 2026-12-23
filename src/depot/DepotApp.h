/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef DEPOT_APP_H
#define DEPOT_APP_H


#include <Application.h>

#include "NocturneLog.h"


class DepotApp : public BApplication {
public:
	NOCTURNE_GUARDED_DISPATCH(BApplication, "DepotApp")
								DepotApp();

	virtual	void				ReadyToRun();
};


#endif	// DEPOT_APP_H
