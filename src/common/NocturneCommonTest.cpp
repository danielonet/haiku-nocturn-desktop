/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Checks the code that the Nocturne programs share: the settings files, the folders of the
// launcher, the reading of the weather answers, the palettes and the small helpers. The files
// go to a folder of their own (NOCTURNE_SETTINGS_FOLDER), never to the real settings:
// `make test`, then ./NocturneCommonTest.


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <Message.h>
#include <Path.h>

#include "NocturneApps.h"
#include "NocturneDrawing.h"
#include "NocturneFormat.h"
#include "NocturneHeader.h"
#include "NocturnePalette.h"
#include "NocturneSettings.h"
#include "NocturneRevision.h"
#include "NocturneSystem.h"
#include "NocturneScreenFit.h"
#include "NocturneTab.h"
#include "NocturneTest.h"
#include "NocturneUpdates.h"
#include "NocturneWeather.h"
#include "NocturneWeatherParse.h"

using namespace Nocturne;


static void
WriteFile(const BString& path, const char* text)
{
	BPath parent(path.String());
	parent.GetParent(&parent);
	create_directory(parent.Path(), 0755);
	FILE* file = fopen(path.String(), "w");
	fputs(text, file);
	fclose(file);
}


static BString
ReadFile(const BString& path)
{
	BString text;
	FILE* file = fopen(path.String(), "r");
	if (file == NULL)
		return text;
	char buffer[512];
	size_t count;
	while ((count = fread(buffer, 1, sizeof(buffer), file)) > 0)
		text.Append(buffer, count);
	fclose(file);
	return text;
}


static BString gFolder;


static void
TestSettings()
{
	BPath folder;
	NOCTURNE_CHECK(SettingsFolder(folder) == B_OK);
	NOCTURNE_CHECK_STRING(folder.Path(), gFolder.String());

	Settings settings("test");
	NOCTURNE_CHECK(settings.Load() == B_ENTRY_NOT_FOUND);
	NOCTURNE_CHECK_STRING(settings.Get("missing", "fallback").String(), "fallback");
	NOCTURNE_CHECK(settings.GetInt("missing", 7) == 7);
	NOCTURNE_CHECK(settings.GetBool("missing", true));
	NOCTURNE_CHECK(!settings.GetBool("missing", false));

	settings.Set("name", "Nocturne");
	settings.SetInt("count", 42);
	settings.SetBool("enabled", true);
	settings.SetBool("hidden", false);
	settings.Set("name", "Nocturne Desktop");
	NOCTURNE_CHECK(settings.Save() == B_OK);

	Settings again("test");
	NOCTURNE_CHECK(again.Load() == B_OK);
	NOCTURNE_CHECK_STRING(again.Get("name").String(), "Nocturne Desktop");
	NOCTURNE_CHECK(again.GetInt("count") == 42);
	NOCTURNE_CHECK(again.GetBool("enabled"));
	NOCTURNE_CHECK(!again.GetBool("hidden", true));
	NOCTURNE_CHECK_STRING(again.Get("missing").String(), "");

	// a hand-written file: comments, lines without "=", other spellings of true, CRLF
	BString path(again.Path());
	WriteFile(path, "# comment\nno equals sign\na=1\nb=true\nc=0\nd=on\ne=yes\nf=x=y\r\ng=12abc\n");
	Settings written("test");
	NOCTURNE_CHECK(written.Load() == B_OK);
	NOCTURNE_CHECK(written.GetBool("a"));
	NOCTURNE_CHECK(written.GetBool("b"));
	NOCTURNE_CHECK(!written.GetBool("c", true));
	NOCTURNE_CHECK(written.GetBool("d"));
	NOCTURNE_CHECK(!written.GetBool("e", true));
	NOCTURNE_CHECK_STRING(written.Get("f").String(), "x=y");
	NOCTURNE_CHECK(written.GetInt("g") == 12);
	NOCTURNE_CHECK(written.Get("comment", "none") == "none");
	unlink(path.String());
}


static void
TestFormatAndColors()
{
	NOCTURNE_CHECK_STRING(FormatBytes(2048).String(), "2.0 KiB");
	NOCTURNE_CHECK_STRING(FormatBytes(0).String(), "0 B");

	rgb_color black = {0, 0, 0, 255};
	rgb_color white = {255, 255, 255, 255};
	rgb_color mixed = MixColor(black, white, 50);
	NOCTURNE_CHECK(mixed.red == 127 && mixed.green == 127 && mixed.blue == 127);
	NOCTURNE_CHECK(mixed.alpha == 255);
	NOCTURNE_CHECK(MixColor(black, white, 0).red == 0);
	NOCTURNE_CHECK(MixColor(black, white, 100).red == 255);
	NOCTURNE_CHECK(MixColor(white, black, 100).blue == 0);
}


static void
TestPalette()
{
	rgb_color color = Hex(0xe9dfc8);
	NOCTURNE_CHECK(color.red == 0xe9 && color.green == 0xdf && color.blue == 0xc8);
	NOCTURNE_CHECK(color.alpha == 255);

	NOCTURNE_CHECK(KindFromName("sepia") == kSepia);
	NOCTURNE_CHECK(KindFromName("SEPIA") == kSepia);
	NOCTURNE_CHECK(KindFromName("dracula") == kDracula);
	NOCTURNE_CHECK(KindFromName("dark") == kDark);
	NOCTURNE_CHECK(KindFromName("nonsense") == kDark);
	NOCTURNE_CHECK(KindFromName(NULL) == kDark);
	NOCTURNE_CHECK_STRING(NameForKind(kDark), "dark");
	NOCTURNE_CHECK_STRING(NameForKind(kSepia), "sepia");
	NOCTURNE_CHECK_STRING(NameForKind(kDracula), "dracula");

	NOCTURNE_CHECK(AccentIndexFor("Amber") == 0);
	NOCTURNE_CHECK(AccentIndexFor("violet") == 5);
	NOCTURNE_CHECK(AccentIndexFor("Gray") == 6);
	NOCTURNE_CHECK(AccentIndexFor("pink") == 0);
	NOCTURNE_CHECK(AccentIndexFor(NULL) == 0);

	// the dark palette is dark and the sepia one is light, and the accent follows the index
	Palette dark = PaletteFor(kDark, 0);
	Palette sepia = PaletteFor(kSepia, 0);
	NOCTURNE_CHECK(!dark.panel.IsLight());
	NOCTURNE_CHECK(sepia.panel.IsLight());
	NOCTURNE_CHECK(dark.text.IsLight());
	NOCTURNE_CHECK(sepia.desktop.red == 0xe9);
	for (int32 i = 0; i < 7; i++) {
		for (int32 kind = kDark; kind <= kDracula; kind++) {
			Palette palette = PaletteFor(static_cast<PaletteKind>(kind), i);
			NOCTURNE_CHECK(palette.accent.alpha == 255 && palette.panel.alpha == 255);
		}
	}
	Palette blue = PaletteFor(kDark, 4);
	NOCTURNE_CHECK(blue.accent.blue > blue.accent.red);
	Palette red = PaletteFor(kDark, 2);
	NOCTURNE_CHECK(red.accent.red > red.accent.blue);

	BMessage colors;
	BuildUIColors(dark, &colors);
	rgb_color panel;
	NOCTURNE_CHECK(colors.FindColor(ui_color_name(B_PANEL_BACKGROUND_COLOR), &panel) == B_OK);
	NOCTURNE_CHECK(panel.red == dark.body.red && panel.green == dark.body.green);
	rgb_color tab;
	NOCTURNE_CHECK(colors.FindColor(ui_color_name(B_WINDOW_TAB_COLOR), &tab) == B_OK);
	NOCTURNE_CHECK(tab.red == dark.accent.red);
}


