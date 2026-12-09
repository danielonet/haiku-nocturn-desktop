/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Settings: one app for every part of the desktop. Pages for
// Appearance, Layout, Launcher, Screen saver, Apps and Reset. Changes apply
// right away. Settings live in ~/config/settings/Nocturne, one file per
// component, watched by the component that reads it.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <Alert.h>
#include <Application.h>
#include <Box.h>
#include <Button.h>
#include <CardLayout.h>
#include <CheckBox.h>
#include <DecoratorPrivate.h>
#include <FindDirectory.h>
#include <Font.h>
#include <GroupLayout.h>
#include <InterfacePrivate.h>
#include <LayoutBuilder.h>
#include <ListView.h>
#include <Menu.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <Message.h>
#include <Messenger.h>
#include <OS.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <RadioButton.h>
#include <Roster.h>
#include <ScrollView.h>
#include <SeparatorView.h>
#include <Slider.h>
#include <StringView.h>
#include <TextControl.h>
#include <View.h>
#include <Window.h>

#include "NocturneFonts.h"
#include "NocturnePalette.h"
#include "NocturneSettings.h"
#include "NocturneWeather.h"

using namespace Nocturne;

static const char* kSignature = "application/x-vnd.Nocturne-Settings";
// the dock runs under the Deskbar's signature (see Dock.cpp), so it is started by path
static const char* kDockSignature = "application/x-vnd.Be-TSKB";

enum {
	kMsgPage = 'page',
	kMsgPalette = 'palt',
	kMsgAccent = 'accn',
	kMsgFontSet = 'fset',
	kMsgNocturneLook = 'nlok',
	kMsgLayout = 'layo',
	kMsgSaver = 'sver',
	kMsgSaverInterval = 'sint',
	kMsgLauncher = 'lnch',
	kMsgDockSize = 'dksz',
	kMsgDockHide = 'dkhd',
	kMsgWeatherToggle = 'wtgl',
	kMsgWeatherFind = 'wfnd',
	kMsgWeatherOption = 'wopt',
	kMsgWeatherRefresh = 'wrfr',
	kMsgWeatherDone = 'wdon',
	kMsgShowPage = 'shpg',
	kMsgOwner = 'ownr',
	kMsgInstall = 'inst',
	kMsgResetDefaults = 'rdef',
	kMsgResetStock = 'rstk'
};


static void
ApplyNocturneLook(bool nocturne)
{
	BPath path;
	find_directory(B_USER_NONPACKAGED_ADDONS_DIRECTORY, &path);
	BPath decor(path), look(path);
	decor.Append("decorators/Nocturne");
	look.Append("control_look/NocturneControlLook");
	BPrivate::set_decorator(BString(nocturne ? decor.Path() : "Default"));
	BPrivate::set_control_look(BString(nocturne ? look.Path() : ""));
}


static void
QuitApp(const char* signature)
{
	BMessenger(signature).SendMessage(B_QUIT_REQUESTED);
}


// The Deskbar is a launch_daemon service, so quitting it only makes the daemon
// start it again. launch_roster stop/start keeps it stopped or brings it back.
static void
ApplyNocturneLayout(bool dock)
{
	if (dock) {
		system("launch_roster stop x-vnd.Be-TSKB");
		if (!be_roster->IsRunning(kDockSignature)) {
			BPath dockPath;
			find_directory(B_USER_NONPACKAGED_DIRECTORY, &dockPath);
			dockPath.Append("apps/Nocturne/NocturneDock");
			entry_ref dockRef;
			if (get_ref_for_path(dockPath.Path(), &dockRef) == B_OK)
				be_roster->Launch(&dockRef);
		}
	} else {
		QuitApp(kDockSignature);
		system("launch_roster start x-vnd.Be-TSKB");
	}
}


static void
RunInTerminal(const char* title, const char* command)
{
	const char* args[] = {"-t", title, "/bin/sh", "-c", command, NULL};
	be_roster->Launch("application/x-vnd.Haiku-Terminal", 5, args);
}


