/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_WEATHER_H
#define NOCTURNE_WEATHER_H


// The weather for the top bar and the screen saver. The data comes from Open-Meteo
// (https://open-meteo.com, open source, no key), fetched with curl, which Haiku ships.
//
// Two settings files are used:
//   ~/config/settings/Nocturne/weather      what the user chose (written by Nocturne Settings)
//   ~/config/settings/Nocturne/weather-now  the last answer (written by whoever fetched it)

#include <String.h>

#include <time.h>

#include "NocturneSettings.h"

namespace Nocturne {

enum WeatherKind {
	kWeatherClear,
	kWeatherCloudy,
	kWeatherFog,
	kWeatherRain,
	kWeatherSnow,
	kWeatherStorm
};


struct WeatherPlace {
	BString name;
	double latitude;
	double longitude;
};


struct WeatherNow {
	WeatherNow();

	bool valid;
	BString place;
	float temperature; // degrees Celsius
	int32 code; // WMO weather code
	bool isDay;
	time_t updated;
};


// The groups of photos the screen saver can show, as the keys the settings use.
// "" means: no weather rule.
extern const char* const kSceneKeys[];
extern const char* const kSceneLabels[];
extern const int32 kSceneCount;

WeatherKind WeatherKindForCode(int32 code);
const char* WeatherKindLabel(WeatherKind kind);

// Looks a city up by name. The country can be empty, a country name or a two-letter code.
status_t LookupCity(const char* city, const char* country, WeatherPlace& place, BString& error);

// Asks for the current conditions of a place.
status_t FetchWeather(const WeatherPlace& place, WeatherNow& now, BString& error);

// Brings the saved answer up to date when the user chose a city and the answer is older than
// the refresh time, or when force is true. Looks the city up again when it changed.
// Returns true when the answer file changed. Blocks for a few seconds: not for a window thread.
bool UpdateWeather(bool force, BString& error);

void LoadWeatherNow(WeatherNow& now);

// The group of photos the weather asks for, or "" when the saver should not follow the weather.
BString WeatherScene(const Settings& config, const WeatherNow& now);

// "6 °C" or "43 °F".
BString WeatherTemperature(float celsius, bool fahrenheit);

}	// namespace Nocturne


#endif	// NOCTURNE_WEATHER_H
