/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "SettingsWindow.h"

#include <Box.h>
#include <Button.h>
#include <Font.h>
#include <GridLayout.h>
#include <GroupLayout.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <Message.h>
#include <Messenger.h>
#include <OS.h>
#include <PopUpMenu.h>
#include <SpaceLayoutItem.h>
#include <StringView.h>
#include <SupportDefs.h>
#include <View.h>

#include "NocturneApps.h"
#include "NocturneFonts.h"
#include "NocturneLog.h"
#include "NocturnePalette.h"
#include "NocturnePaths.h"
#include "NocturneSettings.h"
#include "NocturneWeather.h"
#include "PlacePicker.h"

using namespace Nocturne;


BMenuField*
SettingsWindow::_WeatherChoice(const char* label, const char* key, const char* const* values,
	const char* const* labels, int32 count, const char* fallback)
{
	Settings weather("weather");
	weather.Load();
	BString current = weather.Get(key, fallback);
	BPopUpMenu* menu = new BPopUpMenu(label);
	for (int32 i = 0; i < count; i++) {
		BMessage* message = new BMessage(kMsgWeatherOption);
		message->AddString("key", key);
		message->AddString("value", values[i]);
		BMenuItem* item = new BMenuItem(labels[i], message);
		item->SetMarked(current == values[i]);
		menu->AddItem(item);
	}
	return new BMenuField(label, menu);
}


BView*
SettingsWindow::_WeatherPage()
{
	BGroupLayout* g;
	BView* v = _Page(g);
	g->AddView(_Title("Weather", NULL));
	g->AddView(new BStringView(NULL,
		"The weather shows in the top bar, and the screen saver and lock screen follow it."));

	Settings weather("weather");
	weather.Load();
	Settings bar("topbar");
	bar.Load();
	BGroupLayout* place;
	BBox* placeCard = _Card("Place", place);
	fWeatherEnabled = _Check("Use the weather", kMsgWeatherToggle,
		weather.GetBool("enabled", false));
	fWeatherEnabled->SetTarget(this);
	place->AddView(fWeatherEnabled);

	BView* placeRow = new BView("place", 0);
	BGroupLayout* placeRowLayout = new BGroupLayout(B_HORIZONTAL, B_USE_DEFAULT_SPACING);
	placeRowLayout->SetInsets(0);
	placeRow->SetLayout(placeRowLayout);
	fPlaceFlag = new FlagView();
	placeRowLayout->AddView(fPlaceFlag);
	fPlaceLabel = new BStringView(NULL, "");
	BFont bold(be_bold_font);
	fPlaceLabel->SetFont(&bold);
	fPlaceLabel->SetAlignment(B_ALIGN_LEFT);
	fPlaceLabel->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	placeRowLayout->AddView(fPlaceLabel, 1.0f);
	BButton* choose = new BButton("Choose place" B_UTF8_ELLIPSIS, new BMessage(kMsgWeatherFind));
	choose->SetTarget(this);
	placeRowLayout->AddView(choose);
	place->AddView(placeRow);
	fWeatherStatus = new BStringView(NULL, "");
	place->AddView(fWeatherStatus);
	fWeatherScene = new BStringView(NULL, "");
	place->AddView(fWeatherScene);
	place->AddItem(BSpaceLayoutItem::CreateGlue());

	BGroupLayout* top;
	BBox* topCard = _Card("Top bar", top);
	static const char* const kUnitValues[] = {"c", "f"};
	static const char* const kUnitLabels[] = {"Celsius", "Fahrenheit"};
	top->AddView(_WeatherChoice("Temperature:", "units", kUnitValues, kUnitLabels, 2, "c"));
	static const char* const kRefreshValues[] = {"5", "10", "15", "30", "60"};
	static const char* const kRefreshLabels[] = {
		"Every 5 minutes", "Every 10 minutes", "Every 15 minutes", "Every 30 minutes",
		"Every hour"};
	top->AddView(_WeatherChoice("Update:", "refresh", kRefreshValues, kRefreshLabels, 5, "15"));
	fWeatherBar = _Check("Show the weather in the top bar", kMsgWeatherToggle,
		bar.GetBool("showweather", true));
	fWeatherBar->SetTarget(this);
	top->AddView(fWeatherBar);
	BButton* refresh = new BButton("Update now", new BMessage(kMsgWeatherRefresh));
	refresh->SetTarget(this);
	BView* refreshRow = new BView("refresh", 0);
	BGroupLayout* refreshLayout = new BGroupLayout(B_HORIZONTAL, B_USE_DEFAULT_SPACING);
	refreshLayout->SetInsets(0);
	refreshRow->SetLayout(refreshLayout);
	refreshLayout->AddView(refresh);
	refreshLayout->AddItem(BSpaceLayoutItem::CreateGlue());
	top->AddView(refreshRow);
	top->AddItem(BSpaceLayoutItem::CreateGlue());

	BView* upper = new BView("upper", 0);
	BGroupLayout* upperLayout = new BGroupLayout(B_HORIZONTAL, B_USE_DEFAULT_SPACING);
	upperLayout->SetInsets(0);
	upper->SetLayout(upperLayout);
	upperLayout->AddView(placeCard);
	upperLayout->AddView(topCard);
	g->AddView(upper);

	BGroupLayout* saver;
	BBox* saverCard = _Card("Screen saver and lock screen", saver);
	fWeatherSaver = _Check("Change the screen saver and lock screen with the weather",
		kMsgWeatherToggle, weather.GetBool("saver", true));
	fWeatherSaver->SetTarget(this);
	saver->AddView(fWeatherSaver);
	static const char* const kSceneValues[] = {
		"rain", "night_sky", "lighthouses", "forest", "winter_forest"};
	static const struct {
		const char* key;
		const char* label;
		const char* fallback;
	} kSlots[] = {{"scene_day_rain", "Day, rain or storm:", "lighthouses"},
		{"scene_night_rain", "Night, rain or storm:", "rain"},
		{"scene_day_dry", "Day, no rain:", "forest"},
		{"scene_night_dry", "Night, no rain:", "night_sky"},
		{"scene_day_snow", "Day, snow:", "winter_forest"},
		{"scene_night_snow", "Night, snow:", "winter_forest"}};
	// day on the left, night on the right
	BView* scenes = new BView("scenes", 0);
	BGridLayout* grid = new BGridLayout(B_USE_BIG_SPACING, B_USE_HALF_ITEM_SPACING);
	grid->SetInsets(0);
	scenes->SetLayout(grid);
	for (int32 i = 0; i < 6; i++) {
		BMenuField* field = _WeatherChoice(kSlots[i].label, kSlots[i].key, kSceneValues,
			Nocturne::kSceneLabels, Nocturne::kSceneCount, kSlots[i].fallback);
		grid->AddItem(field->CreateLabelLayoutItem(), (i % 2) * 2, i / 2);
		grid->AddItem(field->CreateMenuBarLayoutItem(), (i % 2) * 2 + 1, i / 2);
	}
	saver->AddView(scenes);
	static const char* const kForceValues[] = {
		"auto", "rain", "night_sky", "lighthouses", "forest", "winter_forest"};
	static const char* const kForceLabels[] = {
		"Follow the weather", "Rain", "Night sky", "Lighthouses", "Forest", "Winter forest"};
	saver->AddView(_WeatherChoice("Always show:", "force", kForceValues, kForceLabels, 6, "auto"));
	g->AddView(saverCard);
	g->AddView(new BStringView(NULL, "Weather data by Open-Meteo.com (CC BY 4.0)."));
	g->AddItem(BSpaceLayoutItem::CreateGlue());
	_ShowPlace();
	_ShowWeatherStatus();
	return v;
}