class SettingsWindow : public BWindow {
public:
	SettingsWindow()
		:
		BWindow(BRect(120, 90, 1000, 640), "Nocturne Settings", B_TITLED_WINDOW,
			B_AUTO_UPDATE_SIZE_LIMITS | B_QUIT_ON_WINDOW_CLOSE),
		fAppearance("appearance"),
		fLayout("layout"),
		fLauncher("launcher"),
		fSaver("screensaver")
	{
		fAppearance.Load();
		fLayout.Load();
		fLauncher.Load();
		fSaver.Load();
		_Build();
	}

	virtual void
	MessageReceived(BMessage* m)
	{
		switch (m->what) {
		case kMsgPage: {
			int32 i = fPages->CurrentSelection();
			if (i >= 0)
				fCards->SetVisibleItem(i);
			break;
		}
		case kMsgShowPage: {
			// "NocturneSettings weather" opens on the Weather page
			const char* name;
			if (m->FindString("page", &name) != B_OK)
				break;
			for (int32 i = 0; i < fPages->CountItems(); i++) {
				BStringItem* item = static_cast<BStringItem*>(fPages->ItemAt(i));
				if (strcasecmp(item->Text(), name) == 0)
					fPages->Select(i);
			}
			Activate();
			break;
		}
		case kMsgPalette: {
			const char* v;
			if (m->FindString("value", &v) == B_OK)
				_SetPalette(v);
			break;
		}
		case kMsgAccent: {
			int32 i;
			if (m->FindInt32("index", &i) == B_OK) {
				fAppearance.Set("accent", kAccentNames[i]);
				fAppearance.Save();
				_ApplyColors();
			}
			break;
		}
		case kMsgFontSet: {
			int32 i;
			if (m->FindInt32("index", &i) != B_OK)
				break;
			float size = static_cast<float>(fAppearance.GetInt("fontsize", 12));
			if (Nocturne::ApplyFontSet(i, size)) {
				fAppearance.SetInt("fontset", i);
				fAppearance.Save();
				fFontNote->SetText("Applied. Running apps pick up the new fonts when reopened.");
			} else {
				fFontNote->SetText(
					BString("Not installed yet. Install it from the Apps page: pkgman install ")
					<< Nocturne::kFontSets[i].package);
			}
			break;
		}
		case kMsgNocturneLook: {
			bool on = fLookBox->Value() == B_CONTROL_ON;
			ApplyNocturneLook(on);
			fAppearance.Set("look", on ? "nocturne" : "stock");
			fAppearance.Save();
			break;
		}
		case kMsgLayout: {
			const char* v;
			if (m->FindString("value", &v) == B_OK) {
				fLayout.Set("mode", v);
				fLayout.Save();
				ApplyNocturneLayout(strcmp(v, "dock") == 0);
			}
			break;
		}
		case kMsgDockSize:
		case kMsgDockHide: {
			// the dock keeps its pinned items in the same file, so it is read again first
			Settings dock("dock");
			dock.Load();
			const char* v;
			if (m->what == kMsgDockSize && m->FindString("value", &v) == B_OK)
				dock.Set("size", v);
			else if (m->what == kMsgDockHide)
				dock.SetBool("autohide", fDockHide->Value() == B_CONTROL_ON);
			dock.Save();
			break;
		}
		case kMsgWeatherToggle: {
			Settings weather("weather");
			weather.Load();
			weather.SetBool("enabled", fWeatherEnabled->Value() == B_CONTROL_ON);
			weather.SetBool("saver", fWeatherSaver->Value() == B_CONTROL_ON);
			weather.Save();
			Settings bar("topbar");
			bar.Load();
			bar.SetBool("showweather", fWeatherBar->Value() == B_CONTROL_ON);
			bar.Save();
			_ShowWeatherStatus();
			if (fWeatherEnabled->Value() == B_CONTROL_ON)
				_FetchWeather(false);
			break;
		}
		case kMsgWeatherFind: {
			Settings weather("weather");
			weather.Load();
			weather.Set("city", fCity->Text());
			weather.Set("country", fCountry->Text());
			weather.SetBool("enabled", true);
			weather.Save();
			fWeatherEnabled->SetValue(B_CONTROL_ON);
			fWeatherStatus->SetText("Looking up the place" B_UTF8_ELLIPSIS);
			_FetchWeather(true);
			break;
		}
		case kMsgWeatherRefresh:
			fWeatherStatus->SetText("Asking the weather service" B_UTF8_ELLIPSIS);
			_FetchWeather(true);
			break;
		case kMsgWeatherOption: {
			const char* key;
			const char* value;
			if (m->FindString("key", &key) == B_OK && m->FindString("value", &value) == B_OK) {
				Settings weather("weather");
				weather.Load();
				weather.Set(key, value);
				weather.Save();
				_ShowWeatherStatus();
			}
			break;
		}
		case kMsgWeatherDone: {
			const char* error;
			if (m->FindString("error", &error) == B_OK && error[0] != '\0')
				fWeatherStatus->SetText(error);
			else
				_ShowWeatherStatus();
			break;
		}
		case kMsgLauncher:
		case kMsgSaver:
		case kMsgSaverInterval:
		case kMsgOwner:
			_SaveComponentPages();
			break;
		case kMsgInstall: {
			const char* pkgs;
			if (m->FindString("packages", &pkgs) == B_OK) {
				BString cmd("pkgman install -y ");
				cmd << pkgs << "; echo; echo Done. You can close this window.; read x";
				RunInTerminal("Nocturne: install", cmd.String());
			}
			break;
		}
		case kMsgResetDefaults:
			_Reset(false);
			break;
		case kMsgResetStock:
			_Reset(true);
			break;
		default:
			BWindow::MessageReceived(m);
		}
	}

private:
	BRadioButton*
	_Radio(const char* label, uint32 what, const char* value, bool on)
	{
		BMessage* m = new BMessage(what);
		m->AddString("value", value);
		BRadioButton* r = new BRadioButton(label, m);
		r->SetValue(on ? B_CONTROL_ON : B_CONTROL_OFF);
		return r;
	}

