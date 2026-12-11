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

Settings::Settings(const char* component)
{
	BPath path;
	find_directory(B_USER_SETTINGS_DIRECTORY, &path);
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

}	// namespace Nocturne
