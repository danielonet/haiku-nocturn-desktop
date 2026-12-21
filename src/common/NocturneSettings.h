/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_SETTINGS_H
#define NOCTURNE_SETTINGS_H


// One small key=value settings file per component, in
// ~/config/settings/Nocturne/<component>. Plain text so people can read it.

#include <Message.h>
#include <Path.h>
#include <String.h>

namespace Nocturne {

// The folder the user's settings are in: ~/config/settings, or the folder named in the
// NOCTURNE_SETTINGS_FOLDER environment variable when it is set. The tests set it, so they never
// touch the real files.
status_t SettingsFolder(BPath& path);


class Settings {
public:
	Settings(const char* component);

	status_t Load();
	status_t Save() const;

	BString Get(const char* key, const char* fallback = "") const;
	int32 GetInt(const char* key, int32 fallback = 0) const;
	bool GetBool(const char* key, bool fallback = false) const;
	void Set(const char* key, const char* value);
	void SetInt(const char* key, int32 value);
	void SetBool(const char* key, bool value);

	const char*
	Path() const
	{
		return fPath.String();
	}

private:
	BString fPath;
	BMessage fValues;
};


// Turns on Haiku's own screen saver when it is off, and picks the given module when none is
// chosen yet. The times and the password lock the person has set are left as they are. True
// when the settings file was changed.
bool EnableHaikuScreenSaver(const char* module);

}	// namespace Nocturne


#endif	// NOCTURNE_SETTINGS_H