	BCheckBox*
	_Check(const char* label, uint32 what, bool on)
	{
		BCheckBox* c = new BCheckBox(label, new BMessage(what));
		c->SetValue(on ? B_CONTROL_ON : B_CONTROL_OFF);
		return c;
	}

	BStringView*
	_Title(const char* title, const char* sub)
	{
		BStringView* t = new BStringView(NULL, title);
		BFont f(be_bold_font);
		f.SetSize(f.Size() * 1.6f);
		t->SetFont(&f);
		(void)sub;
		return t;
	}

	void
	_SetPalette(const char* value)
	{
		fAppearance.Set("palette", value);
		fAppearance.Save();
		if (strcmp(value, "stock") == 0) {
			set_ui_colors(NULL);
			ApplyNocturneLook(false);
			fLookBox->SetValue(B_CONTROL_OFF);
		} else
			_ApplyColors();
	}

	void
	_ApplyColors()
	{
		BString palette = fAppearance.Get("palette", "dark");
		if (palette == "stock")
			return;
		ApplyPalette(KindFromName(palette.String()),
			AccentIndexFor(fAppearance.Get("accent", "Yellow").String()));
	}

	void
	_SaveComponentPages()
	{
		static const char* kLauncherGroups[] = {"apps", "mail", "people", "files", "actions"};
		for (int32 i = 0; i < 5; i++)
			fLauncher.SetBool(kLauncherGroups[i], fLauncherChecks[i]->Value() == B_CONTROL_ON);
		fLauncher.SetBool("footer", fLauncherFooter->Value() == B_CONTROL_ON);
		fLauncher.Save();

		static const char* kGroups[] = {"night_sky", "lighthouses", "winter_forest", "rain", "forest"};
		for (int32 i = 0; i < 5; i++)
			fSaver.SetBool(kGroups[i], fSaverGroups[i]->Value() == B_CONTROL_ON);
		fSaver.SetInt("seconds", fInterval->Value());
		fSaver.SetBool("fade", fFade->Value() == B_CONTROL_ON);
		static const char* kWidgets[] = {
			"clock", "moon", "now_playing", "battery", "haiku", "updates", "away_since", "credit"};
		for (int32 i = 0; i < 8; i++)
			fSaver.SetBool(kWidgets[i], fWidgets[i]->Value() == B_CONTROL_ON);
		fSaver.Set("owner_message", fOwner->Text());
		fSaver.Save();
	}