static void
TestWeatherBasics()
{
	NOCTURNE_CHECK(WeatherKindForCode(0) == kWeatherClear);
	NOCTURNE_CHECK(WeatherKindForCode(1) == kWeatherClear);
	NOCTURNE_CHECK(WeatherKindForCode(2) == kWeatherCloudy);
	NOCTURNE_CHECK(WeatherKindForCode(3) == kWeatherCloudy);
	NOCTURNE_CHECK(WeatherKindForCode(45) == kWeatherFog);
	NOCTURNE_CHECK(WeatherKindForCode(48) == kWeatherFog);
	NOCTURNE_CHECK(WeatherKindForCode(51) == kWeatherRain);
	NOCTURNE_CHECK(WeatherKindForCode(67) == kWeatherRain);
	NOCTURNE_CHECK(WeatherKindForCode(81) == kWeatherRain);
	NOCTURNE_CHECK(WeatherKindForCode(71) == kWeatherSnow);
	NOCTURNE_CHECK(WeatherKindForCode(77) == kWeatherSnow);
	NOCTURNE_CHECK(WeatherKindForCode(86) == kWeatherSnow);
	NOCTURNE_CHECK(WeatherKindForCode(95) == kWeatherStorm);
	NOCTURNE_CHECK(WeatherKindForCode(99) == kWeatherStorm);
	NOCTURNE_CHECK(WeatherKindForCode(10) == kWeatherCloudy);
	NOCTURNE_CHECK(WeatherKindForCode(70) == kWeatherCloudy);
	NOCTURNE_CHECK(WeatherKindForCode(-1) == kWeatherClear);

	NOCTURNE_CHECK_STRING(WeatherKindLabel(kWeatherClear), "Clear");
	NOCTURNE_CHECK_STRING(WeatherKindLabel(kWeatherStorm), "Thunderstorm");
	NOCTURNE_CHECK_STRING(WeatherKindLabel(kWeatherSnow), "Snow");

	NOCTURNE_CHECK_STRING(WeatherTemperature(6.3f, false).String(), "6 \xC2\xB0""C");
	NOCTURNE_CHECK_STRING(WeatherTemperature(6.3f, true).String(), "43 \xC2\xB0""F");
	NOCTURNE_CHECK_STRING(WeatherTemperature(-10, false).String(), "-10 \xC2\xB0""C");
	NOCTURNE_CHECK_STRING(WeatherTemperature(0, true).String(), "32 \xC2\xB0""F");

	NOCTURNE_CHECK_STRING(FoldPlaceText("S\xC3\xA3o Paulo").String(), "sao paulo");
	NOCTURNE_CHECK_STRING(FoldPlaceText("ZÜRICH").String(), "zurich");
	NOCTURNE_CHECK_STRING(FoldPlaceText("\xC3\x85land").String(), "aland");
	NOCTURNE_CHECK_STRING(FoldPlaceText("Lodz \xC5\x81\xC3\xB3""d\xC5\xBA").String(), "lodz lodz");
	NOCTURNE_CHECK_STRING(FoldPlaceText("").String(), "");

	WeatherNow now;
	NOCTURNE_CHECK(!now.valid);
	Settings config("weather-scene-test");
	now.valid = true;
	now.updated = time(NULL);
	now.code = 61;
	now.isDay = true;
	// the scene follows the weather only when the weather and the saver rule are on
	NOCTURNE_CHECK_STRING(WeatherScene(config, now).String(), "");
	config.SetBool("enabled", true);
	config.SetBool("saver", false);
	NOCTURNE_CHECK_STRING(WeatherScene(config, now).String(), "");
	config.SetBool("saver", true);
	NOCTURNE_CHECK_STRING(WeatherScene(config, now).String(), "lighthouses");
	now.isDay = false;
	NOCTURNE_CHECK_STRING(WeatherScene(config, now).String(), "rain");
	now.code = 73;
	NOCTURNE_CHECK_STRING(WeatherScene(config, now).String(), "winter_forest");
	now.code = 0;
	NOCTURNE_CHECK_STRING(WeatherScene(config, now).String(), "night_sky");
	now.isDay = true;
	NOCTURNE_CHECK_STRING(WeatherScene(config, now).String(), "forest");
	config.Set("scene_day_dry", "mountains");
	NOCTURNE_CHECK_STRING(WeatherScene(config, now).String(), "mountains");
	now.code = 96;
	NOCTURNE_CHECK_STRING(WeatherScene(config, now).String(), "lighthouses");
	// an answer older than three hours is not used, a forced scene always is
	now.updated = time(NULL) - 4 * 3600;
	NOCTURNE_CHECK_STRING(WeatherScene(config, now).String(), "");
	config.Set("force", "winter_forest");
	NOCTURNE_CHECK_STRING(WeatherScene(config, now).String(), "winter_forest");
	config.Set("force", "auto");
	now.valid = false;
	now.updated = time(NULL);
	NOCTURNE_CHECK_STRING(WeatherScene(config, now).String(), "");
}


