/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Settings: one app for every part of the desktop. Pages for
// Appearance, Layout, Launcher, Screen saver, Apps and Reset. Changes apply
// right away. Settings live in ~/config/settings/Nocturne, one file per
// component, watched by the component that reads it.



#include "NocturneLog.h"
#include "SettingsApp.h"


int
main()
{
	Nocturne::Log::Start("NocturneSettings");
	try {
		SettingsApp app;
		app.Run();
	} catch (...) {
		Nocturne::Log::Exception("main");
		return 1;
	}
	Nocturne::Log::Stop();
	return 0;
}