	void
	_Reset(bool stock)
	{
		if (stock) {
			set_ui_colors(NULL);
			ApplyNocturneLook(false);
			Nocturne::ApplyFontSet(3, 12);
			ApplyNocturneLayout(false);
			fAppearance.Set("palette", "stock");
			fAppearance.Set("look", "stock");
			fAppearance.Set("fontset", "3");
			fLayout.Set("mode", "deskbar");
		} else {
			fAppearance.Set("palette", "dark");
			fAppearance.Set("accent", "Yellow");
			fAppearance.Set("look", "nocturne");
			fAppearance.Set("fontset", "0");
			fLayout.Set("mode", "dock");
			_ApplyColors();
			ApplyNocturneLook(true);
			Nocturne::ApplyFontSet(0, 12);
		}
		fAppearance.Save();
		fLayout.Save();
		BAlert* a = new BAlert("Reset",
			stock ? "Haiku is back to its stock look. Apps that are already open "
					"change when you reopen them."
				  : "Nocturne defaults are back: dark palette, yellow accent, Inter "
					"fonts and the dock. Reopen apps to see the controls.",
			"OK");
		a->Go(NULL);
	}

	void
	_Build()
	{
		fPages = new BListView();
		const char* names[] = {
			"Appearance", "Layout", "Weather", "Launcher", "Screen saver", "Apps", "Reset"};
		for (int32 i = 0; i < 7; i++)
			fPages->AddItem(new BStringItem(names[i]));
		fPages->SetSelectionMessage(new BMessage(kMsgPage));
		fPages->Select(0);
		BScrollView* pages = new BScrollView("pages", fPages, 0, false, false, B_NO_BORDER);
		pages->SetExplicitMinSize(BSize(190, B_SIZE_UNSET));
		pages->SetExplicitMaxSize(BSize(190, B_SIZE_UNLIMITED));

		BView* cards = new BView("cards", 0);
		fCards = new BCardLayout();
		cards->SetLayout(fCards);
		fCards->AddView(_AppearancePage());
		fCards->AddView(_LayoutPage());
		fCards->AddView(_WeatherPage());
		fCards->AddView(_LauncherPage());
		fCards->AddView(_SaverPage());
		fCards->AddView(_AppsPage());
		fCards->AddView(_ResetPage());

		BLayoutBuilder::Group<>(this, B_HORIZONTAL, B_USE_DEFAULT_SPACING)
			.SetInsets(0)
			.Add(pages)
			.Add(cards, 3.0f)
			.End();
	}

	BView*
	_Page(BGroupLayout*& g)
	{
		BView* v = new BView("page", 0);
		g = new BGroupLayout(B_VERTICAL, B_USE_DEFAULT_SPACING);
		v->SetLayout(g);
		g->SetInsets(B_USE_BIG_INSETS);
		return v;
	}

	BView*
	_AppearancePage()
	{
		BGroupLayout* g;
		BView* v = _Page(g);
		g->AddView(_Title("Appearance", NULL));
		g->AddView(new BStringView(
			NULL, "How windows and controls look, the palette, the accent color and fonts."));
		BString pal = fAppearance.Get("palette", "dark");
		g->AddView(
			_Radio("Nocturne Dark: night colors, yellow tab", kMsgPalette, "dark", pal == "dark"));
		g->AddView(
			_Radio("Nocturne Sepia: warm paper, brown ink", kMsgPalette, "sepia", pal == "sepia"));
		g->AddView(_Radio("Haiku: the stock look", kMsgPalette, "stock", pal == "stock"));

		BPopUpMenu* accent = new BPopUpMenu("accent");
		int32 cur = AccentIndexFor(fAppearance.Get("accent", "Yellow").String());
		for (int32 i = 0; i < 7; i++) {
			BMessage* m = new BMessage(kMsgAccent);
			m->AddInt32("index", i);
			BMenuItem* item = new BMenuItem(kAccentNames[i], m);
			item->SetMarked(i == cur);
			accent->AddItem(item);
		}
		g->AddView(new BMenuField("Accent color:", accent));

		fLookBox =
			_Check("Use Nocturne window tabs and flat controls (reopen apps to see the controls)",
				kMsgNocturneLook, fAppearance.Get("look", "nocturne") == "nocturne");
		g->AddView(fLookBox);

		BPopUpMenu* fonts = new BPopUpMenu("fonts");
		int32 fcur = fAppearance.GetInt("fontset", 0);
		for (int32 i = 0; i < Nocturne::kFontSetCount; i++) {
			BMessage* m = new BMessage(kMsgFontSet);
			m->AddInt32("index", i);
			BString label(Nocturne::kFontSets[i].name);
			if (!Nocturne::FontSetAvailable(Nocturne::kFontSets[i]))
				label << " (not installed)";
			BMenuItem* item = new BMenuItem(label.String(), m);
			item->SetMarked(i == fcur);
			fonts->AddItem(item);
		}
		g->AddView(new BMenuField("Font set:", fonts));
		fFontNote = new BStringView(NULL, "");
		g->AddView(fFontNote);
		g->AddItem(BSpaceLayoutItem::CreateGlue());
		return v;
	}