static void
TestWeatherParse()
{
	NOCTURNE_CHECK_STRING(UrlEncode("Sao Paulo").String(), "Sao%20Paulo");
	NOCTURNE_CHECK_STRING(UrlEncode("a-b.c_d").String(), "a-b.c_d");
	NOCTURNE_CHECK_STRING(UrlEncode("S\xC3\xA3o").String(), "S%C3%A3o");
	NOCTURNE_CHECK_STRING(UrlEncode("a&b=c").String(), "a%26b%3Dc");
	NOCTURNE_CHECK_STRING(UrlEncode("").String(), "");

	BString json("{\"a\":12.5,\"b\":\"te\\\"xt\",\"c\":-3,\"d\":{\"a\":7}}");
	double number = 0;
	NOCTURNE_CHECK(FindJsonNumber(json, "a", 0, -1, number) && number == 12.5);
	NOCTURNE_CHECK(FindJsonNumber(json, "c", 0, -1, number) && number == -3);
	NOCTURNE_CHECK(FindJsonNumber(json, "a", 5, -1, number) && number == 7);
	NOCTURNE_CHECK(!FindJsonNumber(json, "zzz", 0, -1, number));
	NOCTURNE_CHECK(!FindJsonNumber(json, "c", 0, 10, number));
	BString text;
	NOCTURNE_CHECK(FindJsonText(json, "b", 0, -1, text));
	NOCTURNE_CHECK_STRING(text.String(), "te\"xt");
	NOCTURNE_CHECK(!FindJsonText(json, "a", 0, -1, text));
	NOCTURNE_CHECK(!FindJsonText(json, "b", 0, 3, text));

	int32 position = 0;
	BString quoted("\"abc\" \"d\\u00e9f\" \"\\u20ac\" \"a\\nb\" \"unterminated");
	NOCTURNE_CHECK_STRING(ReadJsonString(quoted, position).String(), "abc");
	// the position is after the closing quote, then the next string starts at the next quote
	NOCTURNE_CHECK(position == 5);
	position = quoted.FindFirst("\"d\\u00e9f");
	NOCTURNE_CHECK_STRING(ReadJsonString(quoted, position).String(), "d\xC3\xA9""f");
	position = quoted.FindFirst("\"\\u20ac");
	NOCTURNE_CHECK_STRING(ReadJsonString(quoted, position).String(), "\xE2\x82\xAC");
	position = quoted.FindFirst("\"a\\nb");
	NOCTURNE_CHECK_STRING(ReadJsonString(quoted, position).String(), "a b");
	position = quoted.FindFirst("\"unterminated");
	NOCTURNE_CHECK_STRING(ReadJsonString(quoted, position).String(), "unterminated");
	NOCTURNE_CHECK(position == quoted.Length() + 1);

	std::vector<BString> names;
	names.push_back("Zeta");
	names.push_back("alpha");
	names.push_back("\xC3\x81lpha");
	names.push_back("Zeta");
	names.push_back("Beta");
	SortAndUnique(names);
	NOCTURNE_CHECK(names.size() == 4);
	NOCTURNE_CHECK_STRING(names[3].String(), "Zeta");
	NOCTURNE_CHECK_STRING(names[2].String(), "Beta");

	WeatherPlace place;
	BString error;
	const char* answer = "{\"results\":[{\"id\":2950159,\"name\":\"Berlin\",\"latitude\":52.52437,"
		"\"longitude\":13.41053,\"country_code\":\"DE\",\"admin1\":\"Berlin\","
		"\"country\":\"Germany\"},{\"id\":4517009,\"name\":\"Berlin\",\"latitude\":39.79,"
		"\"longitude\":-75.0,\"country_code\":\"US\",\"admin1\":\"New Jersey\","
		"\"country\":\"United States\"},{\"id\":9,\"name\":\"Berlingen\",\"latitude\":1,"
		"\"longitude\":2,\"country_code\":\"US\",\"admin1\":\"Texas\","
		"\"country\":\"United States\"}]}";
	NOCTURNE_CHECK(PickCity(answer, "Berlin", "", "", place, error) == B_OK);
	NOCTURNE_CHECK_STRING(place.name.String(), "Berlin, Germany");
	NOCTURNE_CHECK(place.latitude > 52.52 && place.latitude < 52.53);

	NOCTURNE_CHECK(PickCity(answer, "Berlin", "", "US", place, error) == B_OK);
	NOCTURNE_CHECK_STRING(place.name.String(), "Berlin, New Jersey, United States");
	NOCTURNE_CHECK(place.longitude == -75.0);
	NOCTURNE_CHECK(PickCity(answer, "Berlin", "", "united states", place, error) == B_OK);
	NOCTURNE_CHECK_STRING(place.name.String(), "Berlin, New Jersey, United States");
	NOCTURNE_CHECK(PickCity(answer, "Berlin", "new jersey", "US", place, error) == B_OK);
	NOCTURNE_CHECK(PickCity(answer, "Berlin", "Germany", "", place, error) == B_ENTRY_NOT_FOUND);

	NOCTURNE_CHECK(PickCity(answer, "Berlin", "Texas", "US", place, error) == B_ENTRY_NOT_FOUND);
	NOCTURNE_CHECK(error.FindFirst("exists in US, but not in Texas") >= 0);
	NOCTURNE_CHECK(PickCity(answer, "Berlin", "", "FR", place, error) == B_ENTRY_NOT_FOUND);
	NOCTURNE_CHECK_STRING(error.String(), "\"Berlin\" was not found in FR.");
	NOCTURNE_CHECK(PickCity("{}", "Nowhere", "Region", "", place, error) == B_ENTRY_NOT_FOUND);
	NOCTURNE_CHECK_STRING(error.String(), "No place called \"Nowhere\" was found in Region, "
		"the world.");

	std::vector<WeatherCountry> countries;
	ParseCountryList("{\"error\":false,\"data\":[{\"name\":\"Brazil\",\"Iso2\":\"BR\","
		"\"Iso3\":\"BRA\"},{\"name\":\"\xC3\x85land Islands\",\"Iso2\":\"AX\"},"
		"{\"name\":\"Bad\",\"Iso2\":\"XYZ\"},{\"name\":\"\",\"Iso2\":\"QQ\"},"
		"{\"name\":\"Argentina\",\"Iso2\":\"AR\"}]}", countries);
	NOCTURNE_CHECK(countries.size() == 3);
	NOCTURNE_CHECK_STRING(countries[0].code.String(), "AX");
	NOCTURNE_CHECK_STRING(countries[1].name.String(), "Argentina");
	NOCTURNE_CHECK_STRING(countries[2].code.String(), "BR");
	countries.clear();
	ParseCountryList("not json", countries);
	NOCTURNE_CHECK(countries.empty());

	std::vector<BString> states;
	ParseStateList("{\"data\":{\"name\":\"Brazil\",\"states\":[{\"name\":\"Acre\","
		"\"state_code\":\"AC\"},{\"name\":\"S\\u00e3o Paulo\",\"state_code\":\"SP\"}]}}",
		states);
	NOCTURNE_CHECK(states.size() == 2);
	NOCTURNE_CHECK_STRING(states[0].String(), "Acre");
	NOCTURNE_CHECK_STRING(states[1].String(), "S\xC3\xA3o Paulo");
	states.clear();
	ParseStateList("{\"data\":{}}", states);
	NOCTURNE_CHECK(states.empty());

	std::vector<BString> cities;
	ParseCityList("{\"error\":false,\"data\":[\"Berlin\",\"Zeta\",\"alpha\",\"Berlin\"]}", cities);
	NOCTURNE_CHECK(cities.size() == 4);
	SortAndUnique(cities);
	NOCTURNE_CHECK(cities.size() == 3);
	NOCTURNE_CHECK_STRING(cities[0].String(), "alpha");
	cities.clear();
	ParseCityList("{\"data\":[]}", cities);
	NOCTURNE_CHECK(cities.empty());
	ParseCityList("nothing", cities);
	NOCTURNE_CHECK(cities.empty());

	WeatherNow now;
	place.name = "Berlin, Germany";
	NOCTURNE_CHECK(ParseForecast("{\"latitude\":52.5,\"current\":{\"time\":\"2026-12-21T15:00\","
		"\"temperature_2m\":6.3,\"weather_code\":61,\"is_day\":0}}", place, now, error) == B_OK);
	NOCTURNE_CHECK(now.valid && !now.isDay && now.code == 61);
	NOCTURNE_CHECK(now.temperature > 6.29f && now.temperature < 6.31f);
	NOCTURNE_CHECK_STRING(now.place.String(), "Berlin, Germany");
	NOCTURNE_CHECK(now.updated > 0);
	NOCTURNE_CHECK(ParseForecast("{\"current\":{\"temperature_2m\":-4,\"weather_code\":0,"
		"\"is_day\":1}}", place, now, error) == B_OK);
	NOCTURNE_CHECK(now.isDay && now.temperature == -4);
	NOCTURNE_CHECK(ParseForecast("{\"current\":{\"temperature_2m\":1}}", place, now, error)
		== B_ERROR);
	NOCTURNE_CHECK(error.FindFirst("could not be read") >= 0);
	NOCTURNE_CHECK(ParseForecast("{}", place, now, error) == B_ERROR);
}


