/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "SettingsWindow.h"

#include <algorithm>
#include <string.h>
#include <vector>

#include <Alert.h>
#include <AutoLocker.h>
#include <Application.h>
#include <Box.h>
#include <CardLayout.h>
#include <CheckBox.h>
#include <FilePanel.h>
#include <Font.h>
#include <GroupLayout.h>
#include <GroupView.h>
#include <InterfaceDefs.h>
#include <LayoutBuilder.h>
#include <ListView.h>
#include <Looper.h>
#include <MenuItem.h>
#include <Message.h>
#include <Messenger.h>
#include <OS.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <RadioButton.h>
#include <Roster.h>
#include <Screen.h>
#include <ScrollView.h>
#include <SeparatorView.h>
#include <StringView.h>
#include <SupportDefs.h>
#include <TextControl.h>
#include <View.h>
#include <Window.h>

#include "IconView.h"
#include "InstallDetailsWindow.h"
#include "InstallJob.h"
#include "NocturneApps.h"
#include "NocturneFonts.h"
#include "NocturneLog.h"
#include "NocturnePalette.h"
#include "NocturnePaths.h"
#include "NocturneScreenFit.h"
#include "NocturneSettings.h"
#include "NocturneWeather.h"
#include "OptionalApps.h"
#include "OptionalAppsWindow.h"
#include "PageItem.h"
#include "PlacePicker.h"
#include "SaverTestWindow.h"
#include "SettingsActions.h"
#include "ToggleSwitch.h"

using namespace Nocturne;


static BRect
WindowFrame()
{
	BRect screen = BScreen().Frame();
	float width = std::min(940.0f, screen.Width() - 20);
	float height = std::min(640.0f, screen.Height() - 130);
	return BRect(screen.left + 10, screen.top + 30, screen.left + 10 + width - 1,
		screen.top + 30 + height - 1);
}


SettingsWindow::SettingsWindow()
	:
	BWindow(WindowFrame(), "Nocturne Settings", B_TITLED_WINDOW,
		B_AUTO_UPDATE_SIZE_LIMITS | B_QUIT_ON_WINDOW_CLOSE),
	fAppearance("appearance"),
	fLayout("layout"),
	fLauncher("launcher"),
	fSaver("screensaver"),
	fWallpaperPanel(NULL),
	fWallpaperDesktop(-1),
	fInstalling(false)
{
	fAppearance.Load();
	fLayout.Load();
	fLauncher.Load();
	fSaver.Load();
	_Build();

	Nocturne::FitWindowToScreen(this);
}


// Runs the job on a thread of its own; the window shows what it reports.
void
SettingsWindow::_StartInstall(InstallJob* job)
{
	thread_id thread = spawn_thread(InstallPackages, "install", B_NORMAL_PRIORITY, job);
	if (thread < 0) {
		delete job;
		fInstallStatus->SetText("Could not start the installation.");
		return;
	}
	fInstalling = true;
	fInstallingPackages = job->packages;
	fProgress.Start(job->packages.Length() > 0 ? job->packages.String() : "optional apps", false);
	_UpdateInstallRows();
	fInstallBar->SetTo(0);
	fInstallStatus->SetText("Starting...");
	_SendInstallState(true, NULL);
	resume_thread(thread);
}


// The Details window of the install: the same window as in the Depot, without a list of files.
void
SettingsWindow::_ShowInstallDetails()
{
	if (!fDetailsWindow.IsValid()) {
		InstallDetailsWindow* window = new InstallDetailsWindow(Frame(), false);
		fDetailsWindow = BMessenger(window);
		window->Show();
		BMessage everything(kMsgDetailsState);
		everything.AddBool("reset", true);
		InstallDetailsWindow::AddState(&everything, fProgress);
		for (size_t i = 0; i < fProgress.Lines().size(); i++)
			everything.AddString("line", fProgress.Lines()[i]);
		fDetailsWindow.SendMessage(&everything);
		return;
	}
	BLooper* looper = NULL;
	fDetailsWindow.Target(&looper);
	if (looper != NULL) {
		AutoLocker<BLooper> locker(looper);
		BWindow* window = dynamic_cast<BWindow*>(looper);
		if (locker.IsLocked() && window != NULL)
			window->Activate();
	}
}


// Tells the Details window, when it is open, how the install stands and the line pkgman printed.
void
SettingsWindow::_SendInstallState(bool reset, const char* line)
{
	if (!fDetailsWindow.IsValid())
		return;
	BMessage state(kMsgDetailsState);
	if (reset)
		state.AddBool("reset", true);
	InstallDetailsWindow::AddState(&state, fProgress);
	if (line != NULL)
		state.AddString("line", line);
	fDetailsWindow.SendMessage(&state);
}


