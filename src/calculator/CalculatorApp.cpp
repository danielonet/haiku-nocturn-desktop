/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "CalculatorApp.h"

#include "CalculatorWindow.h"


static const char* kSignature = "application/x-vnd.Nocturne-Calculator";


CalculatorApp::CalculatorApp()
	:
	BApplication(kSignature)
{
}


void
CalculatorApp::ReadyToRun()
{
	Nocturne::Log::Info("ready");
	(new CalculatorWindow())->Show();
}
