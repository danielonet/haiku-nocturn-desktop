/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Builds the Calculator window off screen and quits it (needs the window server).

#include "CalculatorWindow.h"

#include "NocturneWindowTest.h"


int
main()
{
	NocturneWindowTest::WindowTestApplication application;
	NocturneWindowTest::ShowAndQuit(new CalculatorWindow(), "CalculatorWindow");
	return NocturneTestResult();
}