void
SettingsWindow::_ShowPlace()
{
	Settings weather("weather");
	weather.Load();
	BString city = weather.Get("city", "");
	if (city.Length() == 0) {
		fPlaceLabel->SetText("No place chosen yet");
		fPlaceFlag->SetCountry("");
		return;
	}
	BString text(city);
	BString state = weather.Get("state", "");
	if (state.Length() > 0)
		text << ", " << state;
	BString country = weather.Get("country", "");
	if (country.Length() > 0)
		text << ", " << country;
	fPlaceLabel->SetText(text.String());
	fPlaceFlag->SetCountry(weather.Get("country_code", "").String());
}


void
SettingsWindow::_ShowWeatherStatus()
{
	Settings weather("weather");
	weather.Load();
	WeatherNow now;
	LoadWeatherNow(now);
	if (!weather.GetBool("enabled", false)) {
		fWeatherStatus->SetText("The weather is off.");
		fWeatherScene->SetText("");
		return;
	}
	if (!now.valid) {
		fWeatherStatus->SetText("No weather yet. Choose a place.");
		fWeatherScene->SetText("");
		return;
	}
	BString line(now.place);
	line << ": "
		 << Nocturne::WeatherTemperature(now.temperature, weather.Get("units", "c") == "f")
		 << ", " << Nocturne::WeatherKindLabel(Nocturne::WeatherKindForCode(now.code)) << ", "
		 << (now.isDay ? "daytime" : "night");
	fWeatherStatus->SetText(line.String());
	BString scene = Nocturne::WeatherScene(weather, now);
	BString text("Screen saver and lock screen: ");
	if (scene.Length() == 0)
		text << "your groups from the Screen saver page";
	else {
		for (int32 i = 0; i < Nocturne::kSceneCount; i++) {
			if (scene == Nocturne::kSceneKeys[i])
				text << Nocturne::kSceneLabels[i];
		}
	}
	fWeatherScene->SetText(text.String());
}


void
SettingsWindow::_FetchWeather(bool force)
{
	struct Job {
		BMessenger target;
		bool force;
	};
	Job* job = new Job;
	job->target = BMessenger(this);
	job->force = force;
	thread_id thread = spawn_thread(
		[](void* data) -> int32 {
			Job* job = static_cast<Job*>(data);
			BString error;
			Nocturne::UpdateWeather(job->force, error);
			BMessage done(kMsgWeatherDone);
			done.AddString("error", error.String());
			job->target.SendMessage(&done);
			delete job;
			return 0;
		},
		"weather", B_LOW_PRIORITY, job);
	if (thread < 0) {
		delete job;
		return;
	}
	resume_thread(thread);
}
