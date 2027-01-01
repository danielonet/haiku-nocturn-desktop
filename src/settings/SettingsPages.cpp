/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "SettingsWindow.h"

#include <Application.h>
#include <Box.h>
#include <Button.h>
#include <FindDirectory.h>
#include <Font.h>
#include <GroupLayout.h>
#include <GroupView.h>
#include <InterfaceDefs.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <Message.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <Slider.h>
#include <SpaceLayoutItem.h>
#include <StringView.h>
#include <SupportDefs.h>
#include <TextControl.h>
#include <View.h>

#include "IconView.h"
#include "NocturneApps.h"
#include "NocturneFonts.h"
#include "NocturneLog.h"
#include "NocturnePalette.h"
#include "NocturnePaths.h"
#include "NocturneSettings.h"
#include "NocturneSystem.h"
#include "NocturneWeather.h"
#include "OptionalApps.h"
#include "PlacePicker.h"
#include "SettingsActions.h"

using namespace Nocturne;


BView*
SettingsWindow::_AppearancePage()
{
	BGroupLayout* g;
	BView* v = _Page(g);
	g->AddView(_Title("Appearance", NULL));
	g->AddView(new BStringView(
		NULL, "How windows and controls look, the palette, the accent color and fonts."));

	BGroupLayout* themes;
	BBox* themesBox = _Panel(themes);
	themes->SetInsets(14, 10, 14, 12);
	themes->SetSpacing(6);
	BStringView* themesTitle = new BStringView(NULL, "Themes");
	BFont bold(be_bold_font);
	themesTitle->SetFont(&bold);
	themes->AddView(themesTitle);
	fThemeRows[0] = new ThemeRow("dark", "Nocturne Dark: night colors, light text",
		"Deep charcoal interfaces with warm amber highlights.", make_color(28, 31, 38),
		make_color(60, 66, 80), make_color(233, 179, 60));
	fThemeRows[1] = new ThemeRow("sepia", "Nocturne Sepia: warm paper, brown ink",
		"Cream paper tones with dark brown text.", make_color(238, 226, 200),
		make_color(205, 184, 148), make_color(130, 84, 40));
	fThemeRows[2] = new ThemeRow("dracula",
		"Nocturne Dracula: a lighter night, purple and pink",
		"A softer dark with purple and pink accents.", make_color(40, 42, 54),
		make_color(68, 71, 90), make_color(189, 147, 249));
	BString system = RunningSystemName();
	BString stockTitle;
	stockTitle << system << ": the stock look";
	BString stockSubtitle;
	stockSubtitle << system << "'s own colors, windows and fonts.";
	fThemeRows[3] = new ThemeRow("stock", stockTitle.String(), stockSubtitle.String(),
		make_color(216, 216, 216), make_color(170, 170, 170), make_color(51, 102, 152));
	for (int32 i = 0; i < kThemeCount; i++)
		themes->AddView(fThemeRows[i]);
	g->AddView(themesBox);

	fAccentMenu = new BPopUpMenu("accent");
	int32 cur = AccentIndexFor(fAppearance.Get("accent", "Amber").String());
	for (int32 i = 0; i < 7; i++) {
		BMessage* m = new BMessage(kMsgAccent);
		m->AddInt32("index", i);
		BMenuItem* item = new BMenuItem(kAccentNames[i], m);
		item->SetMarked(i == cur);
		fAccentMenu->AddItem(item);
	}
	g->AddView(_SettingRow("Accent color", NULL, new BMenuField("accent", NULL, fAccentMenu)));

	fLookBox = _Check("", kMsgNocturneLook, fAppearance.Get("look", "nocturne") == "nocturne");
	g->AddView(_SettingRow("Window Style & Controls",
		"Use Nocturne window tabs and flat controls (reopen apps to see the controls)",
		fLookBox));

	fHeaderMenu = new BPopUpMenu("header");
	BString header = fAppearance.Get("header", "tab");
	static const char* const kHeaderValues[] = {"tab", "bar"};
	static const char* const kHeaderLabels[] = {"Tab", "Bar across the window"};
	for (int32 i = 0; i < 2; i++) {
		BMessage* m = new BMessage(kMsgWindowHeader);
		m->AddString("value", kHeaderValues[i]);
		BMenuItem* item = new BMenuItem(kHeaderLabels[i], m);
		item->SetMarked(header == kHeaderValues[i]);
		fHeaderMenu->AddItem(item);
	}
	g->AddView(_SettingRow("Window header",
		"A tab with the buttons beside it, or a bar across the window that holds them",
		new BMenuField("header", NULL, fHeaderMenu)));

	fFontMenu = new BPopUpMenu("fonts");
	int32 fcur = fAppearance.GetInt("fontset", 0);
	for (int32 i = 0; i < Nocturne::kFontSetCount; i++) {
		BMessage* m = new BMessage(kMsgFontSet);
		m->AddInt32("index", i);
		BString label(Nocturne::kFontSets[i].name);
		if (!Nocturne::FontSetAvailable(Nocturne::kFontSets[i]))
			label << " (not installed)";
		BMenuItem* item = new BMenuItem(label.String(), m);
		item->SetMarked(i == fcur);
		fFontMenu->AddItem(item);
	}
	fFontNote = new BStringView(NULL, "");
	g->AddView(_SettingRow("Font set", NULL, new BMenuField("fonts", NULL, fFontMenu)));
	g->AddView(fFontNote);
	g->AddItem(BSpaceLayoutItem::CreateGlue());

	// the buttons stay on the left, as on every Nocturne page
	BGroupView* footer = new BGroupView(B_HORIZONTAL, 8);
	footer->GroupLayout()->SetInsets(0);
	BButton* apply = new BButton("Apply to All", new BMessage(kMsgApplyAll));
	apply->MakeDefault(true);
	footer->AddChild(apply);
	footer->AddChild(new BButton("Defaults", new BMessage(kMsgAppearanceDefaults)));
	footer->AddChild(new BStringView(NULL, "Changes apply immediately to Nocturne apps."));
	footer->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	g->AddView(footer);
	return v;
}


