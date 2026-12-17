/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef PLACE_PICKER_H
#define PLACE_PICKER_H


#include <Messenger.h>
#include <String.h>
#include <Window.h>

#include <vector>

#include "NocturneLog.h"
#include "NocturneWeather.h"


class BBitmap;
class BListView;
class BStringView;
class BButton;
class BTextControl;


// Sent to the target when the user has chosen a place that the weather service knows. Fields:
// "city", "state", "country" (the name) and "country_code" (two letters), all strings.
const uint32 kMsgPlaceChosen = 'plch';


// A window to pick a place in three steps: the country, with its flag, then the state, then the
// city. The lists come from the network, so each step shows what it is doing. The place is
// checked with the weather service before the window closes, and a place it does not know is
// reported in the window, not silently dropped.
class PlacePicker : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "PlacePicker")
								PlacePicker(BMessenger target, const char* city,
									const char* state, const char* country);

	virtual	void				MessageReceived(BMessage* message);

private:
			void				_LoadCountries();
			void				_SelectCountry();
			void				_SelectState();
			void				_Choose();
			void				_FillCountries();
			void				_FillStates();
			void				_FillCities();
			void				_SetStatus(const char* text);
			void				_UpdateButton();
			bool				_Matches(const BString& name, const BTextControl* filter) const;

			BMessenger			fTarget;
			BString				fWantedState;
			BString				fWantedCity;
			BString				fWantedCountry;

			std::vector<Nocturne::WeatherCountry> fCountries;
			std::vector<BString> fStates;
			std::vector<BString> fCities;
			BString				fCountryName;
			BString				fCountryCode;
			BString				fState;
			int32				fRequest;
			bool				fChecking;
			bool				fSettingText;

			BTextControl*		fCountryFilter;
			BTextControl*		fStateFilter;
			BTextControl*		fCity;
			BListView*			fCountryList;
			BListView*			fStateList;
			BListView*			fCityList;
			BStringView*		fStatus;
			BButton*			fChoose;
};


#endif	// PLACE_PICKER_H
