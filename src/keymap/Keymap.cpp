/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Keymap: a picture of the keyboard that shows what each key gives in the key map in
// use, the key maps of the system and of the user to pick from, the dead keys, and a switch of
// the Command and Control keys. It follows the colors of the palette: light on Sepia, dark on
// the others. The top bar's keyboard icon opens it.


#include "KeymapApp.h"
#include "NocturneLog.h"


int
main()
{
	Nocturne::Log::Start("NocturneKeymap");
	try {
		KeymapApp app;
		app.Run();
	} catch (...) {
		Nocturne::Log::Exception("main");
		return 1;
	}
	Nocturne::Log::Stop();
	return 0;
}