void
SettingsWindow::_AppearanceDefaults()
{
	fAppearance.Set("palette", "dark");
	fAppearance.Set("accent", "Amber");
	fAppearance.Set("look", "nocturne");
	fAppearance.Set("header", "tab");
	fAppearance.Set("fontset", "0");
	fAppearance.Save();
	_ApplyColors();
	ApplyNocturneLook(true);
	Nocturne::ApplyFontSet(0, 12);
	fLookBox->SetValue(B_CONTROL_ON);
	fHeaderMenu->ItemAt(0)->SetMarked(true);
	fAccentMenu->ItemAt(AccentIndexFor("Amber"))->SetMarked(true);
	fFontMenu->ItemAt(0)->SetMarked(true);
	_UpdateProfile();
	fFontNote->SetText("Back to the Nocturne defaults.");
}


void
SettingsWindow::_ApplyAll()
{
	_ApplyColors();
	ApplyNocturneLook(fAppearance.Get("look", "nocturne") == "nocturne");
	int32 fontSet = fAppearance.GetInt("fontset", 0);
	float size = static_cast<float>(fAppearance.GetInt("fontsize", 12));
	if (Nocturne::ApplyFontSet(fontSet, size))
		fFontNote->SetText("Applied. Running apps pick up the choices when reopened.");
}


