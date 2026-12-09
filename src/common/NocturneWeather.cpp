/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NocturneWeather.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <vector>

namespace Nocturne {

const char* const kSceneKeys[] = {"rain", "night_sky", "lighthouses", "forest", "winter_forest"};
const char* const kSceneLabels[]
	= {"Rain", "Night sky", "Lighthouses", "Forest", "Winter forest"};
const int32 kSceneCount = 5;

static const int32 kMaxAge = 3 * 3600;
	// the saver ignores an answer older than this, so a stale one does not decide the scene


WeatherNow::WeatherNow()
	:
	valid(false),
	temperature(0),
	code(0),
	isDay(true),
	updated(0)
{
}


WeatherKind
WeatherKindForCode(int32 code)
{
	// WMO weather interpretation codes, as Open-Meteo returns them
	if (code <= 1)
		return kWeatherClear;
	if (code <= 3)
		return kWeatherCloudy;
	if (code == 45 || code == 48)
		return kWeatherFog;
	if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82))
		return kWeatherRain;
	if ((code >= 71 && code <= 77) || code == 85 || code == 86)
		return kWeatherSnow;
	if (code >= 95)
		return kWeatherStorm;
	return kWeatherCloudy;
}


const char*
WeatherKindLabel(WeatherKind kind)
{
	switch (kind) {
		case kWeatherClear:
			return "Clear";
		case kWeatherCloudy:
			return "Cloudy";
		case kWeatherFog:
			return "Fog";
		case kWeatherRain:
			return "Rain";
		case kWeatherSnow:
			return "Snow";
		case kWeatherStorm:
			return "Thunderstorm";
	}
	return "";
}


// ---------------------------------------------------------------------------- curl

static BString
UrlEncode(const char* text)
{
	BString encoded;
	for (const char* c = text; *c != '\0'; c++) {
		unsigned char byte = static_cast<unsigned char>(*c);
		bool plain = (byte >= 'a' && byte <= 'z') || (byte >= 'A' && byte <= 'Z')
			|| (byte >= '0' && byte <= '9') || byte == '-' || byte == '.' || byte == '_';
		if (plain)
			encoded << static_cast<char>(byte);
		else {
			char buffer[8];
			snprintf(buffer, sizeof(buffer), "%%%02X", byte);
			encoded << buffer;
		}
	}
	return encoded;
}


static status_t
Download(const BString& url, BString& body)
{
	// the url is built from encoded text and numbers only, so the shell sees no quotes
	BString command("curl -s -f -m 12 -A 'Nocturne-Desktop' '");
	command << url << "'";
	FILE* pipe = popen(command.String(), "r");
	if (pipe == NULL)
		return B_ERROR;
	char buffer[4096];
	for (;;) {
		size_t count = fread(buffer, 1, sizeof(buffer), pipe);
		if (count == 0)
			break;
		body.Append(buffer, count);
	}
	int result = pclose(pipe);
	if (result != 0 || body.Length() == 0)
		return B_ERROR;
	return B_OK;
}


// ---------------------------------------------------------------------------- JSON

// Open-Meteo answers are small and flat enough to read the few values needed by key.

static bool
FindNumber(const BString& json, const char* key, int32 from, int32 to, double& value)
{
	BString needle;
	needle << "\"" << key << "\":";
	int32 position = json.FindFirst(needle.String(), from);
	if (position < 0 || (to >= 0 && position >= to))
		return false;
	value = atof(json.String() + position + needle.Length());
	return true;
}


static bool
FindText(const BString& json, const char* key, int32 from, int32 to, BString& value)
{
	BString needle;
	needle << "\"" << key << "\":\"";
	int32 position = json.FindFirst(needle.String(), from);
	if (position < 0 || (to >= 0 && position >= to))
		return false;
	position += needle.Length();
	value = "";
	while (position < json.Length() && json.ByteAt(position) != '"') {
		char c = json.ByteAt(position);
		if (c == '\\' && position + 1 < json.Length()) {
			position++;
			c = json.ByteAt(position);
		}
		value << c;
		position++;
	}
	return true;
}


