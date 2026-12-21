/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "PlacePicker.h"

#include <functional>

#include <Bitmap.h>
#include <Button.h>
#include <LayoutBuilder.h>
#include <ListItem.h>
#include <ListView.h>
#include <LocaleRoster.h>
#include <ScrollView.h>
#include <StringView.h>
#include <TextControl.h>


using namespace Nocturne;


static const uint32 kMsgCountriesLoaded = 'pcol';
static const uint32 kMsgStatesLoaded = 'pstl';
static const uint32 kMsgCitiesLoaded = 'pctl';
static const uint32 kMsgPlaceChecked = 'pchk';
static const uint32 kMsgCountrySelected = 'pcsl';
static const uint32 kMsgStateSelected = 'pssl';
static const uint32 kMsgCitySelected = 'pcis';
static const uint32 kMsgCountryFilter = 'pcfl';
static const uint32 kMsgStateFilter = 'psfl';
static const uint32 kMsgCityEdited = 'pced';
static const uint32 kMsgChoose = 'pcho';


// Haiku draws its flag icons into a square, so a square bitmap shows the whole flag.
static const float kFlagSize = 16;


// A country with its flag. The flag is made the first time the row is drawn, so the list opens
// at once.
class CountryItem : public BListItem {
public:
	CountryItem(const WeatherCountry& country)
		:
		BListItem(),
		fName(country.name),
		fCode(country.code),
		fFlag(NULL),
		fFlagTried(false)
	{
	}

	virtual ~CountryItem()
	{
		delete fFlag;
	}

	const BString& Name() const { return fName; }
	const BString& Code() const { return fCode; }

	virtual void
	Update(BView* owner, const BFont* font)
	{
		BListItem::Update(owner, font);
		font_height height;
		font->GetHeight(&height);
		SetHeight(std::max(ceilf(height.ascent + height.descent + height.leading) + 4,
			kFlagSize + 4));
		fBaseline = height.ascent;
	}

	virtual void
	DrawItem(BView* owner, BRect frame, bool complete)
	{
		if (IsSelected()) {
			owner->SetHighUIColor(B_LIST_SELECTED_BACKGROUND_COLOR);
			owner->FillRect(frame);
			owner->SetHighUIColor(B_LIST_SELECTED_ITEM_TEXT_COLOR);
		} else {
			owner->SetHighUIColor(B_LIST_BACKGROUND_COLOR);
			owner->FillRect(frame);
			owner->SetHighUIColor(B_LIST_ITEM_TEXT_COLOR);
		}

		if (!fFlagTried) {
			fFlagTried = true;
			BBitmap* flag = new BBitmap(BRect(0, 0, kFlagSize - 1, kFlagSize - 1), B_RGBA32);
			if (BLocaleRoster::Default()->GetFlagIconForCountry(flag, fCode.String()) == B_OK)
				fFlag = flag;
			else
				delete flag;
		}
		float left = frame.left + 6;
		if (fFlag != NULL) {
			owner->SetDrawingMode(B_OP_ALPHA);
			owner->DrawBitmap(fFlag,
				BPoint(left, frame.top + floorf((frame.Height() - kFlagSize) / 2)));
			owner->SetDrawingMode(B_OP_COPY);
		}
		owner->MovePenTo(left + kFlagSize + 8, frame.top + 2 + fBaseline);
		owner->DrawString(fName.String());
	}

private:
	BString		fName;
	BString		fCode;
	BBitmap*	fFlag;
	bool		fFlagTried;
	float		fBaseline;
};


// Runs a function in its own thread, because the lists and the lookup wait for the network.
static void
RunInThread(const char* name, std::function<void()> work)
{
	std::function<void()>* job = new std::function<void()>(work);
	thread_id thread = spawn_thread(
		[](void* data) -> int32 {
			std::function<void()>* job = static_cast<std::function<void()>*>(data);
			(*job)();
			delete job;
			return 0;
		},
		name, B_LOW_PRIORITY, job);
	if (thread < 0) {
		delete job;
		return;
	}
	resume_thread(thread);
}