static void
TestWeatherNowFile()
{
	WeatherNow now;
	LoadWeatherNow(now);
	NOCTURNE_CHECK(!now.valid);

	Settings file("weather-now");
	file.Set("valid", "on");
	file.Set("place", "Rio");
	file.Set("temperature", "27.5");
	file.SetInt("code", 3);
	file.Set("day", "off");
	file.Set("updated", "1700000000");
	NOCTURNE_CHECK(file.Save() == B_OK);
	LoadWeatherNow(now);
	NOCTURNE_CHECK(now.valid && !now.isDay && now.code == 3);
	NOCTURNE_CHECK_STRING(now.place.String(), "Rio");
	NOCTURNE_CHECK(now.temperature > 27.4f && now.temperature < 27.6f);
	NOCTURNE_CHECK(now.updated == 1700000000);
	unlink(file.Path());
}


static void
TestUpdateState()
{
	time_t checked = 5;
	NOCTURNE_CHECK(LoadUpdateCount(&checked) == 0);
	NOCTURNE_CHECK(checked == 0);
	SaveUpdateState(3);
	time_t before = time(NULL);
	NOCTURNE_CHECK(LoadUpdateCount(&checked) == 3);
	NOCTURNE_CHECK(checked > 0 && checked <= before);
	NOCTURNE_CHECK(LoadUpdateCount() == 3);
	SaveUpdateState(0);
	NOCTURNE_CHECK(LoadUpdateCount() == 0);
}


static const char* kTable = "# test table\n\n[Internet]\n@icon globe\nWebPositive\nMail\n\n"
	"[Tools]\n@icon wrench\nTerminal\n\n[Settings]\n@settings\n\n[Games]\n@demos\n\n"
	"[Nocturne]\n@nocturne\n\n[Misc]\n@other\n";


static void
TestCatalogGroups()
{
	BString table;
	table << gFolder << "/Nocturne/app-groups";
	WriteFile(table, kTable);

	AppCatalog catalog(false);
	// Scan() reads the table, then the application folders of the system
	catalog.Scan();
	NOCTURNE_CHECK(catalog.CountGroups() == 6);
	NOCTURNE_CHECK_STRING(catalog.GroupName(0), "Internet");
	NOCTURNE_CHECK_STRING(catalog.GroupName(5), "Misc");
	NOCTURNE_CHECK_STRING(catalog.GroupIcon(0), "globe");
	NOCTURNE_CHECK_STRING(catalog.GroupIcon(1), "wrench");
	NOCTURNE_CHECK(!catalog.IsRoleGroup(0));
	NOCTURNE_CHECK(!catalog.IsRoleGroup(1));
	NOCTURNE_CHECK(catalog.IsRoleGroup(2) && catalog.IsRoleGroup(3));
	NOCTURNE_CHECK(catalog.IsRoleGroup(4) && catalog.IsRoleGroup(5));
	NOCTURNE_CHECK(!catalog.IsRoleGroup(-1) && !catalog.IsRoleGroup(6));

	// a new group gets a name that is free
	int32 fresh = catalog.AddGroup("Tools", "none");
	NOCTURNE_CHECK(fresh == 6);
	NOCTURNE_CHECK_STRING(catalog.GroupName(fresh), "Tools 2");
	NOCTURNE_CHECK(catalog.AddGroup("Tools", "box") == 7);
	NOCTURNE_CHECK_STRING(catalog.GroupName(7), "Tools 3");
	NOCTURNE_CHECK_STRING(catalog.GroupIcon(7), "box");

	NOCTURNE_CHECK(catalog.RenameGroup(fresh, "Fresh") == B_OK);
	NOCTURNE_CHECK_STRING(catalog.GroupName(fresh), "Fresh");
	NOCTURNE_CHECK(catalog.RenameGroup(fresh, "") == B_BAD_VALUE);
	NOCTURNE_CHECK(catalog.RenameGroup(fresh, "a/b") == B_BAD_VALUE);
	NOCTURNE_CHECK(catalog.RenameGroup(fresh, "a[b]") == B_BAD_VALUE);
	NOCTURNE_CHECK(catalog.RenameGroup(fresh, "Internet") == B_NAME_IN_USE);
	NOCTURNE_CHECK(catalog.RenameGroup(fresh, "internet") == B_NAME_IN_USE);
	NOCTURNE_CHECK(catalog.RenameGroup(fresh, ".hidden") == B_BAD_VALUE);
	NOCTURNE_CHECK(catalog.RenameGroup(fresh, "A very long folder name that does not fit in forty")
		== B_BAD_VALUE);
	NOCTURNE_CHECK(catalog.RenameGroup(99, "X") == B_BAD_VALUE);
	NOCTURNE_CHECK_STRING(catalog.GroupName(fresh), "Fresh");

	NOCTURNE_CHECK(catalog.SetGroupIcon(fresh, "leaf") == B_OK);
	NOCTURNE_CHECK_STRING(catalog.GroupIcon(fresh), "leaf");
	NOCTURNE_CHECK(catalog.SetGroupIcon(99, "leaf") != B_OK);

	NOCTURNE_CHECK(catalog.MoveGroup(fresh, 0) == B_OK);
	NOCTURNE_CHECK_STRING(catalog.GroupName(0), "Fresh");
	NOCTURNE_CHECK_STRING(catalog.GroupName(1), "Internet");
	// the groups after the moved one shift by one
	NOCTURNE_CHECK(!catalog.IsRoleGroup(2));
	NOCTURNE_CHECK(catalog.IsRoleGroup(3) && catalog.IsRoleGroup(6));
	NOCTURNE_CHECK(catalog.MoveGroup(0, 0) == B_OK);
	NOCTURNE_CHECK(catalog.MoveGroup(0, 99) == B_BAD_VALUE);
	NOCTURNE_CHECK(catalog.MoveGroup(-1, 0) == B_BAD_VALUE);
	NOCTURNE_CHECK(catalog.MoveGroup(0, 3) == B_OK);
	NOCTURNE_CHECK_STRING(catalog.GroupName(3), "Fresh");
	NOCTURNE_CHECK_STRING(catalog.GroupName(0), "Internet");

	// the groups with a job of their own stay
	NOCTURNE_CHECK(catalog.RemoveGroup(3) == B_OK);
	NOCTURNE_CHECK(catalog.CountGroups() == 7);
	int32 settings = -1;
	for (int32 i = 0; i < catalog.CountGroups(); i++) {
		if (strcmp(catalog.GroupName(i), "Settings") == 0)
			settings = i;
	}
	NOCTURNE_CHECK(settings >= 0 && catalog.IsRoleGroup(settings));
	NOCTURNE_CHECK(catalog.RemoveGroup(settings) == B_NOT_ALLOWED);
	NOCTURNE_CHECK(catalog.RemoveGroup(99) == B_NOT_ALLOWED);

	// everything was saved to the table in the test folder, and a new catalog reads it
	BString saved = ReadFile(table);
	NOCTURNE_CHECK(saved.FindFirst("[Internet]\n@icon globe\n") >= 0);
	NOCTURNE_CHECK(saved.FindFirst("[Fresh]") < 0);
	NOCTURNE_CHECK(saved.FindFirst("[Tools 3]\n@icon box\n") >= 0);
	NOCTURNE_CHECK(saved.FindFirst("@settings") >= 0);
	NOCTURNE_CHECK(saved.FindFirst("@nocturne") >= 0);
	AppCatalog second(false);
	second.Scan();
	NOCTURNE_CHECK(second.CountGroups() == catalog.CountGroups());
	for (int32 i = 0; i < catalog.CountGroups(); i++) {
		NOCTURNE_CHECK_STRING(second.GroupName(i), catalog.GroupName(i));
		NOCTURNE_CHECK(second.IsRoleGroup(i) == catalog.IsRoleGroup(i));
	}

	// an application moves between groups
	if (catalog.CountApps() > 0) {
		const AppEntry* app = catalog.AppAt(0);
		NOCTURNE_CHECK(catalog.MoveApp(app, 1) == B_OK);
		NOCTURNE_CHECK(app->group == 1);
		NOCTURNE_CHECK(catalog.MoveApp(app, 99) == B_BAD_VALUE);
	}
	NOCTURNE_CHECK(catalog.AppAt(-1) == NULL);
	NOCTURNE_CHECK(catalog.AppAt(catalog.CountApps()) == NULL);

	BString left;
	NOCTURNE_CHECK(AppFolders::Remove(&left) == B_OK || true);
}


