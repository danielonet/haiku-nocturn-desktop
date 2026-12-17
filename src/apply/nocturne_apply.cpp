/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// nocturne_apply: reads ~/config/settings/Nocturne/appearance and applies the
// palette and accent to the running system. Run at login (see user_launch).
//   nocturne_apply            apply the saved settings
//   nocturne_apply dark|sepia|dracula [accent]   apply and save
//   nocturne_apply stock      apply Haiku's default colors
//   nocturne_apply fonts N    apply font set N (0 Inter, 1 IBM Plex, 2 DejaVu, 3 Noto)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <Application.h>
#include <InterfaceDefs.h>
#include <Message.h>

#include "NocturneFonts.h"
#include "NocturneLog.h"
#include "NocturnePalette.h"
#include "NocturneSettings.h"

using namespace Nocturne;

static int
Run(int argc, char** argv)
{
	BApplication app("application/x-vnd.Nocturne-Apply");
	Settings s("appearance");
	s.Load();

	if (argc > 1 && strcmp(argv[1], "stock") == 0) {
		ApplyStockColors();
		s.Set("palette", "stock");
		s.Save();
		puts("Stock Haiku colors restored.");
		return 0;
	}
	if (argc > 1 && strcmp(argv[1], "saver") == 0) {
		if (EnableHaikuScreenSaver("Nocturne"))
			puts("Haiku's screen saver is on.");
		else
			puts("Haiku's screen saver was on already.");
		return 0;
	}
	if (argc > 2 && strcmp(argv[1], "fonts") == 0) {
		int32 index = atoi(argv[2]);
		bool ok = ApplyFontSet(index, 12);
		printf("font set %d: %s\n", index, ok ? "applied" : "not installed");
		if (ok) {
			s.SetInt("fontset", index);
			s.Save();
		}
		return ok ? 0 : 1;
	}
	if (argc > 1) {
		s.Set("palette", argv[1]);
		if (argc > 2)
			s.Set("accent", argv[2]);
		s.Save();
	}
	BString palette = s.Get("palette", "dark");
	if (palette == "stock") {
		ApplyStockColors();
		puts("Stock Haiku colors restored.");
		return 0;
	}
	PaletteKind kind = KindFromName(palette.String());
	int32 accent = AccentIndexFor(s.Get("accent", "Amber").String());
	ApplyPalette(kind, accent);
	printf("Applied %s with accent %s.\n", NameForKind(kind), kAccentNames[accent]);
	return 0;
}


int
main(int argc, char** argv)
{
	Nocturne::Log::Start("nocturne_apply");
	BString arguments;
	for (int32 i = 1; i < argc; i++)
		arguments << " " << argv[i];
	Nocturne::Log::Info("run:%s", arguments.String());
	int result = 1;
	try {
		result = Run(argc, argv);
	} catch (...) {
		Nocturne::Log::Exception("main");
	}
	if (result != 0)
		Nocturne::Log::Error("failed with status %d", static_cast<int>(result));
	Nocturne::Log::Stop();
	return result;
}