BView*
SettingsWindow::_LayoutPage()
{
	BGroupLayout* g;
	BView* v = _Page(g);
	g->AddView(_Title("Layout", NULL));
	g->AddView(
		new BStringView(NULL, "Where the app list, the clock and the status icons live."));

	BGroupLayout* desktop;
	BBox* desktopCard = _Card("Desktop", desktop);
	BString mode = fLayout.Get("mode", "dock");
	desktop->AddView(
		_Radio("Top bar and dock, with a start button", kMsgLayout, "dock", mode == "dock"));
	BString deskbar;
	deskbar << "Deskbar: " << RunningSystemName() << "'s own, in the top-right corner";
	desktop->AddView(_Radio(deskbar.String(), kMsgLayout, "deskbar", mode == "deskbar"));
	desktop->AddView(new BStringView(
		NULL, "Switching starts or quits the Nocturne dock and the Deskbar right away."));
	g->AddView(desktopCard);

	BGroupLayout* dockLayout;
	BBox* dockCard = _Card("Dock", dockLayout);
	Settings dock("dock");
	dock.Load();
	BString size = dock.Get("size", "small");
	// "tiny" is what small used to be called
	if (size == "tiny")
		size = "small";
	BPopUpMenu* sizes = new BPopUpMenu("sizes");
	static const char* const kSizeNames[] = {"mini", "small", "medium", "large"};
	static const char* const kSizeLabels[] = {"Mini", "Small", "Medium", "Large"};
	for (int32 i = 0; i < 4; i++) {
		BMessage* m = new BMessage(kMsgDockSize);
		m->AddString("value", kSizeNames[i]);
		BMenuItem* item = new BMenuItem(kSizeLabels[i], m);
		item->SetMarked(size == kSizeNames[i]);
		sizes->AddItem(item);
	}
	dockLayout->AddView(new BMenuField("Dock size:", sizes));
	fDockHide = _Check("Hide the dock until the mouse reaches the bottom edge", kMsgDockHide,
		dock.GetBool("autohide", false));
	dockLayout->AddView(fDockHide);
	fDockCover = _Check("Hide the dock while a window covers it", kMsgDockHide,
		dock.GetBool("coverhide", true));
	dockLayout->AddView(fDockCover);
	dockLayout->AddView(new BStringView(NULL, "Right-click the dock for the same options."));
	g->AddView(dockCard);

	BGroupLayout* transparency;
	BBox* transparencyCard = _Card("Transparency", transparency);
	Settings topBar("topbar");
	topBar.Load();
	fTopBarTransparency = new BSlider("topbartransparency", "Top bar transparency",
		new BMessage(kMsgTopBarTransparency), 0, 100, B_HORIZONTAL);
	fTopBarTransparency->SetValue(topBar.GetInt("transparency", 100));
	fTopBarTransparency->SetHashMarks(B_HASH_MARKS_BOTTOM);
	fTopBarTransparency->SetHashMarkCount(5);
	fTopBarTransparency->SetLimitLabels("Solid", "Clear");
	fTopBarTransparency->SetTarget(this);
	transparency->AddView(fTopBarTransparency);
	fDockTransparency = new BSlider("transparency", "Dock transparency",
		new BMessage(kMsgDockTransparency), 0, 80, B_HORIZONTAL);
	fDockTransparency->SetValue(dock.GetInt("transparency", 60));
	fDockTransparency->SetHashMarks(B_HASH_MARKS_BOTTOM);
	fDockTransparency->SetHashMarkCount(5);
	fDockTransparency->SetLimitLabels("Solid", "80%");
	fDockTransparency->SetTarget(this);
	transparency->AddView(fDockTransparency);
	g->AddView(transparencyCard);
	g->AddItem(BSpaceLayoutItem::CreateGlue());
	return v;
}


BView*
SettingsWindow::_LauncherPage()
{
	BGroupLayout* g;
	BView* v = _Page(g);
	g->AddView(_Title("Launcher", NULL));
	g->AddView(
		new BStringView(NULL, "Shortcut: Alt + Space (set in the Shortcuts preferences)."));

	BView* cards = new BView("cards", 0);
	BGroupLayout* cardsLayout = new BGroupLayout(B_HORIZONTAL, B_USE_DEFAULT_SPACING);
	cardsLayout->SetInsets(0);
	cards->SetLayout(cardsLayout);
	cardsLayout->AddView(_FoldersCard());
	cardsLayout->AddView(_SearchCard());
	g->AddView(cards);
	g->AddItem(BSpaceLayoutItem::CreateGlue());
	return v;
}