PlacePicker::PlacePicker(BMessenger target, const char* city, const char* state,
	const char* country)
	:
	BWindow(BRect(160, 90, 820, 560), "Choose your place", B_TITLED_WINDOW_LOOK,
		B_MODAL_APP_WINDOW_FEEL, B_AUTO_UPDATE_SIZE_LIMITS | B_NOT_ZOOMABLE),
	fTarget(target),
	fWantedState(state),
	fWantedCity(city),
	fWantedCountry(country),
	fRequest(0),
	fChecking(false),
	fSettingText(false)
{
	fCountryFilter = new BTextControl("Country:", "", new BMessage(kMsgCountryFilter));
	fCountryFilter->SetModificationMessage(new BMessage(kMsgCountryFilter));
	fStateFilter = new BTextControl("State:", "", new BMessage(kMsgStateFilter));
	fStateFilter->SetModificationMessage(new BMessage(kMsgStateFilter));
	fCity = new BTextControl("City:", "", new BMessage(kMsgChoose));
	fCity->SetModificationMessage(new BMessage(kMsgCityEdited));

	fCountryList = new BListView("countries");
	fCountryList->SetSelectionMessage(new BMessage(kMsgCountrySelected));
	fStateList = new BListView("states");
	fStateList->SetSelectionMessage(new BMessage(kMsgStateSelected));
	fCityList = new BListView("cities");
	fCityList->SetSelectionMessage(new BMessage(kMsgCitySelected));
	fCityList->SetInvocationMessage(new BMessage(kMsgChoose));

	BScrollView* countryScroll = new BScrollView("countryScroll", fCountryList, 0, false, true);
	BScrollView* stateScroll = new BScrollView("stateScroll", fStateList, 0, false, true);
	BScrollView* cityScroll = new BScrollView("cityScroll", fCityList, 0, false, true);
	countryScroll->SetExplicitMinSize(BSize(210, 260));
	stateScroll->SetExplicitMinSize(BSize(190, 260));
	cityScroll->SetExplicitMinSize(BSize(190, 260));

	fStatus = new BStringView("status", "");
	fChoose = new BButton("Use this place", new BMessage(kMsgChoose));
	fChoose->MakeDefault(true);
	BButton* cancel = new BButton("Cancel", new BMessage(B_QUIT_REQUESTED));

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING)
			.AddGroup(B_VERTICAL, B_USE_HALF_ITEM_SPACING, 1.2f)
				.Add(fCountryFilter)
				.Add(countryScroll)
			.End()
			.AddGroup(B_VERTICAL, B_USE_HALF_ITEM_SPACING)
				.Add(fStateFilter)
				.Add(stateScroll)
			.End()
			.AddGroup(B_VERTICAL, B_USE_HALF_ITEM_SPACING)
				.Add(fCity)
				.Add(cityScroll)
			.End()
		.End()
		.Add(fStatus)
		.AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING)
			.AddGlue()
			.Add(cancel)
			.Add(fChoose)
		.End();

	_UpdateButton();
	_SetStatus("Loading the countries" B_UTF8_ELLIPSIS);
	_LoadCountries();
	fCountryFilter->MakeFocus(true);
}