void
SettingsWindow::MessageReceived(BMessage* m)
{
	switch (m->what) {
	case kMsgPage: {
		int32 i = fPages->CurrentSelection();
		if (i >= 0)
			fCards->SetVisibleItem(i);
		break;
	}
	case kMsgSearch:
		_Search(fSearch->Text());
		break;
	case kMsgAppearanceDefaults:
		_AppearanceDefaults();
		break;
	case kMsgApplyAll:
		_ApplyAll();
		break;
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
	case kMsgWallpaperPick: {
		int32 desktop;
		const char* path;
		if (m->FindInt32("desktop", &desktop) == B_OK && m->FindString("path", &path) == B_OK)
			_SetWallpaper(desktop, path);
		break;
	}
	case kMsgWallpaperOther: {
		if (m->FindInt32("desktop", &fWallpaperDesktop) != B_OK)
			break;
		if (fWallpaperPanel == NULL) {
			fWallpaperPanel = new BFilePanel(B_OPEN_PANEL, new BMessenger(this), NULL,
				B_FILE_NODE, false, new BMessage(kMsgWallpaperFile));
		}
		fWallpaperPanel->Show();
		break;
	}
	case kMsgWallpaperFile: {
		entry_ref ref;
		if (m->FindRef("refs", &ref) != B_OK || fWallpaperDesktop < 0
			|| fWallpaperDesktop >= kDesktops)
			break;
		BPath picture(&ref);
		BPopUpMenu* menu = fWallpaperMenus[fWallpaperDesktop];
		// the new item goes before the separator and "Other image"
		_AddPicture(menu, fWallpaperDesktop, picture, picture, menu->CountItems() - 2);
		_SetWallpaper(fWallpaperDesktop, picture.Path());
		break;
	}
	case kMsgWallpaperDefault: {
		Settings wallpaper("wallpaper");
		wallpaper.Load();
		for (int32 i = 0; i < kDesktops; i++) {
			BString key("desktop");
			key << i + 1;
			wallpaper.Set(key.String(), "");
		}
		wallpaper.Save();
		ApplyNocturneWallpaper(true);
		_RefreshBackgrounds();
		BPath choices[kDesktops];
		WallpaperChoices(choices);
		for (int32 i = 0; i < kDesktops; i++) {
			for (int32 j = 0; j < fWallpaperMenus[i]->CountItems(); j++) {
				BMenuItem* item = fWallpaperMenus[i]->ItemAt(j);
				BMessage* message = item->Message();
				const char* path;
				if (message != NULL && message->FindString("path", &path) == B_OK
					&& strcmp(path, choices[i].Path()) == 0)
					item->SetMarked(true);
			}
		}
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
	case kMsgWindowHeader: {
		const char* v;
		if (m->FindString("value", &v) == B_OK) {
			fAppearance.Set("header", v);
			fAppearance.Save();
			// a new decorator reads the choice, and every window gets one
			ApplyNocturneLook(fAppearance.Get("look", "nocturne") == "nocturne");
		}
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
	case kMsgTopBarTransparency: {
		Settings topBar("topbar");
		topBar.Load();
		topBar.SetInt("transparency", fTopBarTransparency->Value());
		topBar.Save();
		break;
	}
	case kMsgDockTransparency: {
		Settings dock("dock");
		dock.Load();
		dock.SetInt("transparency", fDockTransparency->Value());
		dock.Save();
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
		else if (m->what == kMsgDockHide) {
			dock.SetBool("autohide", fDockHide->Value() == B_CONTROL_ON);
			dock.SetBool("coverhide", fDockCover->Value() == B_CONTROL_ON);
		}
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
		// the place picker, or the place saved by an earlier version
		Settings weather("weather");
		weather.Load();
		PlacePicker* picker = new PlacePicker(BMessenger(this),
			weather.Get("city", "").String(), weather.Get("state", "").String(),
			weather.Get("country_code", weather.Get("country", "").String()).String());
		picker->Show();
		break;
	}
	case kMsgPlaceChosen: {
		Settings weather("weather");
		weather.Load();
		weather.Set("city", m->GetString("city", ""));
		weather.Set("state", m->GetString("state", ""));
		weather.Set("country", m->GetString("country", ""));
		weather.Set("country_code", m->GetString("country_code", ""));
		weather.SetBool("enabled", true);
		weather.Save();
		fWeatherEnabled->SetValue(B_CONTROL_ON);
		_ShowPlace();
		fWeatherStatus->SetText("Asking the weather service" B_UTF8_ELLIPSIS);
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
	case kMsgSaverTest: {
		_SaveComponentPages();
		SaverTestWindow* window = SaverTestWindow::Create();
		if (window == NULL) {
			BAlert* alert = new BAlert("Screen saver",
				"The Nocturne screen saver is not installed.", "OK");
			alert->Go(NULL);
			break;
		}
		window->Show();
		break;
	}
	case kMsgLauncher:
		_SaveComponentPages();
		break;
	case kMsgSaver:
	case kMsgSaverInterval:
	case kMsgOwner:
		_SaveComponentPages();
		// the saver only shows when Haiku's own screen saver is on
		if (EnableHaikuScreenSaver("Nocturne"))
			Nocturne::Log::Info("the screen saver was off: turned on in Haiku's preferences");
		break;
	case kMsgInstall: {
		const char* packages;
		if (fInstalling) {
			_ShowInstallDetails();
			break;
		}
		if (m->FindString("packages", &packages) != B_OK)
			break;
		InstallJob* job = new InstallJob;
		job->target = BMessenger(this);
		job->packages = packages;
		_StartInstall(job);
		break;
	}
	case kMsgOptionalChoose:
		if (fInstalling)
			_ShowInstallDetails();
		else
			(new OptionalAppsWindow(BMessenger(this)))->Show();
		break;
	case kMsgInstallOptional: {
		std::vector<BString> keys;
		const char* key;
		for (int32 i = 0; m->FindString("app", i, &key) == B_OK; i++)
			keys.push_back(key);
		BString command = OptionalAppsCommand(keys);
		if (fInstalling || command.Length() == 0)
			break;
		InstallJob* job = new InstallJob;
		job->target = BMessenger(this);
		job->command = command;
		_StartInstall(job);
		break;
	}
	case kMsgInstallProgress: {
		const char* text;
		if (m->FindString("text", &text) == B_OK) {
			fInstallStatus->SetText(text);
			fProgress.Feed(text);
			_SendInstallState(false, text);
		}
		float percent;
		if (m->FindFloat("percent", &percent) == B_OK)
			fInstallBar->SetTo(percent);
		break;
	}
	case kMsgInstallDone: {
		int32 status = m->GetInt32("status", -1);
		fInstalling = false;
		fProgress.Finish(status == 0);
		_SendInstallState(false, NULL);
		_UpdateInstallRows();
		if (status == 0) {
			fInstallBar->SetTo(100);
			fInstallStatus->SetText("Done.");
		} else {
			BString text("Failed");
			const char* last = m->GetString("text", "");
			if (last[0] != '\0')
				text << ": " << last;
			fInstallStatus->SetText(text.String());
		}
		break;
	}
	case kMsgResetDefaults:
		_Reset(false);
		break;
	case kMsgResetStock:
		_Reset(true);
		break;
	case kMsgRemove:
		_Remove();
		break;
	default:
		BWindow::MessageReceived(m);
	}
}


BRadioButton*
SettingsWindow::_Radio(const char* label, uint32 what, const char* value, bool on)
{
	BMessage* m = new BMessage(what);
	m->AddString("value", value);
	BRadioButton* r = new BRadioButton(label, m);
	r->SetValue(on ? B_CONTROL_ON : B_CONTROL_OFF);
	return r;
}


BCheckBox*
SettingsWindow::_Check(const char* label, uint32 what, bool on)
{
	BCheckBox* c = new ToggleSwitch(label, new BMessage(what));
	c->SetValue(on ? B_CONTROL_ON : B_CONTROL_OFF);
	return c;
}


BStringView*
SettingsWindow::_Title(const char* title, const char* sub)
{
	BStringView* t = new BStringView(NULL, title);
	BFont f(be_bold_font);
	f.SetSize(f.Size() * 1.6f);
	t->SetFont(&f);
	(void)sub;
	return t;
}


void
SettingsWindow::_SetPalette(const char* value)
{
	fAppearance.Set("palette", value);
	fAppearance.Save();
	_UpdateProfile();
	if (strcmp(value, "stock") == 0) {
		Nocturne::ApplyStockColors();
		ApplyNocturneLook(false);
		fLookBox->SetValue(B_CONTROL_OFF);
	} else
		_ApplyColors();
}


void
SettingsWindow::_ApplyColors()
{
	BString palette = fAppearance.Get("palette", "dark");
	if (palette == "stock")
		return;
	ApplyPalette(KindFromName(palette.String()),
		AccentIndexFor(fAppearance.Get("accent", "Amber").String()));
}


void
SettingsWindow::_SaveComponentPages()
{
	static const char* kLauncherGroups[] = {"apps", "mail", "people", "files", "handbook",
		"actions"};
	for (int32 i = 0; i < kLauncherKinds; i++)
		fLauncher.SetBool(kLauncherGroups[i], fLauncherChecks[i]->Value() == B_CONTROL_ON);
	fLauncher.SetBool("footer", fLauncherFooter->Value() == B_CONTROL_ON);
	fLauncher.SetBool("folders", fLauncherFolders->Value() == B_CONTROL_ON);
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
SettingsWindow::_Reset(bool stock)
{
	if (stock) {
		Nocturne::ApplyStockColors();
		ApplyNocturneLook(false);
		Nocturne::ApplyFontSet(3, 12);
		ApplyNocturneWallpaper(false);
		ApplyNocturneLayout(false);
		QuitApp(kLauncherSignature);
		RunNocturneTool("nocturne_icons", "--restore");
		RunNocturneTool("nocturne_sysicons", "--restore");
		fAppearance.Set("palette", "stock");
		fAppearance.Set("look", "stock");
		fAppearance.Set("fontset", "3");
		fLayout.Set("mode", "deskbar");
	} else {
		fAppearance.Set("palette", "dark");
		fAppearance.Set("accent", "Amber");
		fAppearance.Set("look", "nocturne");
		fAppearance.Set("fontset", "0");
		fLayout.Set("mode", "dock");
		_ApplyColors();
		ApplyNocturneLook(true);
		Nocturne::ApplyFontSet(0, 12);
		ApplyNocturneWallpaper(true);
		ApplyNocturneLayout(true);
		StartLauncher();
		RunNocturneTool("nocturne_icons");
		RunNocturneTool("nocturne_sysicons");
	}
	fAppearance.Save();
	fLayout.Save();
	_UpdateProfile();
	BAlert* a = new BAlert("Reset",
		stock ? "Haiku is back to its stock look. Apps that are already open "
				"change when you reopen them."
			  : "Nocturne defaults are back: dark palette, amber accent, Inter "
				"fonts and the dock. Reopen apps to see the controls.",
		"OK");
	a->Go(NULL);
}


void
SettingsWindow::_Remove()
{
	BAlert* alert = new BAlert("Remove",
		"Remove Nocturne completely?\n\nHaiku goes back to its stock look, and everything "
		"Nocturne installed is deleted, including its settings and the package. Nocturne "
		"Settings closes.",
		"Cancel", "Remove Nocturne", NULL, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
	alert->SetShortcut(0, B_ESCAPE);
	if (alert->Go() != 1)
		return;
	BPath script;
	FindNocturneFile("bin/nocturne_uninstall", script);
	BString command("Terminal -t 'Remove Nocturne' sh -c \"'");
	command << script.Path() << "'; echo; echo 'Press Return to close this window.'; "
		"read answer\" >/dev/null 2>&1 &";
	if (system(command.String()) != 0)
		RunNocturneTool("nocturne_uninstall", ">/dev/null 2>&1 &");
}


void
SettingsWindow::_Build()
{
	fPages = new BListView();
	for (int32 i = 0; i < kPageCount; i++)
		fPages->AddItem(new PageItem(kPageNames[i], i));
	fPages->SetSelectionMessage(new BMessage(kMsgPage));
	fPages->Select(0);
	BScrollView* pages = new BScrollView("pages", fPages, 0, false, false, B_NO_BORDER);
	pages->SetExplicitMinSize(BSize(210, B_SIZE_UNSET));
	pages->SetExplicitMaxSize(BSize(210, B_SIZE_UNLIMITED));

	BView* cards = new BView("cards", 0);
	fCards = new BCardLayout();
	cards->SetLayout(fCards);
	fCards->AddView(_AppearancePage());
	fCards->AddView(_LayoutPage());
	fCards->AddView(_BackgroundsPage());
	fCards->AddView(_WeatherPage());
	fCards->AddView(_LauncherPage());
	fCards->AddView(_SaverPage());
	fCards->AddView(_AppsPage());
	fCards->AddView(_ResetPage());

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.SetInsets(0)
		.Add(_Header())
		.Add(new BSeparatorView(B_HORIZONTAL))
		.AddGroup(B_HORIZONTAL, 0, 1.0f)
			.Add(pages)
			.Add(new BSeparatorView(B_VERTICAL))
			.Add(cards, 3.0f)
			.End()
		.End();
	_UpdateProfile();
}


BView*
SettingsWindow::_Header()
{
	BGroupView* header = new BGroupView(B_HORIZONTAL, 12);
	header->GroupLayout()->SetInsets(16, 10, 16, 10);

	app_info info;
	be_app->GetAppInfo(&info);
	header->AddChild(new IconView(info.ref, 32));

	BStringView* title = new BStringView(NULL, "Nocturne Desktop");
	BFont bold(be_bold_font);
	bold.SetSize(bold.Size() * 1.1f);
	title->SetFont(&bold);
	BStringView* subtitle = new BStringView(NULL, "System Preferences");
	BFont small(be_plain_font);
	small.SetSize(small.Size() * 0.9f);
	subtitle->SetFont(&small);
	BGroupView* names = new BGroupView(B_VERTICAL, 0);
	names->GroupLayout()->SetInsets(0);
	names->AddChild(title);
	names->AddChild(subtitle);
	header->AddChild(names);
	header->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());

	fProfile = new BStringView(NULL, "");
	header->AddChild(fProfile);
	header->AddChild(new BSeparatorView(B_VERTICAL));
	// every change is written as soon as it is made
	header->AddChild(new BStringView(NULL, "Settings Saved"));
	header->AddChild(new BSeparatorView(B_VERTICAL));

	fSearch = new BTextControl("search", "Search:", "", NULL);
	fSearch->SetModificationMessage(new BMessage(kMsgSearch));
	fSearch->SetExplicitMaxSize(BSize(240, B_SIZE_UNSET));
	header->AddChild(fSearch);
	return header;
}


void
SettingsWindow::_UpdateProfile()
{
	BString palette = fAppearance.Get("palette", "dark");
	BString text("Active Profile: ");
	if (palette == "stock")
		text << "Haiku";
	else if (palette == "sepia")
		text << "Nocturne Sepia";
	else if (palette == "dracula")
		text << "Nocturne Dracula";
	else
		text << "Nocturne Dark";
	fProfile->SetText(text.String());
	for (int32 i = 0; i < kThemeCount; i++)
		fThemeRows[i]->SetSelected(fThemeRows[i]->Value() == palette);
}


void
SettingsWindow::_Search(const char* text)
{
	BString wanted(text);
	wanted.Trim();
	if (wanted.Length() == 0)
		return;
	for (int32 i = 0; i < kPageCount; i++) {
		BString words(kPageNames[i]);
		words << " " << kPageWords[i];
		if (words.IFindFirst(wanted) >= 0) {
			fPages->Select(i);
			return;
		}
	}
}


BView*
SettingsWindow::_Page(BGroupLayout*& g)
{
	BView* v = new BView("page", 0);
	g = new BGroupLayout(B_VERTICAL, B_USE_DEFAULT_SPACING);
	v->SetLayout(g);
	g->SetInsets(B_USE_BIG_INSETS);
	return v;
}


BBox*
SettingsWindow::_SettingRow(const char* title, const char* subtitle, BView* control)
{
	BBox* box = new BBox("row");
	BGroupLayout* layout = new BGroupLayout(B_HORIZONTAL, B_USE_DEFAULT_SPACING);
	layout->SetInsets(14, 10, 14, 10);
	box->SetLayout(layout);

	BGroupLayout* names = new BGroupLayout(B_VERTICAL, 0);
	BView* namesView = new BView("names", 0);
	namesView->SetLayout(names);
	names->SetInsets(0);
	BStringView* name = new BStringView(NULL, title);
	BFont bold(be_bold_font);
	name->SetFont(&bold);
	names->AddView(name);
	if (subtitle != NULL) {
		BStringView* line = new BStringView(NULL, subtitle);
		BFont small(be_plain_font);
		small.SetSize(small.Size() * 0.9f);
		line->SetFont(&small);
		line->SetHighUIColor(B_PANEL_TEXT_COLOR, B_DARKEN_1_TINT);
		names->AddView(line);
	}
	layout->AddView(namesView);
	layout->AddItem(BSpaceLayoutItem::CreateGlue());
	layout->AddView(control);
	return box;
}


BBox*
SettingsWindow::_Card(const char* title, BGroupLayout*& layout)
{
	BBox* box = _Panel(layout);
	layout->SetInsets(14, 10, 14, 12);
	layout->SetSpacing(6);
	BStringView* name = new BStringView(NULL, title);
	BFont bold(be_bold_font);
	name->SetFont(&bold);
	name->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_UNSET));
	layout->AddView(name);
	return box;
}


BBox*
SettingsWindow::_Panel(BGroupLayout*& layout)
{
	BBox* box = new BBox("panel");
	layout = new BGroupLayout(B_VERTICAL, B_USE_DEFAULT_SPACING);
	layout->SetInsets(B_USE_BIG_INSETS);
	box->SetLayout(layout);
	return box;
}