BBox*
SettingsWindow::_FoldersCard()
{
	BGroupLayout* layout;
	BBox* card = _Card("Folders, when the box is empty", layout);
	fLauncherFolders = _Check(
		"Show the applications in folders", kMsgLauncher, fLauncher.GetBool("folders", true));
	layout->AddView(fLauncherFolders);

	Nocturne::AppCatalog catalog(false);
	catalog.Scan();
	for (int32 group = 0; group < catalog.CountGroups(); group++) {
		int32 count = 0;
		for (int32 i = 0; i < catalog.CountApps(); i++) {
			if (catalog.AppAt(i)->group == group)
				count++;
		}
		BString text(catalog.GroupName(group));
		text << " (" << count << ")";
		layout->AddView(new BStringView(NULL, text.String()));
	}
	layout->AddView(
		new BStringView(NULL, "Rename and arrange the folders in the launcher."));
	layout->AddItem(BSpaceLayoutItem::CreateGlue());
	return card;
}


BBox*
SettingsWindow::_SearchCard()
{
	BGroupLayout* layout;
	BBox* card = _Card("Search results, when you type", layout);
	// each kind with the icon of the app it stands for
	static const struct {
		const char* label;
		const char* key;
		const char* signature;
		const char* path;
	} kKinds[kLauncherKinds] = {{"Applications", "apps", NULL, "/boot/system/apps"},
		{"Mail", "mail", "application/x-vnd.Haiku-Mail", NULL},
		{"People", "people", NULL, "/boot/system/apps/People"},
		{"Files", "files", "application/x-vnd.Nocturne-Files", NULL},
		{"Haiku Handbook", "handbook", NULL, "/boot/system/documentation/userguide"},
		{"Actions", "actions", "application/x-vnd.Nocturne-Launcher", NULL}};
	for (int32 i = 0; i < kLauncherKinds; i++) {
		entry_ref ref;
		bool found = kKinds[i].path != NULL
			? get_ref_for_path(kKinds[i].path, &ref) == B_OK
			: be_roster->FindApp(kKinds[i].signature, &ref) == B_OK;

		fLauncherChecks[i] = _Check(kKinds[i].label, kMsgLauncher,
			fLauncher.GetBool(kKinds[i].key, true));
		BView* row = new BView("row", 0);
		BGroupLayout* rowLayout = new BGroupLayout(B_HORIZONTAL, B_USE_DEFAULT_SPACING);
		rowLayout->SetInsets(0);
		row->SetLayout(rowLayout);
		if (found)
			rowLayout->AddView(new IconView(ref));
		else
			rowLayout->AddItem(BSpaceLayoutItem::CreateHorizontalStrut(24));
		rowLayout->AddView(fLauncherChecks[i]);
		rowLayout->AddItem(BSpaceLayoutItem::CreateGlue());
		layout->AddView(row);
	}
	fLauncherFooter = _Check(
		"Show the BFS query in the footer", kMsgLauncher, fLauncher.GetBool("footer", true));
	layout->AddView(fLauncherFooter);
	layout->AddItem(BSpaceLayoutItem::CreateGlue());
	return card;
}


