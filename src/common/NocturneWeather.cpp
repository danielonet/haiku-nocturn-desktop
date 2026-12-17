/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NocturneWeather.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <FindDirectory.h>
#include <Path.h>

#include <algorithm>
#include <ctype.h>
#include <vector>

#include "NocturneLog.h"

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
Download(const BString& url, BString& body, int32 seconds = 12)
{
	// the url is built from encoded text and numbers only, so the shell sees no quotes
	BString command("curl -s -f -m ");
	command << seconds << " -A 'Nocturne-Desktop' '" << url << "'";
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


// Lower case without accents, so "Sao Paulo" and "São Paulo" are the same text. Covers the Latin
// letters of Latin-1 and Latin Extended-A; other letters are only lower-cased.
static BString
FoldText(const char* text)
{
	static const char kLatin1[] = "aaaaaaaceeeeiiiidnooooo/ouuuuyts"
		"aaaaaaaceeeeiiiidnooooo/ouuuuyty";
	static const char kExtended[] = "aaaaaaccccccccddddeeeeeeeeeegggggggghhhhiiiiiiiiiiiijjkkkllllllllllnnnnnnnnnoooooooorrrrrrssssssssttttttuuuuuuuuuuuuwwyyyzzzzzzs";

	BString folded;
	const unsigned char* c = reinterpret_cast<const unsigned char*>(text);
	while (*c != '\0') {
		if (*c < 0x80) {
			folded << static_cast<char>(tolower(*c));
			c++;
		} else if ((*c & 0xE0) == 0xC0 && (c[1] & 0xC0) == 0x80) {
			uint32 codePoint = ((c[0] & 0x1F) << 6) | (c[1] & 0x3F);
			if (codePoint >= 0xC0 && codePoint <= 0xFF)
				folded << kLatin1[codePoint - 0xC0];
			else if (codePoint >= 0x100 && codePoint <= 0x17F)
				folded << kExtended[codePoint - 0x100];
			else
				folded.Append(reinterpret_cast<const char*>(c), 2);
			c += 2;
		} else {
			folded << static_cast<char>(*c);
			c++;
		}
	}
	return folded;
}


BString
FoldPlaceText(const char* text)
{
	return FoldText(text);
}


static bool
SameFolded(const char* a, const char* b)
{
	return FoldText(a) == FoldText(b);
}


status_t
LookupCity(const char* city, const char* state, const char* country, WeatherPlace& place,
	BString& error)
{
	BString name(city);
	name.Trim();
	if (name.Length() == 0) {
		error = "Type a city first.";
		return B_BAD_VALUE;
	}
	BString wantedState(state);
	wantedState.Trim();
	BString wanted(country);
	wanted.Trim();

	BString url("https://geocoding-api.open-meteo.com/v1/search?count=50&language=en&format=json"
		"&name=");
	url << UrlEncode(name.String());
	if (wanted.Length() == 2)
		url << "&countryCode=" << UrlEncode(wanted.String());
	BString json;
	if (Download(url, json) != B_OK) {
		// the service answers with an error status when nothing matched, and curl treats that as
		// a failure: tell the two apart by asking again for something that always exists
		BString probe;
		if (Download(BString("https://geocoding-api.open-meteo.com/v1/search?count=1&name=Paris"),
				probe)
			!= B_OK) {
			error = "Could not reach the weather service. Is the network up?";
			Log::Error("weather: %s", error.String());
			return B_ERROR;
		}
		json = "";
	}

	// each result starts with its "id"
	std::vector<int32> starts;
	int32 position = 0;
	for (;;) {
		position = json.FindFirst("{\"id\":", position);
		if (position < 0)
			break;
		starts.push_back(position);
		position++;
	}
	BString where;
	if (wantedState.Length() > 0)
		where << wantedState << ", ";
	where << (wanted.Length() > 0 ? wanted.String() : "the world");
	if (starts.empty()) {
		error = BString("No place called \"") << name << "\" was found in " << where << ".";
		return B_ENTRY_NOT_FOUND;
	}

	bool foundInCountry = false;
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
		if (wanted.Length() > 0 && !SameFolded(resultCountry, wanted.String())
			&& !SameText(code, wanted.String()))
			continue;
		foundInCountry = true;
		if (wantedState.Length() > 0 && !SameFolded(region, wantedState.String()))
			continue;
		if (wantedState.Length() > 0 && !SameFolded(resultName, name.String()))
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
	if (foundInCountry && wantedState.Length() > 0) {
		error = BString("\"") << name << "\" exists in " << (wanted.Length() > 0 ? wanted.String() : "other countries")
			<< ", but not in " << wantedState << ". Pick another city or state.";
	} else {
		error = BString("\"") << name << "\" was not found in "
			<< (wanted.Length() > 0 ? wanted.String() : "the world") << ".";
	}
	return B_ENTRY_NOT_FOUND;
}


// ---------------------------------------------------------------------------- place lists

// Reads one JSON string starting at the opening quote; position ends after the closing quote.
static BString
ReadJsonString(const BString& json, int32& position)
{
	BString value;
	position++;
	while (position < json.Length() && json.ByteAt(position) != '"') {
		char c = json.ByteAt(position);
		if (c == '\\' && position + 1 < json.Length()) {
			position++;
			c = json.ByteAt(position);
			if (c == 'u' && position + 4 < json.Length()) {
				char digits[5] = {json.ByteAt(position + 1), json.ByteAt(position + 2),
					json.ByteAt(position + 3), json.ByteAt(position + 4), '\0'};
				uint32 codePoint = strtoul(digits, NULL, 16);
				position += 4;
				if (codePoint < 0x80)
					value << static_cast<char>(codePoint);
				else if (codePoint < 0x800) {
					value << static_cast<char>(0xC0 | (codePoint >> 6))
						<< static_cast<char>(0x80 | (codePoint & 0x3F));
				} else {
					value << static_cast<char>(0xE0 | (codePoint >> 12))
						<< static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F))
						<< static_cast<char>(0x80 | (codePoint & 0x3F));
				}
				position++;
				continue;
			}
			if (c == 'n')
				c = ' ';
		}
		value << c;
		position++;
	}
	position++;
	return value;
}