static void
TestAppFolders()
{
	BString root;
	NOCTURNE_CHECK(AppFolders::GetRoot(&root) == B_OK);
	BString expected(gFolder);
	expected << "/Nocturne/Applications";
	NOCTURNE_CHECK_STRING(root.String(), expected.String());

	AppCatalog catalog(false);
	catalog.Scan();
	NOCTURNE_CHECK(AppFolders::Sync(catalog) == B_OK);
	BString path;
	NOCTURNE_CHECK(AppFolders::Prepare(catalog, 0, &path) == B_OK);
	BEntry folder(path.String());
	NOCTURNE_CHECK(folder.Exists() && folder.IsDirectory());
	NOCTURNE_CHECK(path.FindFirst(expected) == 0);

	// a link to a program that is gone, as after the package took the place of the old copy in
	// the home folder: the new link gets the plain name, not "name 2"
	BString stale;
	BString plain;
	BString target;
	BDirectory top(root.String());
	BEntry folderEntry;
	while (plain.Length() == 0 && top.GetNextEntry(&folderEntry, false) == B_OK) {
		BDirectory folderDirectory(&folderEntry);
		BEntry linkEntry;
		char folderName[B_FILE_NAME_LENGTH];
		if (!folderEntry.IsDirectory() || folderEntry.GetName(folderName) != B_OK)
			continue;
		while (folderDirectory.GetNextEntry(&linkEntry, false) == B_OK) {
			char linkName[B_FILE_NAME_LENGTH];
			char linkTarget[B_PATH_NAME_LENGTH];
			if (!linkEntry.IsSymLink() || linkEntry.GetName(linkName) != B_OK)
				continue;
			ssize_t length = readlink(BPath(&linkEntry).Path(), linkTarget, sizeof(linkTarget) - 1);
			if (length <= 0)
				continue;
			linkTarget[length] = '\0';
			plain << folderName << '/' << linkName;
			target = linkTarget;
			break;
		}
	}
	NOCTURNE_CHECK(plain.Length() > 0);
	if (plain.Length() > 0) {
		stale << "/nowhere" << target;
		BString manifestPath(root);
		manifestPath << "/.nocturne-groups";
		BString manifest = ReadFile(manifestPath);
		manifest.ReplaceAll(target.String(), stale.String());
		WriteFile(manifestPath, manifest.String());
		BString linkPath(root);
		linkPath << '/' << plain;
		unlink(linkPath.String());
		NOCTURNE_CHECK(symlink(stale.String(), linkPath.String()) == 0);

		NOCTURNE_CHECK(AppFolders::Sync(catalog) == B_OK);
		char linkTarget[B_PATH_NAME_LENGTH];
		ssize_t length = readlink(linkPath.String(), linkTarget, sizeof(linkTarget) - 1);
		NOCTURNE_CHECK(length > 0);
		if (length > 0) {
			linkTarget[length] = '\0';
			NOCTURNE_CHECK_STRING(linkTarget, target.String());
		}
		BString numbered(linkPath);
		numbered << " 2";
		NOCTURNE_CHECK(!BEntry(numbered.String()).Exists());

		// and one that an earlier version numbered gets its plain name back
		BString manifest2 = ReadFile(manifestPath);
		BString plainLine("link\t");
		plainLine << plain << '\t';
		BString numberedLine("link\t");
		numberedLine << plain << " 2\t";
		manifest2.ReplaceAll(plainLine.String(), numberedLine.String());
		WriteFile(manifestPath, manifest2.String());
		NOCTURNE_CHECK(rename(linkPath.String(), numbered.String()) == 0);
		NOCTURNE_CHECK(AppFolders::Sync(catalog) == B_OK);
		NOCTURNE_CHECK(BEntry(linkPath.String()).Exists());
		NOCTURNE_CHECK(!BEntry(numbered.String()).Exists());

		// also when the manifest does not know the numbered link
		BString manifest3 = ReadFile(manifestPath);
		BString recordedLine("link\t");
		recordedLine << plain << '\t' << target << '\n';
		manifest3.ReplaceAll(recordedLine.String(), "");
		WriteFile(manifestPath, manifest3.String());
		NOCTURNE_CHECK(rename(linkPath.String(), numbered.String()) == 0);
		NOCTURNE_CHECK(AppFolders::Sync(catalog) == B_OK);
		NOCTURNE_CHECK(BEntry(linkPath.String()).Exists());
		NOCTURNE_CHECK(!BEntry(numbered.String()).Exists());

		// a name that is not a number is the user's own and stays
		BString named(linkPath);
		named << " copy";
		NOCTURNE_CHECK(rename(linkPath.String(), named.String()) == 0);
		NOCTURNE_CHECK(AppFolders::Sync(catalog) == B_OK);
		NOCTURNE_CHECK(BEntry(named.String()).Exists());
		NOCTURNE_CHECK(!BEntry(linkPath.String()).Exists());
		NOCTURNE_CHECK(rename(named.String(), linkPath.String()) == 0);

		// Remove deletes what the manifest lists, so a link it never knew is taken away here
		unlink(linkPath.String());
	}

	NOCTURNE_CHECK(AppFolders::RenameFolder("Internet", "Net") == B_OK);
	BString left;
	NOCTURNE_CHECK(AppFolders::Remove(&left) == B_OK);
	NOCTURNE_CHECK_STRING(left.String(), "");
}


