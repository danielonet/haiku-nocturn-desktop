/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef VITALS_APP_H
#define VITALS_APP_H


#include <Application.h>

#include "NocturneLog.h"


class VitalsApp : public BApplication {
public:
	NOCTURNE_GUARDED_DISPATCH(BApplication, "VitalsApp")
	VitalsApp(int32 page);
	virtual void ReadyToRun();

private:
	int32 fPage;
};


#endif	// VITALS_APP_H