static void
SortAndUnique(std::vector<BString>& names)
{
	std::sort(names.begin(), names.end(), [](const BString& a, const BString& b) {
		return FoldText(a.String()) < FoldText(b.String());
	});
	names.erase(std::unique(names.begin(), names.end()), names.end());
}


static status_t
CountriesCache(BString& path)
{
	BPath folder;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &folder) != B_OK)
		return B_ERROR;
	folder.Append("Nocturne/countries");
	path = folder.Path();
	return B_OK;
}


status_t
ListCountries(std::vector<WeatherCountry>& countries, BString& error)
{
	BString cachePath;
	CountriesCache(cachePath);
	FILE* cache = fopen(cachePath.String(), "r");
	if (cache != NULL) {
		char line[256];
		while (fgets(line, sizeof(line), cache) != NULL) {
			BString text(line);
			text.RemoveAll("\n");
			int32 tab = text.FindFirst('\t');
			if (tab != 2)
				continue;
			WeatherCountry country;
			text.CopyInto(country.code, 0, 2);
			text.CopyInto(country.name, 3, text.Length() - 3);
			countries.push_back(country);
		}
		fclose(cache);
		if (!countries.empty())
			return B_OK;
	}

	BString json;
	if (Download(BString("https://countriesnow.space/api/v0.1/countries/iso"), json, 30) != B_OK) {
		error = "Could not load the list of countries. Is the network up?";
		Log::Error("weather: %s", error.String());
		return B_ERROR;
	}
	int32 position = 0;
	for (;;) {
		int32 start = json.FindFirst("{\"name\":\"", position);
		if (start < 0)
			break;
		int32 end = json.FindFirst("}", start);
		if (end < 0)
			break;
		BString name, code;
		FindText(json, "name", start, end, name);
		FindText(json, "Iso2", start, end, code);
		position = end;
		if (name.Length() == 0 || code.Length() != 2)
			continue;
		WeatherCountry country;
		country.name = name;
		country.code = code;
		countries.push_back(country);
	}
	if (countries.empty()) {
		error = "The list of countries came back empty.";
		return B_ERROR;
	}
	std::sort(countries.begin(), countries.end(),
		[](const WeatherCountry& a, const WeatherCountry& b) {
			return FoldText(a.name.String()) < FoldText(b.name.String());
		});

	cache = fopen(cachePath.String(), "w");
	if (cache != NULL) {
		for (size_t i = 0; i < countries.size(); i++)
			fprintf(cache, "%s\t%s\n", countries[i].code.String(), countries[i].name.String());
		fclose(cache);
	}
	return B_OK;
}


status_t
ListStates(const char* country, std::vector<BString>& states, BString& error)
{
	BString url("https://countriesnow.space/api/v0.1/countries/states/q?country=");
	url << UrlEncode(country);
	BString json;
	if (Download(url, json, 30) != B_OK) {
		error = "No states were found for this country. Type a city instead.";
		return B_ENTRY_NOT_FOUND;
	}
	int32 position = json.FindFirst("\"states\":[");
	while (position >= 0) {
		position = json.FindFirst("\"name\":\"", position);
		if (position < 0)
			break;
		position += 7;
		states.push_back(ReadJsonString(json, position));
	}
	if (states.empty()) {
		error = "No states were found for this country. Type a city instead.";
		return B_ENTRY_NOT_FOUND;
	}
	SortAndUnique(states);
	return B_OK;
}


status_t
ListCities(const char* country, const char* state, std::vector<BString>& cities, BString& error)
{
	BString url("https://countriesnow.space/api/v0.1/countries/state/cities/q?country=");
	url << UrlEncode(country) << "&state=" << UrlEncode(state);
	BString json;
	if (Download(url, json, 60) != B_OK) {
		error = "No cities were found for this state. Type a city instead.";
		return B_ENTRY_NOT_FOUND;
	}
	int32 position = json.FindFirst("\"data\":[");
	if (position < 0) {
		error = "No cities were found for this state. Type a city instead.";
		return B_ENTRY_NOT_FOUND;
	}
	position += 7;
	while (position < json.Length() && json.ByteAt(position) != ']') {
		if (json.ByteAt(position) == '"')
			cities.push_back(ReadJsonString(json, position));
		else
			position++;
	}
	if (cities.empty()) {
		error = "No cities were found for this state. Type a city instead.";
		return B_ENTRY_NOT_FOUND;
	}
	SortAndUnique(cities);
	return B_OK;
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
		Log::Error("weather: %s", error.String());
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
	BString state = config.Get("state", "");
	BString country = config.Get("country_code", "");
	if (country.Length() == 0)
		country = config.Get("country", "");
	if (city.Length() == 0)
		return false;

	Settings saved("weather-now");
	saved.Load();
	BString key;
	key << city << "|" << state << "|" << country;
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
	} else if (LookupCity(city.String(), state.String(), country.String(), place, error) != B_OK)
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