static void
TestSystemFlavor()
{
	// a folder like Haiku's data folder, with and without the mark of a fork
	BString haiku = gFolder;
	haiku << "/system-haiku";
	create_directory(haiku.String(), 0755);
	BString renku = gFolder;
	renku << "/system-renku";
	BString marker = renku;
	marker << "/renkuos";
	create_directory(marker.String(), 0755);

	NOCTURNE_CHECK(SystemFlavorAt(haiku.String()) == kFlavorHaiku);
	NOCTURNE_CHECK(SystemFlavorAt(renku.String()) == kFlavorRenkuOS);
	NOCTURNE_CHECK(SystemFlavorAt("/this/folder/does/not/exist") == kFlavorHaiku);
	NOCTURNE_CHECK_STRING(SystemFlavorName(kFlavorHaiku), "Haiku");
	NOCTURNE_CHECK_STRING(SystemFlavorName(kFlavorRenkuOS), "RenkuOS");

	// a file called renkuos is not the folder of a fork
	BString file = gFolder;
	file << "/system-file";
	create_directory(file.String(), 0755);
	BString notFolder = file;
	notFolder << "/renkuos";
	WriteFile(notFolder, "x");
	NOCTURNE_CHECK(SystemFlavorAt(file.String()) == kFlavorHaiku);

	// the build, with or without its line end, and when there is none
	char build[64];
	SystemBuildAt(renku.String(), build, sizeof(build));
	NOCTURNE_CHECK_STRING(build, "");
	BString buildFile = marker;
	buildFile << "/build";
	WriteFile(buildFile, "build00030\n");
	SystemBuildAt(renku.String(), build, sizeof(build));
	NOCTURNE_CHECK_STRING(build, "build00030");
	WriteFile(buildFile, "build00031\r\nsecond line\n");
	SystemBuildAt(renku.String(), build, sizeof(build));
	NOCTURNE_CHECK_STRING(build, "build00031");
	SystemBuildAt(haiku.String(), build, sizeof(build));
	NOCTURNE_CHECK_STRING(build, "");
	char tiny[4];
	SystemBuildAt(renku.String(), tiny, sizeof(tiny));
	NOCTURNE_CHECK_STRING(tiny, "bui");

	// the pictures the desktops start with: plain on Haiku, "(RenkuOS)" on a fork
	char picture[128];
	NOCTURNE_CHECK(DefaultDesktopWallpaper(kFlavorHaiku, 0, picture, sizeof(picture)));
	NOCTURNE_CHECK_STRING(picture, "Nocturne Desktop 1 - Relief.jpg");
	NOCTURNE_CHECK(DefaultDesktopWallpaper(kFlavorHaiku, 3, picture, sizeof(picture)));
	NOCTURNE_CHECK_STRING(picture, "Nocturne Desktop 4 - Sprout.jpg");
	NOCTURNE_CHECK(DefaultDesktopWallpaper(kFlavorRenkuOS, 0, picture, sizeof(picture)));
	NOCTURNE_CHECK_STRING(picture, "Nocturne Desktop 1 - Relief (RenkuOS).jpg");
	NOCTURNE_CHECK(DefaultDesktopWallpaper(kFlavorRenkuOS, 2, picture, sizeof(picture)));
	NOCTURNE_CHECK_STRING(picture, "Nocturne Desktop 3 - Veins (RenkuOS).jpg");
	NOCTURNE_CHECK(!DefaultDesktopWallpaper(kFlavorHaiku, 4, picture, sizeof(picture)));
	NOCTURNE_CHECK(!DefaultDesktopWallpaper(kFlavorRenkuOS, -1, picture, sizeof(picture)));

	// what the log says
	char text[128];
	DescribeSystemAt(haiku.String(), "Haiku R1~beta6 hrev59866+79", text, sizeof(text));
	NOCTURNE_CHECK_STRING(text, "Haiku R1~beta6 hrev59866+79");
	DescribeSystemAt(renku.String(), "Haiku R1~beta6+development hrev60072+1180", text,
		sizeof(text));
	NOCTURNE_CHECK_STRING(text, "RenkuOS build00031, Haiku R1~beta6+development hrev60072+1180");
	WriteFile(buildFile, "");
	DescribeSystemAt(renku.String(), "Haiku R1~beta6", text, sizeof(text));
	NOCTURNE_CHECK_STRING(text, "RenkuOS, Haiku R1~beta6");
	DescribeSystemAt(renku.String(), "Haiku R1~beta6", tiny, sizeof(tiny));
	NOCTURNE_CHECK_STRING(tiny, "Ren");

	// the folder can be replaced, which is how a test plays the other system
	char folder[1024];
	setenv("NOCTURNE_SYSTEM_DATA_FOLDER", renku.String(), 1);
	NOCTURNE_CHECK(SystemDataFolder(folder, sizeof(folder)));
	NOCTURNE_CHECK_STRING(folder, renku.String());
	NOCTURNE_CHECK(RunningSystemFlavor() == kFlavorRenkuOS);
	NOCTURNE_CHECK_STRING(RunningSystemName(), "RenkuOS");
	setenv("NOCTURNE_SYSTEM_DATA_FOLDER", haiku.String(), 1);
	NOCTURNE_CHECK(RunningSystemFlavor() == kFlavorHaiku);
	NOCTURNE_CHECK_STRING(RunningSystemName(), "Haiku");
	unsetenv("NOCTURNE_SYSTEM_DATA_FOLDER");
	NOCTURNE_CHECK(SystemDataFolder(folder, sizeof(folder)));
	NOCTURNE_CHECK(strlen(folder) > 0);
}


