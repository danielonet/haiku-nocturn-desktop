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

#include "ApplyArguments.h"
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

	ApplyRequest request = ParseApplyArguments(argc, argv);
	if (request.action == kApplyInvalid) {
		fprintf(stderr, "nocturne_apply: %s\n", request.problem.String());
		fprintf(stderr, "usage: nocturne_apply [dark|sepia|dracula [accent]] | stock | saver"
			" | fonts N\n");
		return 1;
	}
	if (request.action == kApplyStock) {
		ApplyStockColors();
		s.Set("palette", "stock");
		s.Save();
		puts("Stock Haiku colors restored.");
		return 0;
	}
	if (request.action == kApplySaver) {
		if (EnableHaikuScreenSaver("Nocturne"))
			puts("Haiku's screen saver is on.");
		else
			puts("Haiku's screen saver was on already.");
		return 0;
	}
	if (request.action == kApplyFonts) {
		int32 index = request.fontSet;
		bool ok = ApplyFontSet(index, 12);
		printf("font set %d: %s\n", static_cast<int>(index), ok ? "applied" : "not installed");
		if (ok) {
			s.SetInt("fontset", index);
			s.Save();
		}
		return ok ? 0 : 1;
	}
	if (request.action == kApplyPalette) {
		s.Set("palette", request.palette.String());
		if (request.accent.Length() > 0)
			s.Set("accent", request.accent.String());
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
