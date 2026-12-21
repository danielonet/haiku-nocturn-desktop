/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "TopBarView.h"

#include <Menu.h>
#include <MenuItem.h>
#include <Message.h>
#include <Messenger.h>
#include <OS.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <String.h>

#include "BluetoothPopover.h"
#include "DockDefs.h"
#include "GlassMenu.h"
#include "NetworkPopover.h"
#include "VolumePopover.h"
#include "WeatherJob.h"


using namespace Nocturne;


bool
TopBarView::_WeatherFilesChanged()
{
	time_t stamp = _FileTime("weather") + _FileTime("weather-now");
	if (stamp == fWeatherStamp)
		return false;
	return true;
}


time_t
TopBarView::_FileTime(const char* component) const
{
	Settings file(component);
	struct stat status;
	if (stat(file.Path(), &status) != 0)
		return 0;
	return status.st_mtime;
}


void
TopBarView::_LoadWeather()
{
	fWeatherStamp = _FileTime("weather") + _FileTime("weather-now");
	fWeatherConfig.Load();
	LoadWeatherNow(fWeather);
}


void
TopBarView::_StartWeather(bool force)
{
	if (fWeatherFetching || !fWeatherConfig.GetBool("enabled", false))
		return;
	fWeatherFetching = true;
	WeatherJob* job = new WeatherJob;
	job->target = BMessenger(this);
	job->force = force;
	thread_id thread = spawn_thread(WeatherThread, "weather", B_LOW_PRIORITY, job);
	if (thread < 0) {
		delete job;
		fWeatherFetching = false;
		return;
	}
	resume_thread(thread);
}


void
TopBarView::_ShowWeatherMenu()
{
	BPopUpMenu* menu = new BPopUpMenu("weather", false, false);
	BString summary(fWeather.place);
	BMenuItem* place = new BMenuItem(summary.String(), NULL);
	place->SetEnabled(false);
	menu->AddItem(place);
	BString conditions(WeatherKindLabel(WeatherKindForCode(fWeather.code)));
	conditions << ", " << (fWeather.isDay ? "daytime" : "night");
	BMenuItem* now = new BMenuItem(conditions.String(), NULL);
	now->SetEnabled(false);
	menu->AddItem(now);
	if (fWeatherError.Length() > 0) {
		BMenuItem* error = new BMenuItem(fWeatherError.String(), NULL);
		error->SetEnabled(false);
		menu->AddItem(error);
	}
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem("Refresh now", new BMessage(kTopBarMsgWeatherRefresh)));
	bool fahrenheit = fWeatherConfig.Get("units", "c") == "f";
	BMenuItem* units = new BMenuItem(
		fahrenheit ? "Show degrees Celsius" : "Show degrees Fahrenheit",
		new BMessage(kTopBarMsgWeatherUnits));
	menu->AddItem(units);
	menu->AddItem(new BMenuItem(
		"Weather settings" B_UTF8_ELLIPSIS, new BMessage(kTopBarMsgWeatherSettings)));
	entry_ref ref;
	if (be_roster->FindApp(kWeatherAppSignature, &ref) == B_OK) {
		menu->AddItem(new BMenuItem(
			"Open the full forecast" B_UTF8_ELLIPSIS, new BMessage(kTopBarMsgWeatherForecast)));
	}
	menu->AddSeparatorItem();
	BMenu* itemsMenu = new BMenu("Show in the bar");
	_AddItemsMenu(itemsMenu);
	menu->AddItem(itemsMenu);

	BMenuItem* chosen
		= GoGlassMenu(menu, ConvertToScreen(BPoint(fWeatherRect.left, 35)), false);
	if (!_HandleToggle(chosen) && chosen != NULL && chosen->Message() != NULL) {
		switch (chosen->Message()->what) {
			case kTopBarMsgWeatherRefresh:
				_StartWeather(true);
				break;
			case kTopBarMsgWeatherUnits:
				fWeatherConfig.Load();
				fWeatherConfig.Set("units", fahrenheit ? "c" : "f");
				fWeatherConfig.Save();
				_LoadWeather();
				Invalidate();
				break;
			case kTopBarMsgWeatherSettings:
				{
					// opens Nocturne Settings on its Weather page
					const char* page = "weather";
					be_roster->Launch("application/x-vnd.Nocturne-Settings", 1, &page);
				}
				break;
			case kTopBarMsgWeatherForecast:
				be_roster->Launch(kWeatherAppSignature);
				break;
		}
	}
	delete menu;
}