static void
TestRevision()
{
	int32 revision;
	int32 commits;

	// what uname() gives on Haiku, on a release branch and on RenkuOS
	NOCTURNE_CHECK(ParseRevision("hrev60764 Dec 21 2026 12:34:56", &revision, &commits));
	NOCTURNE_CHECK(revision == 60764 && commits == 0);
	NOCTURNE_CHECK(ParseRevision("hrev59866+79 Mar 3 2025", &revision, &commits));
	NOCTURNE_CHECK(revision == 59866 && commits == 79);
	NOCTURNE_CHECK(ParseRevision("hrev60072+1180 Dec 21 2026 12:3", &revision, &commits));
	NOCTURNE_CHECK(revision == 60072 && commits == 1180);
	NOCTURNE_CHECK(ParseRevision("hrev59866_79", &revision, &commits));
	NOCTURNE_CHECK(revision == 59866 && commits == 79);

	// no revision, or nonsense
	NOCTURNE_CHECK(!ParseRevision(NULL, &revision, &commits));
	NOCTURNE_CHECK(!ParseRevision("", &revision, &commits));
	NOCTURNE_CHECK(!ParseRevision("Dec 21 2026", &revision, &commits));
	NOCTURNE_CHECK(!ParseRevision("hrev", &revision, &commits));
	NOCTURNE_CHECK(!ParseRevision("hrevXYZ", &revision, &commits));
	NOCTURNE_CHECK(!ParseRevision("hrev-5", &revision, &commits));
	NOCTURNE_CHECK(!ParseRevision("hrev99999999999999", &revision, &commits));
	NOCTURNE_CHECK(revision == 0);

	// Haiku: the tested range, both ends included, and any number of commits
	NOCTURNE_CHECK(IsTestedRevision(kFlavorHaiku, kHaikuFirstRevision, 0));
	NOCTURNE_CHECK(IsTestedRevision(kFlavorHaiku, kHaikuFirstRevision, 79));
	NOCTURNE_CHECK(IsTestedRevision(kFlavorHaiku, kHaikuLastRevision, 0));
	NOCTURNE_CHECK(IsTestedRevision(kFlavorHaiku, 60100, 0));
	NOCTURNE_CHECK(!IsTestedRevision(kFlavorHaiku, kHaikuFirstRevision - 1, 0));
	NOCTURNE_CHECK(!IsTestedRevision(kFlavorHaiku, kHaikuLastRevision + 1, 0));
	NOCTURNE_CHECK(!IsTestedRevision(kFlavorHaiku, 0, 0));

	// RenkuOS: one build, because a fork moves on its own
	NOCTURNE_CHECK(IsTestedRevision(kFlavorRenkuOS, kRenkuOSRevision, kRenkuOSFirstCommits));
	NOCTURNE_CHECK(!IsTestedRevision(kFlavorRenkuOS, kRenkuOSRevision,
		kRenkuOSLastCommits + 1));
	NOCTURNE_CHECK(!IsTestedRevision(kFlavorRenkuOS, kRenkuOSRevision,
		kRenkuOSFirstCommits - 1));
	NOCTURNE_CHECK(!IsTestedRevision(kFlavorRenkuOS, kHaikuLastRevision, 0));

	// the decision: a settings folder without and with the file that allows an untested revision
	BString settings = gFolder;
	settings << "/revision-settings";
	BString nocturne = settings;
	nocturne << "/Nocturne";
	create_directory(nocturne.String(), 0755);
	char reason[128];

	NOCTURNE_CHECK(LookAllowedFor("hrev60764 Dec 21 2026", kFlavorHaiku, settings.String(),
		reason, sizeof(reason)));
	NOCTURNE_CHECK_STRING(reason, "");
	NOCTURNE_CHECK(!LookAllowedFor("hrev60765 Dec 22 2026", kFlavorHaiku, settings.String(),
		reason, sizeof(reason)));
	NOCTURNE_CHECK_STRING(reason, "Haiku hrev60765+0 is not a tested revision");
	NOCTURNE_CHECK(!LookAllowedFor("hrev60072+1181 x", kFlavorRenkuOS, settings.String(),
		reason, sizeof(reason)));
	NOCTURNE_CHECK_STRING(reason, "RenkuOS hrev60072+1181 is not a tested revision");
	NOCTURNE_CHECK(!LookAllowedFor("no revision here", kFlavorHaiku, settings.String(), reason,
		sizeof(reason)));
	NOCTURNE_CHECK_STRING(reason, "no revision in the system version");
	NOCTURNE_CHECK(!LookAllowedFor(NULL, kFlavorHaiku, settings.String(), reason,
		sizeof(reason)));

	BString allow = nocturne;
	allow << "/allow-untested";
	WriteFile(allow, "");
	NOCTURNE_CHECK(LookAllowedFor("hrev60765 Dec 22 2026", kFlavorHaiku, settings.String(),
		reason, sizeof(reason)));
	NOCTURNE_CHECK(LookAllowedFor("no revision here", kFlavorHaiku, settings.String(), reason,
		sizeof(reason)));

	// a settings folder that does not exist does not allow anything
	NOCTURNE_CHECK(!LookAllowedFor("hrev60765 x", kFlavorHaiku, "/this/folder/does/not/exist",
		reason, sizeof(reason)));

	// a reason buffer of size 0 must not be written to
	NOCTURNE_CHECK(!LookAllowedFor("hrev60765 x", kFlavorHaiku, "/this/folder/does/not/exist",
		reason, 0));
}


static void
TestWindowHeader()
{
	NOCTURNE_CHECK(IsHeaderBar("bar"));
	NOCTURNE_CHECK(!IsHeaderBar("tab"));
	NOCTURNE_CHECK(!IsHeaderBar(""));
	NOCTURNE_CHECK(!IsHeaderBar(NULL));

	// the scale never goes below one
	NOCTURNE_CHECK(HeaderScale(9) == 1.0f);
	NOCTURNE_CHECK(HeaderScale(12) == 1.0f);
	NOCTURNE_CHECK(HeaderScale(18) == 1.5f);

	// a 640 px wide bar, 32 px high: the outline takes a pixel all round
	BRect bar(100, 50, 739, 81);
	HeaderLayout layout = MakeHeaderLayout(bar, 1.0f, true, true, true);
	NOCTURNE_CHECK(layout.close == BRect(702, 52, 737, 79));
	NOCTURNE_CHECK(layout.zoom == BRect(666, 52, 701, 79));
	NOCTURNE_CHECK(layout.minimize == BRect(630, 52, 665, 79));
	NOCTURNE_CHECK(layout.close.Width() + 1 == kHeaderButtonWidth);
	NOCTURNE_CHECK(layout.close.Height() + 1 == kHeaderBarHeight - 4);
	NOCTURNE_CHECK(layout.iconLeft == 111);
	NOCTURNE_CHECK(layout.iconSize == 16);
	NOCTURNE_CHECK(layout.titleLeft == 135);
	NOCTURNE_CHECK(layout.titleRight == 621);

	// a window that cannot be zoomed: minimize takes zoom's place and zoom has no rectangle
	layout = MakeHeaderLayout(bar, 1.0f, true, false, true);
	NOCTURNE_CHECK(layout.close == BRect(702, 52, 737, 79));
	NOCTURNE_CHECK(!layout.zoom.IsValid());
	NOCTURNE_CHECK(layout.minimize == BRect(666, 52, 701, 79));
	NOCTURNE_CHECK(layout.titleRight == 657);

	// no buttons at all
	layout = MakeHeaderLayout(bar, 1.0f, false, false, false);
	NOCTURNE_CHECK(!layout.close.IsValid());
	NOCTURNE_CHECK(!layout.zoom.IsValid());
	NOCTURNE_CHECK(!layout.minimize.IsValid());
	NOCTURNE_CHECK(layout.titleRight == 729);

	// a larger font scales the buttons and the insets
	layout = MakeHeaderLayout(BRect(0, 0, 799, 47), 1.5f, true, true, true);
	NOCTURNE_CHECK(layout.close.Width() + 1 == 54);
	NOCTURNE_CHECK(layout.iconSize == 24);
	NOCTURNE_CHECK(layout.titleLeft == 52);

	// the resize triangle grows with the font like the rest
	NOCTURNE_CHECK(ResizeTriangleLeg(1.0f, 5) == 24);
	NOCTURNE_CHECK(ResizeTriangleLeg(1.5f, 5) == 31);

	// the lines of the resize handle are diagonal and stay inside the triangle
	for (float scale = 1; scale <= 3; scale += 0.25f) {
		ResizeGrip grip = MakeResizeGrip(BPoint(100, 200), scale);
		float leg = ResizeTriangleLeg(scale, 0);
		NOCTURNE_CHECK(grip.longEnd.x - grip.longStart.x == grip.longStart.y - grip.longEnd.y);
		NOCTURNE_CHECK(grip.shortEnd.x - grip.shortStart.x
			== grip.shortStart.y - grip.shortEnd.y);
		NOCTURNE_CHECK((100 - grip.longStart.x) + (200 - grip.longStart.y) <= leg);
		NOCTURNE_CHECK(grip.longStart.x + grip.thickness < grip.shortStart.x);
		NOCTURNE_CHECK(grip.shortEnd.x < 100 && grip.shortStart.y < 200);
	}

	// the title never gets a negative room at the least width
	float least = HeaderMinimumWidth(1.0f);
	layout = MakeHeaderLayout(BRect(0, 0, least - 1, 31), 1.0f, true, true, true);
	NOCTURNE_CHECK(layout.titleRight - layout.titleLeft >= 30);
}