BView*
SettingsWindow::_SaverPage()
{
	BGroupLayout* g;
	BView* v = _Page(g);
	g->AddView(_Title("Screen saver", NULL));
	g->AddView(new BStringView(NULL, "Images, timing and the widgets around the clock."));
	BView* columns = new BView("columns", 0);
	BGroupLayout* columnsLayout = new BGroupLayout(B_HORIZONTAL, B_USE_BIG_SPACING);
	columnsLayout->SetInsets(0);
	columns->SetLayout(columnsLayout);
	BGroupLayout* leftLayout;
	BBox* left = _Card("Photos, when the weather does not choose", leftLayout);
	BGroupLayout* rightLayout;
	BBox* right = _Card("Around the clock", rightLayout);
	columnsLayout->AddView(left);
	columnsLayout->AddView(right);
	g->AddView(columns);

	static const char* glabels[] = {"Night sky", "Lighthouses", "Winter forest", "Rain", "Forest"};
	static const char* gkeys[] = {"night_sky", "lighthouses", "winter_forest", "rain", "forest"};
	for (int32 i = 0; i < 5; i++) {
		fSaverGroups[i] = _Check(glabels[i], kMsgSaver, fSaver.GetBool(gkeys[i], i == 0));
		leftLayout->AddView(fSaverGroups[i]);
	}
	leftLayout->AddItem(BSpaceLayoutItem::CreateGlue());
	BGroupLayout* timing;
	BBox* timingCard = _Card("Timing and message", timing);
	fInterval = new BSlider(
		"interval", "Seconds per image", new BMessage(kMsgSaverInterval), 5, 120, B_HORIZONTAL);
	fInterval->SetValue(fSaver.GetInt("seconds", 30));
	fInterval->SetHashMarks(B_HASH_MARKS_BOTTOM);
	fInterval->SetHashMarkCount(5);
	fInterval->SetLimitLabels("5", "120");
	fInterval->SetTarget(this);
	timing->AddView(fInterval);
	fFade = _Check("Crossfade between images", kMsgSaver, fSaver.GetBool("fade", true));
	timing->AddView(fFade);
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
	timing->AddView(fOwner);
	g->AddView(timingCard);
	BButton* test = new BButton("Test screen saver", new BMessage(kMsgSaverTest));
	test->SetTarget(this);
	test->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_UNSET));
	g->AddView(test);
	g->AddItem(BSpaceLayoutItem::CreateGlue());
	return v;
}


BView*
SettingsWindow::_AppsPage()
{
	BGroupLayout* g;
	BView* v = _Page(g);
	g->AddView(_Title("Apps", NULL));
	g->AddView(
		new BStringView(NULL, "Install the Nocturne fonts, starter apps and optional apps."));

	static const struct {
		const char* name;
		const char* note;
		const char* packages;
	} rows[kInstallRows] = {
		{"Inter and JetBrains Mono", "The Nocturne fonts", "inter jetbrains_mono"},
		{"IBM Plex", "Another font family", "ibm_plex"},
		{"DejaVu", "A font family with wide language coverage", "dejavu"},
		{"Nocturne starter apps", "Mail, media and other everyday apps", "nocturne_desktop"},
		{"LibreOffice", "The office suite", "nocturne_desktop_extras"},
	};

	for (int32 i = 0; i < kInstallRows; i++) {
		fInstallPackages[i] = rows[i].packages;
		BStringView* name = new BStringView(NULL, rows[i].name);
		BFont bold(be_bold_font);
		name->SetFont(&bold);
		BStringView* note = new BStringView(NULL, rows[i].note);
		note->SetHighUIColor(B_PANEL_TEXT_COLOR, B_DARKEN_1_TINT);
		fInstallStates[i] = new BStringView(NULL, "");
		float stateWidth = be_plain_font->StringWidth("Not installed") + 24;
		fInstallStates[i]->SetExplicitMinSize(BSize(stateWidth, B_SIZE_UNSET));
		fInstallStates[i]->SetExplicitMaxSize(BSize(stateWidth, B_SIZE_UNSET));

		BMessage* message = new BMessage(kMsgInstall);
		message->AddString("packages", rows[i].packages);
		fInstallButtons[i] = new BButton("Install", message);
		float buttonWidth = be_plain_font->StringWidth(kInstallingLabel) + 40;
		fInstallButtons[i]->SetExplicitMinSize(BSize(buttonWidth, B_SIZE_UNSET));
		fInstallButtons[i]->SetExplicitMaxSize(BSize(buttonWidth, B_SIZE_UNSET));

		BGroupView* row = new BGroupView(B_HORIZONTAL, B_USE_DEFAULT_SPACING);
		row->GroupLayout()->SetInsets(14, 8, 14, 8);
		BGroupLayout* text = new BGroupLayout(B_VERTICAL, 0);
		BView* textView = new BView(NULL, 0);
		textView->SetLayout(text);
		textView->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
		text->AddView(name);
		text->AddView(note);
		row->GroupLayout()->AddView(textView, 100.0f);
		row->GroupLayout()->AddView(fInstallStates[i], 0.0f);
		row->GroupLayout()->AddView(fInstallButtons[i], 0.0f);
		BGroupLayout* cardLayout;
		BBox* card = _Panel(cardLayout);
		// room for the border, which the row would cover
		cardLayout->SetInsets(2);
		cardLayout->AddView(row);
		g->AddView(card);
	}

	g->AddView(_OptionalAppsCard());

	g->AddItem(BSpaceLayoutItem::CreateGlue());
	fInstallStatus = new BStringView(NULL, "");
	g->AddView(fInstallStatus);
	fInstallBar = new ProgressBar();
	g->AddView(fInstallBar);
	_UpdateInstallRows();
	return v;
}


