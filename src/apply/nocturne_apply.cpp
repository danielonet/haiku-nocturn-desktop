// nocturne_apply: reads ~/config/settings/Nocturne/appearance and applies the
// palette and accent to the running system. Run at login (see user_launch).
//   nocturne_apply            apply the saved settings
//   nocturne_apply dark|sepia [accent]   apply and save
//   nocturne_apply stock      apply Haiku's default colors
#include <Application.h>
#include <InterfaceDefs.h>
#include <Message.h>
#include <stdio.h>
#include <string.h>

#include "NocturnePalette.h"
#include "NocturneSettings.h"

using namespace Nocturne;

int
main(int argc, char** argv)
{
	BApplication app("application/x-vnd.Nocturne-Apply");
	Settings s("appearance");
	s.Load();

	if (argc > 1 && strcmp(argv[1], "stock") == 0) {
		set_ui_colors(NULL);
		s.Set("palette", "stock");
		s.Save();
		puts("Stock Haiku colors restored.");
		return 0;
	}
	if (argc > 1) {
		s.Set("palette", argv[1]);
		if (argc > 2)
			s.Set("accent", argv[2]);
		s.Save();
	}
	BString palette = s.Get("palette", "dark");
	if (palette == "stock") {
		set_ui_colors(NULL);
		puts("Stock Haiku colors restored.");
		return 0;
	}
	PaletteKind kind = KindFromName(palette.String());
	int accent = AccentIndexFor(s.Get("accent", "Yellow").String());
	ApplyPalette(kind, accent);
	printf("Applied %s with accent %s.\n", NameForKind(kind),
		kAccentNames[accent]);
	return 0;
}