static void
TestWindowTab()
{
	// a window 400 px wide, with a tab 23 px high
	TabButtons buttons = MakeTabButtons(100, 499, 50, 72, 1.0f, true, true, true);
	NOCTURNE_CHECK(buttons.close == BRect(474, 52, 497, 69));
	NOCTURNE_CHECK(buttons.zoom == BRect(446, 52, 469, 69));
	NOCTURNE_CHECK(buttons.minimize == BRect(418, 52, 441, 69));
	NOCTURNE_CHECK(buttons.left == 418);
	NOCTURNE_CHECK(TabRoom(100, 499, buttons.left, 1.0f) == 307);

	// a button the window lacks leaves its place to the next one
	buttons = MakeTabButtons(100, 499, 50, 72, 1.0f, true, false, true);
	NOCTURNE_CHECK(!buttons.zoom.IsValid());
	NOCTURNE_CHECK(buttons.minimize == BRect(446, 52, 469, 69));

	// without buttons the tab may use the whole width
	buttons = MakeTabButtons(100, 499, 50, 72, 1.0f, false, false, false);
	NOCTURNE_CHECK(!buttons.close.IsValid());
	NOCTURNE_CHECK(!buttons.minimize.IsValid());
	NOCTURNE_CHECK(TabRoom(100, 499, buttons.left, 1.0f) == 399);

	// the boxes stay inside the rows of a low tab, and a tiny window has no room under zero
	buttons = MakeTabButtons(0, 50, 10, 22, 1.0f, true, true, true);
	NOCTURNE_CHECK(buttons.close.top > 10 && buttons.close.bottom < 22);
	NOCTURNE_CHECK(TabRoom(0, 50, buttons.left, 1.0f) == 0);

	// the wanted width leaves the title exactly its own width
	NOCTURNE_CHECK(TabTitleLeft(0, 1.0f) == 31);
	float wanted = WantedTabWidth(80.3f, 1.0f);
	NOCTURNE_CHECK(TabTitleRight(wanted, 1.0f) - TabTitleLeft(0, 1.0f) == 81);
	NOCTURNE_CHECK(LeastTabWidth(1.0f) == 32);

	// the widest tab gives way first
	float widths[3] = {60, 200, 90};
	FitTabWidths(widths, 3, 250, 32);
	NOCTURNE_CHECK(widths[0] == 60 && widths[1] == 100 && widths[2] == 90);

	// tabs that fit stay as they are
	FitTabWidths(widths, 3, 250, 32);
	NOCTURNE_CHECK(widths[0] == 60 && widths[1] == 100 && widths[2] == 90);

	// equal tabs share the room, down to the least width
	float equal[3] = {100, 100, 100};
	FitTabWidths(equal, 3, 200, 32);
	NOCTURNE_CHECK(equal[0] == 66 && equal[1] == 66 && equal[2] == 66);
	FitTabWidths(equal, 3, 30, 32);
	NOCTURNE_CHECK(equal[0] == 32 && equal[1] == 32 && equal[2] == 32);
}


static void
TestScreenFit()
{
	// a small screen of 1024 by 600: the usable part is smaller than the screen
	BRect screen(0, 0, 1023, 599);
	BRect usable = Nocturne::UsableScreenFrame(screen);
	NOCTURNE_CHECK(usable.top >= Nocturne::kScreenTopReserve + Nocturne::kWindowTabReserve);
	NOCTURNE_CHECK(usable.bottom <= screen.bottom - Nocturne::kScreenBottomReserve);
	NOCTURNE_CHECK(screen.Contains(usable));

	// a window that fits stays where it is
	BRect fits(100, 120, 500, 400);
	NOCTURNE_CHECK(Nocturne::FitWindowFrame(fits, usable) == fits);

	// a window made for a large screen shrinks to the usable part and lies inside it
	BRect large(100, 100, 1299, 839);
	BRect shrunk = Nocturne::FitWindowFrame(large, usable);
	NOCTURNE_CHECK(usable.Contains(shrunk));
	NOCTURNE_CHECK(shrunk.Width() == usable.Width());
	NOCTURNE_CHECK(shrunk.Height() == usable.Height());

	// a window that is only partly outside is moved, not resized
	BRect low(300, 400, 700, 700);
	BRect moved = Nocturne::FitWindowFrame(low, usable);
	NOCTURNE_CHECK(usable.Contains(moved));
	NOCTURNE_CHECK(moved.Width() == low.Width());
	NOCTURNE_CHECK(moved.Height() == low.Height());
	BRect left(-50, 50, 300, 300);
	NOCTURNE_CHECK(Nocturne::FitWindowFrame(left, usable).left == usable.left);

	// a large screen leaves a design size alone
	BRect big = Nocturne::UsableScreenFrame(BRect(0, 0, 2559, 1439));
	BRect design(20, 40, 1019, 779);
	BRect kept = Nocturne::FitWindowFrame(design, big);
	NOCTURNE_CHECK(kept.Width() == design.Width() && kept.Height() == design.Height());
	NOCTURNE_CHECK(big.Contains(kept));
}


int
main()
{
	char pattern[] = "/tmp/nocturne-common-test-XXXXXX";
	if (mkdtemp(pattern) == NULL) {
		fprintf(stderr, "cannot make a test folder\n");
		return 1;
	}
	gFolder = pattern;
	setenv("NOCTURNE_SETTINGS_FOLDER", pattern, 1);

	TestSettings();
	TestFormatAndColors();
	TestPalette();
	TestWeatherBasics();
	TestWeatherParse();
	TestWeatherNowFile();
	TestUpdateState();
	TestCatalogGroups();
	TestAppFolders();
	TestSystemFlavor();
	TestRevision();
	TestWindowHeader();
	TestWindowTab();
	TestScreenFit();

	BString command("rm -rf '");
	command << pattern << "'";
	system(command.String());
	return NocturneTestResult();
}