// The row of the optional apps: how many are installed, and the button that opens the list.
BView*
SettingsWindow::_OptionalAppsCard()
{
	BStringView* name = new BStringView(NULL, "Optional apps");
	BFont bold(be_bold_font);
	name->SetFont(&bold);
	BStringView* note = new BStringView(NULL, "Claude CLI, Firefox and Inkwell");
	note->SetHighUIColor(B_PANEL_TEXT_COLOR, B_DARKEN_1_TINT);
	fOptionalState = new BStringView(NULL, "");
	float stateWidth = be_plain_font->StringWidth("Not installed") + 24;
	fOptionalState->SetExplicitMinSize(BSize(stateWidth, B_SIZE_UNSET));
	fOptionalState->SetExplicitMaxSize(BSize(stateWidth, B_SIZE_UNSET));
	fOptionalButton = new BButton("Install...", new BMessage(kMsgOptionalChoose));
	float buttonWidth = be_plain_font->StringWidth(kInstallingLabel) + 40;
	fOptionalButton->SetExplicitMinSize(BSize(buttonWidth, B_SIZE_UNSET));
	fOptionalButton->SetExplicitMaxSize(BSize(buttonWidth, B_SIZE_UNSET));

	BGroupView* row = new BGroupView(B_HORIZONTAL, B_USE_DEFAULT_SPACING);
	row->GroupLayout()->SetInsets(14, 8, 14, 8);
	BGroupLayout* text = new BGroupLayout(B_VERTICAL, 0);
	BView* textView = new BView(NULL, 0);
	textView->SetLayout(text);
	textView->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	text->AddView(name);
	text->AddView(note);
	row->GroupLayout()->AddView(textView, 100.0f);
	row->GroupLayout()->AddView(fOptionalState, 0.0f);
	row->GroupLayout()->AddView(fOptionalButton, 0.0f);
	BGroupLayout* cardLayout;
	BBox* card = _Panel(cardLayout);
	// room for the border, which the row would cover
	cardLayout->SetInsets(2);
	cardLayout->AddView(row);
	return card;
}


void
SettingsWindow::_UpdateInstallRows()
{
	for (int32 i = 0; i < kInstallRows; i++) {
		bool installed = PackagesInstalled(fInstallPackages[i]);
		fInstallStates[i]->SetText(installed ? "Installed" : "Not installed");
		// the row being installed has the button that shows what is going on
		bool busy = fInstalling && fInstallingPackages == fInstallPackages[i];
		fInstallButtons[i]->SetLabel(
			busy ? kInstallingLabel : (installed ? "Reinstall" : "Install"));
		fInstallButtons[i]->SetEnabled(!fInstalling || busy);
	}

	int32 installed = 0;
	for (int32 i = 0; i < kOptionalAppCount; i++) {
		if (OptionalAppInstalled(kOptionalApps[i].key))
			installed++;
	}
	BString state;
	state << installed << " of " << kOptionalAppCount << " installed";
	fOptionalState->SetText(state.String());
	bool optionalBusy = fInstalling && fInstallingPackages.Length() == 0;
	fOptionalButton->SetLabel(optionalBusy ? kInstallingLabel : "Install...");
	fOptionalButton->SetEnabled(
		optionalBusy || (!fInstalling && installed < kOptionalAppCount));
}


