/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// nocturne_sysicons: gives the boot disk and the Trash their Nocturne icons, and the files and
// folders theirs (see NocturneFileIcons.h), or puts Haiku's icons back. The dock and the
// launcher draw the Nocturne icons of Haiku's own programs by themselves, see
// NocturneSystemIcons.h.
//   nocturne_sysicons            the Nocturne icons
//   nocturne_sysicons --restore  Haiku's icons

#include <stdio.h>
#include <string.h>

#include "NocturneFileIcons.h"
#include "NocturneLog.h"
#include "NocturneSystemIcons.h"


int
main(int argc, char** argv)
{
	Nocturne::Log::Start("nocturne_sysicons");
	try {
		if (argc > 1 && strcmp(argv[1], "--restore") == 0) {
			Nocturne::RestoreSystemIcons();
			Nocturne::RestoreFileIcons();
			Nocturne::Log::Info("Haiku's icons are back");
		} else if (argc > 1) {
			fprintf(stderr, "usage: nocturne_sysicons [--restore]\n");
			Nocturne::Log::Stop();
			return 1;
		} else {
			Nocturne::ApplySystemIcons();
			Nocturne::ApplyFileIcons();
			Nocturne::Log::Info("the Nocturne icons are set");
		}
	} catch (...) {
		Nocturne::Log::Exception("main");
		return 1;
	}
	Nocturne::Log::Stop();
	return 0;
}