void
PlacePicker::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgCountriesLoaded: {
			const char* error;
			if (message->FindString("error", &error) == B_OK) {
				_SetStatus(error);
				break;
			}
			fCountries.clear();
			const char* name;
			const char* code;
			for (int32 i = 0; message->FindString("name", i, &name) == B_OK
					&& message->FindString("code", i, &code) == B_OK;
				i++) {
				WeatherCountry country;
				country.name = name;
				country.code = code;
				fCountries.push_back(country);
			}
			_FillCountries();
			_SetStatus("Pick a country, then a state, then a city.");

			// open on the place that is saved now
			if (fWantedCountry.Length() > 0) {
				for (int32 i = 0; i < fCountryList->CountItems(); i++) {
					CountryItem* item = static_cast<CountryItem*>(fCountryList->ItemAt(i));
					if (item->Code().ICompare(fWantedCountry) == 0
						|| item->Name().ICompare(fWantedCountry) == 0) {
						fCountryList->Select(i);
						fCountryList->ScrollToSelection();
						break;
					}
				}
			}
			break;
		}

		case kMsgCountryFilter:
			_FillCountries();
			break;

		case kMsgCountrySelected:
			_SelectCountry();
			break;

		case kMsgStatesLoaded: {
			if (message->GetInt32("request", -1) != fRequest)
				break;
			fStates.clear();
			const char* name;
			for (int32 i = 0; message->FindString("name", i, &name) == B_OK; i++)
				fStates.push_back(BString(name));
			const char* error;
			if (message->FindString("error", &error) == B_OK)
				_SetStatus(error);
			else
				_SetStatus("Pick a state, or type the city.");
			fStateFilter->SetEnabled(!fStates.empty());
			_FillStates();
			if (fStates.empty()) {
				// small countries have no states: the city is looked up in the whole country
				fCity->MakeFocus(true);
				break;
			}
			if (fWantedState.Length() > 0) {
				for (int32 i = 0; i < fStateList->CountItems(); i++) {
					BStringItem* item = static_cast<BStringItem*>(fStateList->ItemAt(i));
					if (fWantedState.ICompare(item->Text()) == 0) {
						fStateList->Select(i);
						fStateList->ScrollToSelection();
						break;
					}
				}
				fWantedState = "";
			}
			break;
		}

		case kMsgStateFilter:
			_FillStates();
			break;

		case kMsgStateSelected:
			_SelectState();
			break;

		case kMsgCitiesLoaded: {
			if (message->GetInt32("request", -1) != fRequest)
				break;
			fCities.clear();
			const char* name;
			for (int32 i = 0; message->FindString("name", i, &name) == B_OK; i++)
				fCities.push_back(BString(name));
			const char* error;
			if (message->FindString("error", &error) == B_OK)
				_SetStatus(error);
			else
				_SetStatus("Pick a city, or type its name.");
			_FillCities();
			if (fWantedCity.Length() > 0) {
				fSettingText = true;
				fCity->SetText(fWantedCity.String());
				fSettingText = false;
				fWantedCity = "";
				_FillCities();
			}
			_UpdateButton();
			break;
		}

		case kMsgCitySelected: {
			int32 index = fCityList->CurrentSelection();
			if (index < 0)
				break;
			BStringItem* item = static_cast<BStringItem*>(fCityList->ItemAt(index));
			fSettingText = true;
			fCity->SetText(item->Text());
			fSettingText = false;
			_UpdateButton();
			break;
		}

		case kMsgCityEdited:
			if (!fSettingText)
				_FillCities();
			_UpdateButton();
			break;

		case kMsgChoose:
			_Choose();
			break;

		case kMsgPlaceChecked: {
			fChecking = false;
			const char* error;
			if (message->FindString("error", &error) == B_OK) {
				_SetStatus(error);
				_UpdateButton();
				break;
			}
			BMessage chosen(kMsgPlaceChosen);
			chosen.AddString("city", fCity->Text());
			chosen.AddString("state", fState.String());
			chosen.AddString("country", fCountryName.String());
			chosen.AddString("country_code", fCountryCode.String());
			chosen.AddString("place", message->GetString("place", ""));
			fTarget.SendMessage(&chosen);
			PostMessage(B_QUIT_REQUESTED);
			break;
		}

		default:
			BWindow::MessageReceived(message);
	}
}


void
PlacePicker::_LoadCountries()
{
	BMessenger self(this);
	RunInThread("countries", [self]() {
		std::vector<WeatherCountry> countries;
		BString error;
		BMessage reply(kMsgCountriesLoaded);
		if (ListCountries(countries, error) != B_OK)
			reply.AddString("error", error.String());
		for (size_t i = 0; i < countries.size(); i++) {
			reply.AddString("name", countries[i].name.String());
			reply.AddString("code", countries[i].code.String());
		}
		self.SendMessage(&reply);
	});
}


void
PlacePicker::_SelectCountry()
{
	int32 index = fCountryList->CurrentSelection();
	if (index < 0)
		return;
	CountryItem* item = static_cast<CountryItem*>(fCountryList->ItemAt(index));
	if (item->Code() == fCountryCode)
		return;
	fCountryName = item->Name();
	fCountryCode = item->Code();
	fState = "";
	fStates.clear();
	fCities.clear();
	_FillStates();
	_FillCities();
	fSettingText = true;
	fCity->SetText("");
	fStateFilter->SetText("");
	fSettingText = false;
	_UpdateButton();

	int32 request = ++fRequest;
	BString country = fCountryName;
	BString text("Loading the states of ");
	text << country << B_UTF8_ELLIPSIS;
	_SetStatus(text.String());
	BMessenger self(this);
	RunInThread("states", [self, request, country]() {
		std::vector<BString> states;
		BString error;
		BMessage reply(kMsgStatesLoaded);
		reply.AddInt32("request", request);
		if (ListStates(country.String(), states, error) != B_OK)
			reply.AddString("error", error.String());
		for (size_t i = 0; i < states.size(); i++)
			reply.AddString("name", states[i].String());
		self.SendMessage(&reply);
	});
}