BView*
SettingsWindow::_ResetCard(const entry_ref& iconRef, const char* title, const char* summary,
	const char* const* lines, int32 lineCount, const char* button, uint32 what, bool primary)
{
	BGroupLayout* layout;
	BBox* card = _Panel(layout);

	IconView* icon = new IconView(iconRef, 48);
	icon->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_UNSET));
	layout->AddView(icon);
	BStringView* name = new BStringView(NULL, title);
	BFont big(be_bold_font);
	big.SetSize(big.Size() * 1.3f);
	name->SetFont(&big);
	layout->AddView(name);
	layout->AddView(new BStringView(NULL, summary));

	for (int32 i = 0; i < lineCount; i++) {
		BStringView* line = new BStringView(NULL, lines[i]);
		line->SetHighUIColor(B_PANEL_TEXT_COLOR, B_DARKEN_1_TINT);
		layout->AddView(line);
	}
	layout->AddItem(BSpaceLayoutItem::CreateGlue());
	BButton* action = new BButton(button, new BMessage(what));
	if (primary)
		action->MakeDefault(true);
	action->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_UNSET));
	layout->AddView(action);
	return card;
}


BView*
SettingsWindow::_ResetPage()
{
	BGroupLayout* g;
	BView* v = _Page(g);
	g->AddView(_Title("Reset", NULL));
	BString system = RunningSystemName();
	BString intro;
	intro << "Go back to Nocturne's defaults, or to stock " << system << ".";
	g->AddView(new BStringView(NULL, intro.String()));

	// the icon of this app stands for Nocturne; the system's own logo is the About app's icon
	app_info info;
	be_app->GetAppInfo(&info);
	entry_ref haikuRef;
	BPath haikuPath;
	find_directory(B_SYSTEM_APPS_DIRECTORY, &haikuPath);
	haikuPath.Append("AboutSystem");
	get_ref_for_path(haikuPath.Path(), &haikuRef);

	static const char* const kNocturneLines[] = {"Dark palette and amber accent,",
		"Inter and JetBrains Mono fonts,", "the top bar and dock, and the Nocturne wallpaper."};
	BString ownColors;
	ownColors << system << "'s own colors and windows,";
	const char* const stockLines[] = {ownColors.String(),
		"original fonts, the classic Deskbar and", "start menu, and the default blue wallpaper."};

	BView* cards = new BView("cards", 0);
	BGroupLayout* cardsLayout = new BGroupLayout(B_HORIZONTAL, B_USE_BIG_SPACING);
	cardsLayout->SetInsets(0);
	cards->SetLayout(cardsLayout);
	cardsLayout->AddView(_ResetCard(info.ref, "Nocturne Defaults",
		"Restore Nocturne's signature look.", kNocturneLines, 3,
		"Restore Nocturne Defaults", kMsgResetDefaults, true));
	BString stockName;
	stockName << "Stock " << system;
	BString stockSummary;
	stockSummary << "Switch back to the classic " << system << " experience.";
	BString stockButton;
	stockButton << "Switch to Stock " << system;
	cardsLayout->AddView(_ResetCard(haikuRef, stockName.String(), stockSummary.String(), stockLines,
		3, stockButton.String(), kMsgResetStock, false));
	g->AddView(cards);

	BGroupLayout* noteLayout;
	BBox* note = _Panel(noteLayout);
	noteLayout->SetInsets(B_USE_DEFAULT_SPACING);
	noteLayout->AddView(new BStringView(NULL, "Your settings and user documents are "
		"preserved. Applications that are currently open will adapt once restarted."));
	g->AddView(note);

	BGroupLayout* dangerLayout;
	BBox* danger = _Panel(dangerLayout);
	BButton* remove = new BButton("Remove Nocturne" B_UTF8_ELLIPSIS, new BMessage(kMsgRemove));
	remove->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_UNSET));
	dangerLayout->AddView(remove);
	BString removal;
	removal << "Removes Nocturne completely from your system: stock " << system
		<< " comes back and all Nocturne files and settings are deleted.";
	BStringView* warning = new BStringView(NULL, removal.String());
	warning->SetHighColor(ui_color(B_FAILURE_COLOR));
	dangerLayout->AddView(warning);
	g->AddView(danger);
	g->AddItem(BSpaceLayoutItem::CreateGlue());
	return v;
}