static bool
SameText(const BString& a, const char* b)
{
	return a.ICompare(b) == 0;
}


status_t
LookupCity(const char* city, const char* country, WeatherPlace& place, BString& error)
{
	BString name(city);
	name.Trim();
	if (name.Length() == 0) {
		error = "Type a city first.";
		return B_BAD_VALUE;
	}
	BString wanted(country);
	wanted.Trim();

	BString url("https://geocoding-api.open-meteo.com/v1/search?count=20&language=en&format=json&name=");
	url << UrlEncode(name.String());
	BString json;
	if (Download(url, json) != B_OK) {
		error = "Could not reach the weather service. Is the network up?";
		return B_ERROR;
	}

	// each result starts with its "id"; the first one that fits the country wins
	std::vector<int32> starts;
	int32 position = 0;
	for (;;) {
		position = json.FindFirst("{\"id\":", position);
		if (position < 0)
			break;
		starts.push_back(position);
		position++;
	}
	if (starts.empty()) {
		error = BString("No place called \"") << name << "\" was found.";
		return B_ENTRY_NOT_FOUND;
	}
	for (size_t i = 0; i < starts.size(); i++) {
		int32 end = i + 1 < starts.size() ? starts[i + 1] : json.Length();
		BString resultName, resultCountry, code, region;
		double latitude, longitude;
		if (!FindText(json, "name", starts[i], end, resultName)
			|| !FindNumber(json, "latitude", starts[i], end, latitude)
			|| !FindNumber(json, "longitude", starts[i], end, longitude))
			continue;
		FindText(json, "country", starts[i], end, resultCountry);
		FindText(json, "country_code", starts[i], end, code);
		FindText(json, "admin1", starts[i], end, region);
		if (wanted.Length() > 0 && !SameText(resultCountry, wanted.String())
			&& !SameText(code, wanted.String()))
			continue;

		place.name = resultName;
		if (region.Length() > 0 && region != resultName)
			place.name << ", " << region;
		if (resultCountry.Length() > 0)
			place.name << ", " << resultCountry;
		place.latitude = latitude;
		place.longitude = longitude;
		return B_OK;
	}
	error = BString("\"") << name << "\" was not found in " << wanted << ".";
	return B_ENTRY_NOT_FOUND;
}


status_t
FetchWeather(const WeatherPlace& place, WeatherNow& now, BString& error)
{
	char coordinates[96];
	snprintf(coordinates, sizeof(coordinates), "latitude=%.4f&longitude=%.4f", place.latitude,
		place.longitude);
	BString url("https://api.open-meteo.com/v1/forecast?");
	url << coordinates << "&current=temperature_2m,weather_code,is_day&timezone=auto";
	BString json;
	if (Download(url, json) != B_OK) {
		error = "Could not reach the weather service. Is the network up?";
		return B_ERROR;
	}
	int32 current = json.FindFirst("\"current\":{");
	double temperature, code, day;
	if (current < 0 || !FindNumber(json, "temperature_2m", current, -1, temperature)
		|| !FindNumber(json, "weather_code", current, -1, code)
		|| !FindNumber(json, "is_day", current, -1, day)) {
		error = "The weather service sent an answer that could not be read.";
		return B_ERROR;
	}
	now.valid = true;
	now.place = place.name;
	now.temperature = static_cast<float>(temperature);
	now.code = static_cast<int32>(code);
	now.isDay = day > 0.5;
	now.updated = time(NULL);
	return B_OK;
}


void
LoadWeatherNow(WeatherNow& now)
{
	Settings file("weather-now");
	now = WeatherNow();
	if (file.Load() != B_OK)
		return;
	now.valid = file.GetBool("valid", false);
	now.place = file.Get("place", "");
	now.temperature = static_cast<float>(atof(file.Get("temperature", "0").String()));
	now.code = file.GetInt("code", 0);
	now.isDay = file.GetBool("day", true);
	now.updated = static_cast<time_t>(atol(file.Get("updated", "0").String()));
}