	BView*
	_LayoutPage()
	{
		BGroupLayout* g;
		BView* v = _Page(g);
		g->AddView(_Title("Layout", NULL));
		g->AddView(
			new BStringView(NULL, "Where the app list, the clock and the status icons live."));
		BString mode = fLayout.Get("mode", "dock");
		g->AddView(
			_Radio("Top bar and dock, with a start button", kMsgLayout, "dock", mode == "dock"));
		g->AddView(_Radio("Deskbar: Haiku's own, in the top-right corner", kMsgLayout, "deskbar",
			mode == "deskbar"));
		g->AddView(new BStringView(
			NULL, "Switching starts or quits the Nocturne dock and the Deskbar right away."));

		g->AddView(new BSeparatorView(B_HORIZONTAL));
		g->AddView(new BStringView(NULL, "Dock (right-click the dock for the same options)"));
		Settings dock("dock");
		dock.Load();
		BString size = dock.Get("size", "medium");
		BPopUpMenu* sizes = new BPopUpMenu("sizes");
		static const char* const kSizeNames[] = {"small", "medium", "large"};
		static const char* const kSizeLabels[] = {"Small", "Medium", "Large"};
		for (int32 i = 0; i < 3; i++) {
			BMessage* m = new BMessage(kMsgDockSize);
			m->AddString("value", kSizeNames[i]);
			BMenuItem* item = new BMenuItem(kSizeLabels[i], m);
			item->SetMarked(size == kSizeNames[i]);
			sizes->AddItem(item);
		}
		g->AddView(new BMenuField("Dock size:", sizes));
		fDockHide = _Check("Hide the dock until the mouse reaches the bottom edge", kMsgDockHide,
			dock.GetBool("autohide", false));
		g->AddView(fDockHide);
		g->AddItem(BSpaceLayoutItem::CreateGlue());
		return v;
	}

