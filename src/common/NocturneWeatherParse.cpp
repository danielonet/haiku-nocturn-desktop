/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NocturneWeatherParse.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <algorithm>

namespace Nocturne {

BString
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


bool
FindJsonNumber(const BString& json, const char* key, int32 from, int32 to, double& value)
{
	BString needle;
	needle << "\"" << key << "\":";
	int32 position = json.FindFirst(needle.String(), from);
	if (position < 0 || (to >= 0 && position >= to))
		return false;
	value = atof(json.String() + position + needle.Length());
	return true;
}


bool
FindJsonText(const BString& json, const char* key, int32 from, int32 to, BString& value)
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


// Lower case without accents, so "Sao Paulo" and "São Paulo" are the same text. Covers the Latin
// letters of Latin-1 and Latin Extended-A; other letters are only lower-cased.
BString
FoldText(const char* text)
{
	static const char kLatin1[] = "aaaaaaaceeeeiiiidnooooo/ouuuuyts"
		"aaaaaaaceeeeiiiidnooooo/ouuuuyty";
	static const char kExtended[] = "aaaaaaccccccccddddeeeeeeeeeegggggggghhhhiiiiiiiiiiii"
		"jjkkkllllllllllnnnnnnnnnoooooooorrrrrrssssssssttttttuuuuuuuuuuuuwwyyyzzzzzzs";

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


// Reads one JSON string starting at the opening quote; position ends after the closing quote.
BString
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


// The order of the names: by their folded text. A function, not a lambda, so the file also
// builds with the gcc 2.95 of the 32-bit Haiku.
static bool
FoldedLess(const BString& first, const BString& second)
{
	return FoldText(first.String()) < FoldText(second.String());
}


void
SortAndUnique(std::vector<BString>& names)
{
	std::sort(names.begin(), names.end(), FoldedLess);
	names.erase(std::unique(names.begin(), names.end()), names.end());
}


static bool
SameText(const BString& a, const char* b)
{
	return a.ICompare(b) == 0;
}


static bool
SameFolded(const char* a, const char* b)
{
	return FoldText(a) == FoldText(b);
}


status_t
PickCity(const BString& json, const char* city, const char* state, const char* country,
	WeatherPlace& place, BString& error)
{
	BString name(city);
	BString wantedState(state);
	BString wanted(country);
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
		if (!FindJsonText(json, "name", starts[i], end, resultName)
			|| !FindJsonNumber(json, "latitude", starts[i], end, latitude)
			|| !FindJsonNumber(json, "longitude", starts[i], end, longitude))
			continue;
		FindJsonText(json, "country", starts[i], end, resultCountry);
		FindJsonText(json, "country_code", starts[i], end, code);
		FindJsonText(json, "admin1", starts[i], end, region);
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
		error = BString("\"") << name << "\" exists in "
			<< (wanted.Length() > 0 ? wanted.String() : "other countries")
			<< ", but not in " << wantedState << ". Pick another city or state.";
	} else {
		error = BString("\"") << name << "\" was not found in "
			<< (wanted.Length() > 0 ? wanted.String() : "the world") << ".";
	}
	return B_ENTRY_NOT_FOUND;
}


// The order of the countries: by their folded name.
static bool
CountryLess(const WeatherCountry& first, const WeatherCountry& second)
{
	return FoldText(first.name.String()) < FoldText(second.name.String());
}


void
ParseCountryList(const BString& json, std::vector<WeatherCountry>& countries)
{
	int32 position = 0;
	for (;;) {
		int32 start = json.FindFirst("{\"name\":\"", position);
		if (start < 0)
			break;
		int32 end = json.FindFirst("}", start);
		if (end < 0)
			break;
		BString name, code;
		FindJsonText(json, "name", start, end, name);
		FindJsonText(json, "Iso2", start, end, code);
		position = end;
		if (name.Length() == 0 || code.Length() != 2)
			continue;
		WeatherCountry country;
		country.name = name;
		country.code = code;
		countries.push_back(country);
	}
	std::sort(countries.begin(), countries.end(), CountryLess);
}


void
ParseStateList(const BString& json, std::vector<BString>& states)
{
	int32 position = json.FindFirst("\"states\":[");
	while (position >= 0) {
		position = json.FindFirst("\"name\":\"", position);
		if (position < 0)
			break;
		position += 7;
		states.push_back(ReadJsonString(json, position));
	}
}


void
ParseCityList(const BString& json, std::vector<BString>& cities)
{
	int32 position = json.FindFirst("\"data\":[");
	if (position < 0)
		return;
	position += 7;
	while (position < json.Length() && json.ByteAt(position) != ']') {
		if (json.ByteAt(position) == '"')
			cities.push_back(ReadJsonString(json, position));
		else
			position++;
	}
}


status_t
ParseForecast(const BString& json, const WeatherPlace& place, WeatherNow& now, BString& error)
{
	int32 current = json.FindFirst("\"current\":{");
	double temperature, code, day;
	if (current < 0 || !FindJsonNumber(json, "temperature_2m", current, -1, temperature)
		|| !FindJsonNumber(json, "weather_code", current, -1, code)
		|| !FindJsonNumber(json, "is_day", current, -1, day)) {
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

}	// namespace Nocturne