void
PlacePicker::_SelectState()
{
	int32 index = fStateList->CurrentSelection();
	if (index < 0)
		return;
	BStringItem* item = static_cast<BStringItem*>(fStateList->ItemAt(index));
	if (fState == item->Text())
		return;
	fState = item->Text();
	fCities.clear();
	_FillCities();

	int32 request = ++fRequest;
	BString country = fCountryName;
	BString state = fState;
	BString text("Loading the cities of ");
	text << state << B_UTF8_ELLIPSIS;
	_SetStatus(text.String());
	BMessenger self(this);
	RunInThread("cities", [self, request, country, state]() {
		std::vector<BString> cities;
		BString error;
		BMessage reply(kMsgCitiesLoaded);
		reply.AddInt32("request", request);
		if (ListCities(country.String(), state.String(), cities, error) != B_OK)
			reply.AddString("error", error.String());
		for (size_t i = 0; i < cities.size(); i++)
			reply.AddString("name", cities[i].String());
		self.SendMessage(&reply);
	});
}


void
PlacePicker::_Choose()
{
	if (fChecking)
		return;
	BString city(fCity->Text());
	city.Trim();
	if (fCountryCode.Length() == 0) {
		_SetStatus("Pick a country first.");
		return;
	}
	if (city.Length() == 0) {
		_SetStatus("Pick or type a city first.");
		return;
	}

	fChecking = true;
	_UpdateButton();
	BString text("Looking for ");
	text << city;
	if (fState.Length() > 0)
		text << ", " << fState;
	text << ", " << fCountryName << B_UTF8_ELLIPSIS;
	_SetStatus(text.String());

	BMessenger self(this);
	BString state = fState;
	BString code = fCountryCode;
	BString country = fCountryName;
	RunInThread("place", [self, city, state, code, country]() {
		WeatherPlace place;
		BString error;
		BMessage reply(kMsgPlaceChecked);
		if (LookupCity(city.String(), state.String(), code.String(), place, error) != B_OK) {
			// the message names the country by its code; the name reads better
			error.ReplaceAll(BString(" in ") << code << ".", BString(" in ") << country << ".");
			error.ReplaceAll(BString("exists in ") << code << ",",
				BString("exists in ") << country << ",");
			reply.AddString("error", error.String());
		} else
			reply.AddString("place", place.name.String());
		self.SendMessage(&reply);
	});
}


bool
PlacePicker::_Matches(const BString& name, const BTextControl* filter) const
{
	BString wanted = FoldPlaceText(filter->Text());
	wanted.Trim();
	if (wanted.Length() == 0)
		return true;
	return FoldPlaceText(name.String()).FindFirst(wanted) >= 0;
}


void
PlacePicker::_FillCountries()
{
	fCountryList->MakeEmpty();
	for (size_t i = 0; i < fCountries.size(); i++) {
		if (_Matches(fCountries[i].name, fCountryFilter))
			fCountryList->AddItem(new CountryItem(fCountries[i]));
	}
	if (fCountryList->CountItems() == 0 && !fCountries.empty())
		_SetStatus("No country matches that. Check the spelling.");
}


void
PlacePicker::_FillStates()
{
	fStateList->MakeEmpty();
	for (size_t i = 0; i < fStates.size(); i++) {
		if (_Matches(fStates[i], fStateFilter))
			fStateList->AddItem(new BStringItem(fStates[i].String()));
	}
	if (fStateList->CountItems() == 0 && !fStates.empty())
		_SetStatus("No state matches that. Check the spelling.");
}


void
PlacePicker::_FillCities()
{
	fCityList->MakeEmpty();
	for (size_t i = 0; i < fCities.size(); i++) {
		if (_Matches(fCities[i], fCity))
			fCityList->AddItem(new BStringItem(fCities[i].String()));
	}
}


void
PlacePicker::_SetStatus(const char* text)
{
	fStatus->SetText(text);
}


void
PlacePicker::_UpdateButton()
{
	BString city(fCity->Text());
	city.Trim();
	fChoose->SetEnabled(!fChecking && fCountryCode.Length() > 0 && city.Length() > 0);
}
