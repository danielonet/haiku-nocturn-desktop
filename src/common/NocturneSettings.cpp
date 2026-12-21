/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NocturneSettings.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <Directory.h>
#include <File.h>
#include <FindDirectory.h>
#include <Path.h>

namespace Nocturne {

status_t
SettingsFolder(BPath& path)
{
	const char* override = getenv("NOCTURNE_SETTINGS_FOLDER");
	if (override != NULL && override[0] != '\0')
		return path.SetTo(override);
	return find_directory(B_USER_SETTINGS_DIRECTORY, &path);
}


Settings::Settings(const char* component)
{
	BPath path;
	SettingsFolder(path);
	path.Append("Nocturne");
	create_directory(path.Path(), 0755);
	path.Append(component);
	fPath = path.Path();
}


status_t
Settings::Load()
{
	fValues.MakeEmpty();
	FILE* f = fopen(fPath.String(), "r");
	if (f == NULL)
		return B_ENTRY_NOT_FOUND;
	char line[1024];
	while (fgets(line, sizeof(line), f) != NULL) {
		char* eq = strchr(line, '=');
		if (line[0] == '#' || eq == NULL)
			continue;
		*eq = '\0';
		char* value = eq + 1;
		size_t n = strlen(value);
		while (n > 0 && (value[n - 1] == '\n' || value[n - 1] == '\r'))
			value[--n] = '\0';
		fValues.RemoveName(line);
		fValues.AddString(line, value);
	}
	// flushed, so a reset right after a change does not leave a damaged file
	fflush(f);
	fsync(fileno(f));
	fclose(f);
	return B_OK;
}


status_t
Settings::Save() const
{
	FILE* f = fopen(fPath.String(), "w");
	if (f == NULL)
		return B_ERROR;
	fprintf(f, "# Nocturne settings. Edit with Nocturne Settings.\n");
	char* name;
	type_code type;
	int32 count;
	for (int32 i = 0; fValues.GetInfo(B_STRING_TYPE, i, &name, &type, &count) == B_OK; i++) {
		const char* value;
		if (fValues.FindString(name, &value) == B_OK)
			fprintf(f, "%s=%s\n", name, value);
	}
	fclose(f);
	return B_OK;
}


BString
Settings::Get(const char* key, const char* fallback) const
{
	const char* value;
	if (fValues.FindString(key, &value) == B_OK)
		return BString(value);
	return BString(fallback);
}


int32
Settings::GetInt(const char* key, int32 fallback) const
{
	const char* value;
	if (fValues.FindString(key, &value) == B_OK)
		return atoi(value);
	return fallback;
}


bool
Settings::GetBool(const char* key, bool fallback) const
{
	const char* value;
	if (fValues.FindString(key, &value) == B_OK)
		return strcmp(value, "on") == 0 || strcmp(value, "1") == 0 || strcmp(value, "true") == 0;
	return fallback;
}


void
Settings::Set(const char* key, const char* value)
{
	fValues.RemoveName(key);
	fValues.AddString(key, value);
}


void
Settings::SetInt(const char* key, int32 value)
{
	char buffer[32];
	snprintf(buffer, sizeof(buffer), "%d", static_cast<int32>(value));
	Set(key, buffer);
}


void
Settings::SetBool(const char* key, bool value)
{
	Set(key, value ? "on" : "off");
}


// Haiku's ScreenSaver preferences and screen_blanker keep their settings in a flattened message.
// "timeflags" has one bit for the screen saver (the others are for the display power saving).
static const int32 kHaikuSaverEnabled = 0x01;
static const char* const kHaikuSaverSettings = "ScreenSaver_settings";


bool
EnableHaikuScreenSaver(const char* module)
{
	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK)
		return false;
	path.Append(kHaikuSaverSettings);

	// without a file the preferences start with these values: saver after 15 minutes, display
	// power saving after 5 more
	BMessage settings;
	BFile file(path.Path(), B_READ_ONLY);
	if (file.InitCheck() != B_OK || settings.Unflatten(&file) != B_OK) {
		settings.MakeEmpty();
		settings.AddInt32("timeflags", 0xf);
		settings.AddInt32("timefade", 900);
		settings.AddInt32("timestandby", 300);
		settings.AddInt32("timesuspend", 300);
		settings.AddInt32("timeoff", 300);
		settings.AddInt32("cornernow", -1);
		settings.AddInt32("cornernever", -1);
		settings.AddBool("lockenable", false);
		settings.AddInt32("lockdelay", 900);
		settings.AddString("lockmethod", "custom");
		settings.AddString("lockpassword", "");
	}

	bool changed = false;
	int32 flags = 0;
	settings.FindInt32("timeflags", &flags);
	if ((flags & kHaikuSaverEnabled) == 0) {
		settings.RemoveName("timeflags");
		settings.AddInt32("timeflags", flags | kHaikuSaverEnabled);
		changed = true;
	}
	const char* current = NULL;
	if (settings.FindString("modulename", &current) != B_OK || current == NULL
		|| current[0] == '\0') {
		settings.RemoveName("modulename");
		settings.AddString("modulename", module);
		changed = true;
	}
	if (!changed)
		return false;

	BFile output(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	if (output.InitCheck() != B_OK || settings.Flatten(&output) != B_OK)
		return false;
	return true;
}

}	// namespace Nocturne