	// A pop-up menu that saves its choice under a key of the weather settings.
	BMenuField*
	_WeatherChoice(const char* label, const char* key, const char* const* values,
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
	_WeatherPage()
	{
		BGroupLayout* g;
		BView* v = _Page(g);
		g->AddView(_Title("Weather", NULL));
		g->AddView(new BStringView(NULL,
			"Type your city. The weather shows in the top bar, and the screen saver and lock "
			"screen follow it."));

		Settings weather("weather");
		weather.Load();
		Settings bar("topbar");
		bar.Load();
		fWeatherEnabled = _Check("Use the weather", kMsgWeatherToggle,
			weather.GetBool("enabled", false));
		fWeatherEnabled->SetTarget(this);
		g->AddView(fWeatherEnabled);

		// city and country side by side, to keep the page short
		BView* place = new BView("place", 0);
		BGroupLayout* placeLayout = new BGroupLayout(B_HORIZONTAL, B_USE_DEFAULT_SPACING);
		placeLayout->SetInsets(0);
		place->SetLayout(placeLayout);
		fCity = new BTextControl("City:", weather.Get("city", "").String(),
			new BMessage(kMsgWeatherFind));
		fCity->SetTarget(this);
		placeLayout->AddView(fCity);
		fCountry = new BTextControl("Country:", weather.Get("country", "").String(),
			new BMessage(kMsgWeatherFind));
		fCountry->SetTarget(this);
		placeLayout->AddView(fCountry);
		g->AddView(place);
		BButton* find = new BButton("Find this place and show its weather", new BMessage(kMsgWeatherFind));
		find->SetTarget(this);
		g->AddView(find);
		fWeatherStatus = new BStringView(NULL, "");
		g->AddView(fWeatherStatus);
		fWeatherScene = new BStringView(NULL, "");
		g->AddView(fWeatherScene);
		g->AddView(new BSeparatorView(B_HORIZONTAL));

		// two columns: what the top bar shows, and what the screen saver does
		BView* columns = new BView("columns", 0);
		BGroupLayout* columnsLayout = new BGroupLayout(B_HORIZONTAL, B_USE_BIG_SPACING);
		columnsLayout->SetInsets(0);
		columns->SetLayout(columnsLayout);
		BView* left = new BView("left", 0);
		BGroupLayout* leftLayout = new BGroupLayout(B_VERTICAL, B_USE_DEFAULT_SPACING);
		leftLayout->SetInsets(0);
		left->SetLayout(leftLayout);
		BView* right = new BView("right", 0);
		BGroupLayout* rightLayout = new BGroupLayout(B_VERTICAL, B_USE_DEFAULT_SPACING);
		rightLayout->SetInsets(0);
		right->SetLayout(rightLayout);
		columnsLayout->AddView(left);
		columnsLayout->AddView(right);

		leftLayout->AddView(new BStringView(NULL, "Top bar"));
		static const char* const kUnitValues[] = {"c", "f"};
		static const char* const kUnitLabels[] = {"Celsius", "Fahrenheit"};
		leftLayout->AddView(_WeatherChoice("Temperature:", "units", kUnitValues, kUnitLabels, 2, "c"));
		static const char* const kRefreshValues[] = {"5", "10", "15", "30", "60"};
		static const char* const kRefreshLabels[] = {
			"Every 5 minutes", "Every 10 minutes", "Every 15 minutes", "Every 30 minutes",
			"Every hour"};
		leftLayout->AddView(_WeatherChoice("Update:", "refresh", kRefreshValues, kRefreshLabels, 5, "15"));
		BButton* refresh = new BButton("Update now", new BMessage(kMsgWeatherRefresh));
		refresh->SetTarget(this);
		leftLayout->AddView(refresh);
		fWeatherBar = _Check("Show the weather in the top bar", kMsgWeatherToggle,
			bar.GetBool("showweather", true));
		fWeatherBar->SetTarget(this);
		leftLayout->AddView(fWeatherBar);
		leftLayout->AddItem(BSpaceLayoutItem::CreateGlue());

		rightLayout->AddView(new BStringView(NULL, "Screen saver and lock screen"));
		fWeatherSaver = _Check("Change them with the weather",
			kMsgWeatherToggle, weather.GetBool("saver", true));
		fWeatherSaver->SetTarget(this);
		rightLayout->AddView(fWeatherSaver);
		static const char* const kSceneValues[] = {
			"rain", "night_sky", "lighthouses", "forest", "winter_forest"};
		static const struct {
			const char* key;
			const char* label;
			const char* fallback;
		} kSlots[] = {{"scene_day_rain", "Daytime, rain or storm:", "lighthouses"},
			{"scene_night_rain", "Night, rain or storm:", "rain"},
			{"scene_day_dry", "Daytime, no rain:", "forest"},
			{"scene_night_dry", "Night, no rain:", "night_sky"},
			{"scene_day_snow", "Daytime, snow:", "winter_forest"},
			{"scene_night_snow", "Night, snow:", "winter_forest"}};
		for (size_t i = 0; i < sizeof(kSlots) / sizeof(kSlots[0]); i++) {
			rightLayout->AddView(_WeatherChoice(kSlots[i].label, kSlots[i].key, kSceneValues,
				Nocturne::kSceneLabels, Nocturne::kSceneCount, kSlots[i].fallback));
		}
		static const char* const kForceValues[] = {
			"auto", "rain", "night_sky", "lighthouses", "forest", "winter_forest"};
		static const char* const kForceLabels[] = {
			"Follow the weather", "Rain", "Night sky", "Lighthouses", "Forest", "Winter forest"};
		rightLayout->AddView(_WeatherChoice("Always show:", "force", kForceValues, kForceLabels, 6, "auto"));
		g->AddView(columns);
		g->AddView(new BStringView(NULL, "Weather data by Open-Meteo.com (CC BY 4.0)."));
		g->AddItem(BSpaceLayoutItem::CreateGlue());
		_ShowWeatherStatus();
		return v;
	}

	// What the weather is now and which scene it asks for.
	void
	_ShowWeatherStatus()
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
			fWeatherStatus->SetText("No weather yet. Type a city and press the button.");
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

	// Asks the weather service in another thread, because it waits for the network.
	void
	_FetchWeather(bool force)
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

	BView*
	_LauncherPage()
	{
		BGroupLayout* g;
		BView* v = _Page(g);
		g->AddView(_Title("Launcher", NULL));
		g->AddView(
			new BStringView(NULL, "Shortcut: Alt + Space (set in the Shortcuts preferences)."));
		static const char* labels[] = {"Apps", "Mail", "People", "Files", "Actions"};
		static const char* keys[] = {"apps", "mail", "people", "files", "actions"};
		for (int32 i = 0; i < 5; i++) {
			fLauncherChecks[i] = _Check(labels[i], kMsgLauncher, fLauncher.GetBool(keys[i], true));
			g->AddView(fLauncherChecks[i]);
		}
		fLauncherFooter = _Check(
			"Show the BFS query in the footer", kMsgLauncher, fLauncher.GetBool("footer", true));
		g->AddView(fLauncherFooter);
		g->AddItem(BSpaceLayoutItem::CreateGlue());
		return v;
	}

	BView*
	_SaverPage()
	{
		BGroupLayout* g;
		BView* v = _Page(g);
		g->AddView(_Title("Screen saver", NULL));
		g->AddView(new BStringView(NULL, "Images, timing and the widgets around the clock."));
		BView* columns = new BView("columns", 0);
		BGroupLayout* columnsLayout = new BGroupLayout(B_HORIZONTAL, B_USE_BIG_SPACING);
		columnsLayout->SetInsets(0);
		columns->SetLayout(columnsLayout);
		BView* left = new BView("left", 0);
		BGroupLayout* leftLayout = new BGroupLayout(B_VERTICAL, B_USE_DEFAULT_SPACING);
		leftLayout->SetInsets(0);
		left->SetLayout(leftLayout);
		BView* right = new BView("right", 0);
		BGroupLayout* rightLayout = new BGroupLayout(B_VERTICAL, B_USE_DEFAULT_SPACING);
		rightLayout->SetInsets(0);
		right->SetLayout(rightLayout);
		columnsLayout->AddView(left);
		columnsLayout->AddView(right);
		g->AddView(columns);

		leftLayout->AddView(new BStringView(NULL, "Photos (when the weather does not choose)"));
		static const char* glabels[] = {"Night sky", "Lighthouses", "Winter forest", "Rain", "Forest"};
		static const char* gkeys[] = {"night_sky", "lighthouses", "winter_forest", "rain", "forest"};
		for (int32 i = 0; i < 5; i++) {
			fSaverGroups[i] = _Check(glabels[i], kMsgSaver, fSaver.GetBool(gkeys[i], i == 0));
			leftLayout->AddView(fSaverGroups[i]);
		}
		leftLayout->AddItem(BSpaceLayoutItem::CreateGlue());
		fInterval = new BSlider(
			"interval", "Seconds per image", new BMessage(kMsgSaverInterval), 5, 120, B_HORIZONTAL);
		// the slider and the fade box sit under the two columns
		fInterval->SetValue(fSaver.GetInt("seconds", 30));
		fInterval->SetHashMarks(B_HASH_MARKS_BOTTOM);
		fInterval->SetHashMarkCount(5);
		fInterval->SetLimitLabels("5", "120");
		fInterval->SetTarget(this);
		g->AddView(fInterval);
		fFade = _Check("Crossfade between images", kMsgSaver, fSaver.GetBool("fade", true));
		g->AddView(fFade);
		rightLayout->AddView(new BStringView(NULL, "Around the clock"));
		static const char* wlabels[] = {"Clock and date", "Moon phase with sunrise or sunset",
			"Now playing", "Battery", "Haiku of the day", "Updates ready", "Away since",
			"Group name and photo credit"};
		static const char* wkeys[] = {
			"clock", "moon", "now_playing", "battery", "haiku", "updates", "away_since", "credit"};
		for (int32 i = 0; i < 8; i++) {
			fWidgets[i] = _Check(wlabels[i], kMsgSaver, fSaver.GetBool(wkeys[i], true));
			rightLayout->AddView(fWidgets[i]);
		}
		rightLayout->AddItem(BSpaceLayoutItem::CreateGlue());
		fOwner = new BTextControl(
			"Owner message:", fSaver.Get("owner_message", "").String(), new BMessage(kMsgOwner));
		fOwner->SetTarget(this);
		g->AddView(fOwner);
		g->AddItem(BSpaceLayoutItem::CreateGlue());
		return v;
	}

	BView*
	_AppsPage()
	{
		BGroupLayout* g;
		BView* v = _Page(g);
		g->AddView(_Title("Apps", NULL));
		g->AddView(
			new BStringView(NULL, "Install the Nocturne fonts, starter apps and optional apps."));

		struct {
			const char* label;
			const char* packages;
		} rows[] = {
			{"Install Inter and JetBrains Mono", "inter jetbrains_mono"},
			{"Install IBM Plex", "ibm_plex"},
			{"Install DejaVu", "dejavu"},
			{"Install the Nocturne starter apps", "nocturne_desktop"},
			{"Install the optional apps (LibreOffice)", "nocturne_desktop_extras"},
		};

		for (int32 i = 0; i < 5; i++) {
			BMessage* m = new BMessage(kMsgInstall);
			m->AddString("packages", rows[i].packages);
			g->AddView(new BButton(rows[i].label, m));
		}
		g->AddItem(BSpaceLayoutItem::CreateGlue());
		return v;
	}

	BView*
	_ResetPage()
	{
		BGroupLayout* g;
		BView* v = _Page(g);
		g->AddView(_Title("Reset", NULL));
		g->AddView(new BStringView(NULL, "Go back to Nocturne's defaults, or to stock Haiku."));
		g->AddView(new BButton("Nocturne defaults", new BMessage(kMsgResetDefaults)));
		g->AddView(new BButton("Stock Haiku", new BMessage(kMsgResetStock)));
		g->AddItem(BSpaceLayoutItem::CreateGlue());
		return v;
	}

	Settings fAppearance, fLayout, fLauncher, fSaver;
	BListView* fPages;
	BCardLayout* fCards;
	BCheckBox* fLookBox;
	BStringView* fFontNote;
	BCheckBox* fLauncherChecks[5];
	BCheckBox* fLauncherFooter;
	BCheckBox* fDockHide;
	BCheckBox* fSaverGroups[5];
	BCheckBox* fWeatherEnabled;
	BCheckBox* fWeatherBar;
	BCheckBox* fWeatherSaver;
	BTextControl* fCity;
	BTextControl* fCountry;
	BStringView* fWeatherStatus;
	BStringView* fWeatherScene;
	BCheckBox* fFade;
	BCheckBox* fWidgets[8];
	BSlider* fInterval;
	BTextControl* fOwner;
};


class SettingsApp : public BApplication {
public:
	SettingsApp()
		:
		BApplication(kSignature),
		fWindow(NULL)
	{
	}

	virtual void
	ReadyToRun()
	{
		fWindow = new SettingsWindow();
		fWindow->Show();
		if (fPage.Length() > 0)
			_ShowPage();
	}

	virtual void
	ArgvReceived(int32 argc, char** argv)
	{
		if (argc < 2)
			return;
		// the last argument is the page, whether or not the roster added the program name
		fPage = argv[argc - 1];
		if (fWindow != NULL)
			_ShowPage();
	}

private:
	void
	_ShowPage()
	{
		BMessage message(kMsgShowPage);
		message.AddString("page", fPage.String());
		fWindow->PostMessage(&message);
	}

	SettingsWindow* fWindow;
	BString fPage;
};


int
main()
{
	SettingsApp app;
	app.Run();
	return 0;
}