static void
SaveWeatherNow(const WeatherNow& now, const BString& key, const WeatherPlace& place)
{
	Settings file("weather-now");
	file.SetBool("valid", now.valid);
	file.Set("place", now.place.String());
	file.Set("key", key.String());
	char buffer[64];
	snprintf(buffer, sizeof(buffer), "%.4f", place.latitude);
	file.Set("latitude", buffer);
	snprintf(buffer, sizeof(buffer), "%.4f", place.longitude);
	file.Set("longitude", buffer);
	snprintf(buffer, sizeof(buffer), "%.1f", now.temperature);
	file.Set("temperature", buffer);
	file.SetInt("code", now.code);
	file.SetBool("day", now.isDay);
	snprintf(buffer, sizeof(buffer), "%ld", static_cast<long>(now.updated));
	file.Set("updated", buffer);
	file.Save();
}


bool
UpdateWeather(bool force, BString& error)
{
	Settings config("weather");
	config.Load();
	if (!config.GetBool("enabled", false))
		return false;
	BString city = config.Get("city", "");
	BString country = config.Get("country", "");
	if (city.Length() == 0)
		return false;

	Settings saved("weather-now");
	saved.Load();
	BString key;
	key << city << "|" << country;
	int32 refresh = config.GetInt("refresh", 15);
	if (refresh < 5)
		refresh = 5;
	time_t updated = static_cast<time_t>(atol(saved.Get("updated", "0").String()));
	bool sameCity = saved.Get("key", "") == key;
	if (!force && sameCity && saved.GetBool("valid", false)
		&& time(NULL) - updated < refresh * 60 && time(NULL) >= updated)
		return false;

	WeatherPlace place;
	if (sameCity && saved.Get("latitude", "").Length() > 0) {
		place.name = saved.Get("place", "");
		place.latitude = atof(saved.Get("latitude", "0").String());
		place.longitude = atof(saved.Get("longitude", "0").String());
	} else if (LookupCity(city.String(), country.String(), place, error) != B_OK)
		return false;

	WeatherNow now;
	if (FetchWeather(place, now, error) != B_OK)
		return false;
	SaveWeatherNow(now, key, place);
	return true;
}


BString
WeatherScene(const Settings& config, const WeatherNow& now)
{
	if (!config.GetBool("enabled", false) || !config.GetBool("saver", true))
		return BString();
	BString forced = config.Get("force", "auto");
	if (forced != "auto" && forced.Length() > 0)
		return forced;
	if (!now.valid || time(NULL) - now.updated > kMaxAge)
		return BString();

	WeatherKind kind = WeatherKindForCode(now.code);
	BString slot(now.isDay ? "day_" : "night_");
	if (kind == kWeatherRain || kind == kWeatherStorm)
		slot << "rain";
	else if (kind == kWeatherSnow)
		slot << "snow";
	else
		slot << "dry";

	static const struct {
		const char* slot;
		const char* scene;
	} kDefaults[] = {{"day_rain", "lighthouses"}, {"night_rain", "rain"}, {"day_snow", "winter_forest"},
		{"night_snow", "winter_forest"}, {"day_dry", "forest"}, {"night_dry", "night_sky"}};
	BString key("scene_");
	key << slot;
	for (size_t i = 0; i < sizeof(kDefaults) / sizeof(kDefaults[0]); i++) {
		if (slot == kDefaults[i].slot)
			return config.Get(key.String(), kDefaults[i].scene);
	}
	return BString();
}


BString
WeatherTemperature(float celsius, bool fahrenheit)
{
	BString text;
	char buffer[32];
	if (fahrenheit)
		snprintf(buffer, sizeof(buffer), "%.0f \xC2\xB0""F", celsius * 9 / 5 + 32);
	else
		snprintf(buffer, sizeof(buffer), "%.0f \xC2\xB0""C", celsius);
	text = buffer;
	return text;
}

}	// namespace Nocturne
