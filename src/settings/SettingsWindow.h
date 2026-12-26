/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef SETTINGS_WINDOW_H
#define SETTINGS_WINDOW_H


#include <Box.h>
#include <Button.h>
#include <CardLayout.h>
#include <CheckBox.h>
#include <FilePanel.h>
#include <GroupLayout.h>
#include <ListView.h>
#include <Menu.h>
#include <MenuField.h>
#include <Message.h>
#include <Messenger.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <RadioButton.h>
#include <Slider.h>
#include <StringView.h>
#include <String.h>
#include <SupportDefs.h>
#include <TextControl.h>
#include <View.h>
#include <Window.h>

#include "FlagView.h"
#include "InstallProgress.h"
#include "NocturneLog.h"
#include "NocturneSettings.h"
#include "ProgressBar.h"
#include "SettingsDefs.h"
#include "ThemeRow.h"
#include "ThumbnailView.h"


struct InstallJob;


class SettingsWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "SettingsWindow")
	SettingsWindow();
	virtual void MessageReceived(BMessage* m);

private:
	BRadioButton* _Radio(const char* label, uint32 what, const char* value, bool on);
	BCheckBox* _Check(const char* label, uint32 what, bool on);
	BStringView* _Title(const char* title, const char* sub);
	void _SetPalette(const char* value);
	void _ApplyColors();
	void _SaveComponentPages();
	void _Reset(bool stock);
	// Takes Nocturne off the machine. The script restores stock Haiku, deletes the files and the
	// package, and quits this app, so it runs in a Terminal of its own: the person sees what it
	// does, and it does not depend on this app staying alive.
	void _Remove();
	void _Build();
	// The bar on top: the name of the app, the active profile, and a box that finds a page.
	BView* _Header();
	void _UpdateProfile();
	// Chooses the first page whose name or one of its words has the typed text in it.
	void _Search(const char* text);
	BView* _Page(BGroupLayout*& g);
	void _StartInstall(InstallJob* job);
	void _ShowInstallDetails();
	void _SendInstallState(bool reset, const char* line);
	// A row of settings: a name with a line under it at the left, the control at the right.
	BBox* _SettingRow(const char* title, const char* subtitle, BView* control);
	// A card with a bold heading; "layout" takes its rows.
	BBox* _Card(const char* title, BGroupLayout*& layout);
	BView* _AppearancePage();
	// The palette, accent, window style and font set back to the Nocturne defaults.
	void _AppearanceDefaults();
	// Applies what is chosen once more, for apps that were opened before the choice.
	void _ApplyAll();
	BView* _LayoutPage();
	// A picture for each desktop (workspace), from the Nocturne folder or any image.
	BView* _BackgroundsPage();
	// The pictures and names on the desktop cards, from the settings.
	void _RefreshBackgrounds();
	// Adds a picture to a desktop's menu, marked when it is the desktop's current one.
	bool _AddPicture(BPopUpMenu* menu, int32 desktop, const BPath& picture, const BPath& current,

		int32 at = -1);
	void _SetWallpaper(int32 desktop, const char* path);
	// A pop-up menu that saves its choice under a key of the weather settings.
	BMenuField* _WeatherChoice(const char* label, const char* key, const char* const* values,

		const char* const* labels, int32 count, const char* fallback);
	BView* _WeatherPage();
	// The saved place with its flag.
	void _ShowPlace();
	// What the weather is now and which scene it asks for.
	void _ShowWeatherStatus();
	// Asks the weather service in another thread, because it waits for the network.
	void _FetchWeather(bool force);
	BView* _LauncherPage();
	// What the launcher shows before anything is typed: its folders, as it reads them itself.
	BBox* _FoldersCard();
	// The kinds of result the launcher lists once something is typed.
	BBox* _SearchCard();
	BView* _SaverPage();
	BView* _AppsPage();
	BView* _OptionalAppsCard();
	// Shows which row is installed and keeps the buttons off while pkgman runs.
	void _UpdateInstallRows();
	// A panel of the Reset page: a rounded box with a layout inside.
	BBox* _Panel(BGroupLayout*& layout);
	// One side of the Reset page: an icon, a title, a line on what it does, the details and its
	// button.
	BView* _ResetCard(const entry_ref& iconRef, const char* title, const char* summary,

		const char* const* lines, int32 lineCount, const char* button, uint32 what, bool primary);
	BView* _ResetPage();

	Nocturne::Settings fAppearance, fLayout, fLauncher, fSaver;
	BListView* fPages;
	ThemeRow* fThemeRows[kThemeCount];
	BMenu* fAccentMenu;
	BMenu* fFontMenu;
	BMenu* fHeaderMenu;
	ThumbnailView* fWallpaperThumbs[kDesktops];
	BStringView* fWallpaperTitles[kDesktops];
	BStringView* fProfile;
	BTextControl* fSearch;
	BPopUpMenu* fWallpaperMenus[kDesktops];
	BFilePanel* fWallpaperPanel;
	int32 fWallpaperDesktop;
	BCardLayout* fCards;
	BCheckBox* fLookBox;
	BStringView* fFontNote;
	BCheckBox* fLauncherChecks[kLauncherKinds];
	BCheckBox* fLauncherFooter;
	BCheckBox* fLauncherFolders;
	BCheckBox* fDockHide;
	BCheckBox* fDockCover;
	BSlider* fDockTransparency;
	BSlider* fTopBarTransparency;
	BCheckBox* fSaverGroups[5];
	BCheckBox* fWeatherEnabled;
	BCheckBox* fWeatherBar;
	BCheckBox* fWeatherSaver;
	BStringView* fPlaceLabel;
	FlagView* fPlaceFlag;
	BStringView* fWeatherStatus;
	BStringView* fWeatherScene;
	BCheckBox* fFade;
	BCheckBox* fWidgets[8];
	BSlider* fInterval;
	BTextControl* fOwner;
	const char* fInstallPackages[kInstallRows];
	BStringView* fInstallStates[kInstallRows];
	BButton* fInstallButtons[kInstallRows];
	BStringView* fOptionalState;
	BButton* fOptionalButton;
	BStringView* fInstallStatus;
	ProgressBar* fInstallBar;
	bool fInstalling;
	BString fInstallingPackages;
		// the row being installed: its packages, or empty for the optional apps
	InstallProgress fProgress;
	BMessenger fDetailsWindow;
};


#endif	// SETTINGS_WINDOW_H
