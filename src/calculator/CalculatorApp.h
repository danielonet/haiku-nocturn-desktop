/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef CALCULATOR_APP_H
#define CALCULATOR_APP_H


#include <Application.h>

#include "NocturneLog.h"


class CalculatorApp : public BApplication {
public:
	NOCTURNE_GUARDED_DISPATCH(BApplication, "CalculatorApp")
	CalculatorApp();
	virtual void ReadyToRun();
};


#endif	// CALCULATOR_APP_H
