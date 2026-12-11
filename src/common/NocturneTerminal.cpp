/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NocturneTerminal.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <Directory.h>
#include <FindDirectory.h>
#include <Path.h>
#include <String.h>

#include <vector>

#include "NocturneFonts.h"
#include "NocturnePaths.h"
#include "NocturneSettings.h"

namespace Nocturne {

struct TerminalEntry {
	BString key;
	BString value;
};

typedef std::vector<TerminalEntry> TerminalEntries;


// The font keys, then the colors of a theme: all of these are Nocturne's.
static const char* const kFontKeys[] = {"Half font family", "Half font style", "Half font size"};
static const char* const kColorKeys[] = {"Text", "Background", "Text under Cursor", "Cursor",
	"Selected text", "Selected background", "ANSI black color", "ANSI red color",
	"ANSI green color", "ANSI yellow color", "ANSI blue color", "ANSI magenta color",
	"ANSI cyan color", "ANSI white color", "ANSI bright black color", "ANSI bright red color",
	"ANSI bright green color", "ANSI bright yellow color", "ANSI bright blue color",
	"ANSI bright magenta color", "ANSI bright cyan color", "ANSI bright white color"};


static bool
IsNocturneKey(const BString& key)
{
	for (size_t i = 0; i < sizeof(kFontKeys) / sizeof(kFontKeys[0]); i++) {
		if (key == kFontKeys[i])
			return true;
	}
	for (size_t i = 0; i < sizeof(kColorKeys) / sizeof(kColorKeys[0]); i++) {
		if (key == kColorKeys[i])
			return true;
	}
	return false;
}


// Reads a file of lines like: "Text", "230, 232, 236"
static void
ReadEntries(const char* path, TerminalEntries& entries)
{
	FILE* file = fopen(path, "r");
	if (file == NULL)
		return;
	char line[512];
	while (fgets(line, sizeof(line), file) != NULL) {
		BString text(line);
		text.Trim();
		int32 keyEnd = text.FindFirst("\", \"");
		if (text.ByteAt(0) != '"' || keyEnd < 0 || text.ByteAt(text.Length() - 1) != '"')
			continue;
		TerminalEntry entry;
		text.CopyInto(entry.key, 1, keyEnd - 1);
		text.CopyInto(entry.value, keyEnd + 4, text.Length() - keyEnd - 5);
		entries.push_back(entry);
	}
	fclose(file);
}


static void
SetEntry(TerminalEntries& entries, const char* key, const char* value)
{
	for (size_t i = 0; i < entries.size(); i++) {
		if (entries[i].key == key) {
			entries[i].value = value;
			return;
		}
	}
	TerminalEntry entry;
	entry.key = key;
	entry.value = value;
	entries.push_back(entry);
}


static status_t
DefaultPath(BPath& path)
{
	status_t status = find_directory(B_USER_SETTINGS_DIRECTORY, &path, true);
	if (status != B_OK)
		return status;
	path.Append("Terminal");
	create_directory(path.Path(), 0755);
	return path.Append("Default");
}


static status_t
WriteEntries(const BPath& path, const TerminalEntries& entries)
{
	FILE* file = fopen(path.Path(), "w");
	if (file == NULL)
		return B_ERROR;
	for (size_t i = 0; i < entries.size(); i++)
		fprintf(file, "\"%s\", \"%s\"\n", entries[i].key.String(), entries[i].value.String());
	fclose(file);
	return B_OK;
}


static BString
ColorText(rgb_color color)
{
	BString text;
	text << static_cast<int32>(color.red) << ", " << static_cast<int32>(color.green) << ", "
		 << static_cast<int32>(color.blue);
	return text;
}


static void
SetFont(TerminalEntries& entries, int32 fontSetIndex)
{
	if (fontSetIndex < 0 || fontSetIndex >= kFontSetCount)
		return;
	const FontSet& set = kFontSets[fontSetIndex];
	if (!FontSetAvailable(set))
		return;
	SetEntry(entries, "Half font family", set.fixedFamily);
	SetEntry(entries, "Half font style", set.fixedStyle);
	SetEntry(entries, "Half font size", "12");
}


status_t
ApplyTerminalLook(PaletteKind kind, int32 accentIndex)
{
	BPath path;
	if (DefaultPath(path) != B_OK)
		return B_ERROR;
	TerminalEntries entries;
	ReadEntries(path.Path(), entries);

	// the colors come from the theme files the installer put in Terminal's Themes folder
	const char* themeName = "Nocturne Dark";
	if (kind == kSepia)
		themeName = "Nocturne Sepia";
	else if (kind == kDracula)
		themeName = "Nocturne Dracula";
	BString relative("data/Terminal/Themes/");
	relative << themeName;
	BPath theme;
	FindNocturneFile(relative.String(), theme);
	TerminalEntries colors;
	ReadEntries(theme.Path(), colors);

	Palette palette = PaletteFor(kind, accentIndex);
	if (colors.empty()) {
		// no theme file: the main colors still follow the palette
		SetEntry(colors, "Text", ColorText(palette.text));
		SetEntry(colors, "Background", ColorText(palette.input));
		SetEntry(colors, "Text under Cursor", ColorText(palette.input));
		SetEntry(colors, "Cursor", ColorText(palette.accent));
		SetEntry(colors, "Selected text", ColorText(palette.onTab));
		SetEntry(colors, "Selected background", ColorText(palette.accent));
	}
	SetEntry(colors, "Cursor", ColorText(palette.accent).String());
	SetEntry(colors, "Selected background", ColorText(palette.accent).String());

	for (size_t i = 0; i < colors.size(); i++) {
		if (IsNocturneKey(colors[i].key))
			SetEntry(entries, colors[i].key.String(), colors[i].value.String());
	}

	Settings appearance("appearance");
	appearance.Load();
	SetFont(entries, appearance.GetInt("fontset", 0));

	Settings terminal("terminal");
	terminal.Set("look", "nocturne");
	terminal.Save();
	return WriteEntries(path, entries);
}


status_t
ApplyTerminalFont(int32 fontSetIndex)
{
	Settings terminal("terminal");
	terminal.Load();
	if (terminal.Get("look", "") != "nocturne")
		return B_OK;
	BPath path;
	if (DefaultPath(path) != B_OK)
		return B_ERROR;
	TerminalEntries entries;
	ReadEntries(path.Path(), entries);
	SetFont(entries, fontSetIndex);
	return WriteEntries(path, entries);
}


status_t
RestoreTerminalLook()
{
	BPath path;
	if (DefaultPath(path) != B_OK)
		return B_ERROR;
	TerminalEntries entries;
	ReadEntries(path.Path(), entries);

	TerminalEntries kept;
	for (size_t i = 0; i < entries.size(); i++) {
		if (!IsNocturneKey(entries[i].key))
			kept.push_back(entries[i]);
	}
	Settings terminal("terminal");
	terminal.Set("look", "stock");
	terminal.Save();
	if (kept.empty()) {
		// nothing of the user's own is left in it: Terminal starts from its built-in defaults
		return unlink(path.Path()) == 0 || errno == ENOENT ? B_OK : B_ERROR;
	}
	return WriteEntries(path, kept);
}

}	// namespace Nocturne
