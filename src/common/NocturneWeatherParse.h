/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_WEATHER_PARSE_H
#define NOCTURNE_WEATHER_PARSE_H


// The reading of the answers of the weather services, apart from the download, so it can be
// checked with text. Open-Meteo and countriesnow.space answer with small, flat JSON: the few
// values needed are found by their keys.

#include <vector>

#include <String.h>
#include <SupportDefs.h>

#include "NocturneWeather.h"

namespace Nocturne {

// Percent-encodes everything but letters, digits and "-._", for a query string.
BString UrlEncode(const char* text);

// The number after "key": in json[from, to). "to" -1 means up to the end.
bool FindJsonNumber(const BString& json, const char* key, int32 from, int32 to, double& value);

// The string after "key": in json[from, to), with the backslash escapes removed.
bool FindJsonText(const BString& json, const char* key, int32 from, int32 to, BString& value);

// Lower case without accents, so "Sao Paulo" and "S\xC3\xA3o Paulo" are the same text. Covers the
// Latin letters of Latin-1 and Latin Extended-A; other letters are only lower-cased.
BString FoldText(const char* text);

// Reads one JSON string starting at the opening quote; position ends after the closing quote.
// \u escapes become UTF-8.
BString ReadJsonString(const BString& json, int32& position);

// Sorts by FoldText() and drops the repeats.
void SortAndUnique(std::vector<BString>& names);

// The city that matches in the answer of the geocoding service, with the state and the country
// when they are given (empty text when not). B_ENTRY_NOT_FOUND, and an error text that says
// what was missing, when none matches.
status_t PickCity(const BString& json, const char* city, const char* state, const char* country,
	WeatherPlace& place, BString& error);

// The countries of the answer, sorted by name; the ones without a name or a two-letter code are
// left out.
void ParseCountryList(const BString& json, std::vector<WeatherCountry>& countries);

// The names in the "states" list and the "data" list of the answers, in file order.
void ParseStateList(const BString& json, std::vector<BString>& states);
void ParseCityList(const BString& json, std::vector<BString>& cities);

// The current conditions of the forecast answer. B_ERROR, and an error text, when it holds no
// temperature, weather code or day flag.
status_t ParseForecast(const BString& json, const WeatherPlace& place, WeatherNow& now,
	BString& error);

}	// namespace Nocturne


#endif	// NOCTURNE_WEATHER_PARSE_H
