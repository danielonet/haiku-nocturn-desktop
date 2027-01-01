/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "TopBarView.h"

#include <algorithm>
#include <vector>

#include <Application.h>
#include <FindDirectory.h>
#include <Menu.h>
#include <MenuItem.h>
#include <Message.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <String.h>
#include <SupportDefs.h>
#include <WindowInfo.h>

#include "BluetoothPopover.h"
#include "DockDefs.h"
#include "GlassMenu.h"
#include "Keymaps.h"
#include "NetworkPopover.h"
#include "NocturnePaths.h"
#include "PrinterPopover.h"
#include "TopBarGlyphs.h"
#include "VolumePopover.h"


using namespace Nocturne;


void
TopBarView::_AddItemsMenu(BMenu* menu)
{
	static const struct {
		const char* key;
		const char* label;
	} kItems[] = {{"weather", "Weather"}, {"nowPlaying", "Now playing"},
		{"meter", "CPU and memory"}, {"workspaces", "Workspaces"}, {"keyboard", "Keyboard layout"},
		{"keyboardIcon", "Keyboard settings"}, {"network", "Network"}, {"bluetooth", "Bluetooth"},
		{"printers", "Printers"}, {"volume", "Volume"}, {"battery", "Battery"},
		{"updates", "Updates"}, {"capture", "Screenshot"}};

	for (size_t i = 0; i < sizeof(kItems) / sizeof(kItems[0]); i++) {
		BMessage* message = new BMessage(kTopBarMsgToggle);
		message->AddString("key", kItems[i].key);
		BMenuItem* item = new BMenuItem(kItems[i].label, message);
		item->SetMarked(_Shown(kItems[i].key));
		menu->AddItem(item);
	}
}


bool
TopBarView::_HandleToggle(BMenuItem* chosen)
{
	BString key;
	if (chosen == NULL || chosen->Message() == NULL
		|| chosen->Message()->what != kTopBarMsgToggle
		|| chosen->Message()->FindString("key", &key) != B_OK)
		return false;
	BString name = "show";
	name << key;
	fSettings.SetBool(name.String(), !_Shown(key.String()));
	fSettings.Save();
	Invalidate();
	return true;
}


void
TopBarView::_ShowItemsMenu(BPoint where)
{
	BPopUpMenu* menu = new BPopUpMenu("items", false, false);
	BMenuItem* title = new BMenuItem("Show in the bar", NULL);
	title->SetEnabled(false);
	menu->AddItem(title);
	menu->AddSeparatorItem();
	_AddItemsMenu(menu);
	_HandleToggle(GoGlassMenu(menu, ConvertToScreen(BPoint(where.x, 35)), false));
	delete menu;
}


BString
TopBarView::_WorkspaceTip(int32 workspace) const
{
	BString tip;
	tip << "Workspace " << workspace + 1;
	std::vector<WindowEntry> windows = ListWindows(be_app->Team());
	int32 shown = 0;
	int32 total = 0;
	for (size_t i = 0; i < windows.size(); i++) {
		if ((windows[i].workspaces & (1UL << workspace)) == 0)
			continue;
		total++;
		if (shown < 6) {
			tip << "\n  " << windows[i].name;
			shown++;
		}
	}
	if (total == 0)
		tip << "\n  no windows";
	else if (total > shown)
		tip << "\n  and " << total - shown << " more";
	return tip;
}


BMenuItem*
TopBarView::_WindowItem(const WindowEntry& window)
{
	BString label = window.name;
	if (window.minimized)
		label << " (minimized)";
	BMessage* message = new BMessage(kTopBarMsgWindow);
	message->AddInt32("token", window.token);
	message->AddInt32("team", window.team);
	return new BMenuItem(label.String(), message);
}


void
TopBarView::_ShowWindowMenu()
{
	std::vector<WindowEntry> windows = ListWindows(be_app->Team());
	team_id activeTeam = -1;
	app_info active;
	if (be_roster->GetActiveAppInfo(&active) == B_OK)
		activeTeam = active.team;

	BPopUpMenu* menu = new BPopUpMenu("windows", false, false);
	int32 activeCount = 0;
	for (size_t i = 0; i < windows.size(); i++) {
		if (windows[i].team == activeTeam) {
			menu->AddItem(_WindowItem(windows[i]));
			activeCount++;
		}
	}
	if (activeCount == 0) {
		BMenuItem* none = new BMenuItem("No windows", NULL);
		none->SetEnabled(false);
		menu->AddItem(none);
	}

	std::vector<team_id> others;
	for (size_t i = 0; i < windows.size(); i++) {
		if (windows[i].team != activeTeam
			&& std::find(others.begin(), others.end(), windows[i].team) == others.end())
			others.push_back(windows[i].team);
	}
	if (!others.empty())
		menu->AddSeparatorItem();
	for (size_t i = 0; i < others.size(); i++) {
		BMenu* submenu = new BMenu(AppNameForTeam(others[i]).String());
		for (size_t k = 0; k < windows.size(); k++) {
			if (windows[k].team == others[i])
				submenu->AddItem(_WindowItem(windows[k]));
		}
		menu->AddItem(submenu);
	}

	BMenuItem* chosen = _Go(menu, fAppNameRect);
	if (chosen != NULL && chosen->Message() != NULL
		&& chosen->Message()->what == kTopBarMsgWindow) {
		int32 token = 0;
		int32 team = 0;
		chosen->Message()->FindInt32("token", &token);
		chosen->Message()->FindInt32("team", &team);
		do_window_action(token, B_BRING_TO_FRONT, BRect(), false);
		be_roster->ActivateApp(team);
	}
	delete menu;
}


void
TopBarView::_ShowKeymapMenu()
{
	std::vector<BPath> keymaps;
	ListKeymaps(keymaps);
	BPopUpMenu* menu = new BPopUpMenu("keymaps", false, false);
	for (size_t i = 0; i < keymaps.size(); i++) {
		BMessage* message = new BMessage(kTopBarMsgKeymap);
		message->AddString("path", keymaps[i].Path());
		BMenuItem* item = new BMenuItem(keymaps[i].Leaf(), message);
		item->SetMarked(fKeymapName == keymaps[i].Leaf());
		menu->AddItem(item);
	}
	BMenuItem* chosen = _Go(menu, fKeyboardRect);
	BString path;
	if (chosen != NULL && chosen->Message() != NULL
		&& chosen->Message()->FindString("path", &path) == B_OK) {
		BPath settings;
		find_directory(B_USER_SETTINGS_DIRECTORY, &settings);
		settings.Append("Key_map");
		// the same two steps the Keymap preferences take: keep it, then load it
		BString command;
		command << "cp '" << path << "' '" << settings.Path() << "' && keymap -l '"
				<< settings.Path() << "'";
		system(command.String());
		_UpdateExtras();
		Invalidate();
	}
	delete menu;
}


void
TopBarView::_ShowCaptureMenu()
{
	// Haiku's Screenshot app takes these options; the delay gives the menu time to close
	static const struct {
		const char* label;
		const char* options;
	} kShots[] = {
		{"A selection", "-a"},
		{"The whole screen", "-d 1"},
		{"The active window in 3 seconds", "-w -d 3"},
		{"Copy the screen to the clipboard", "-c -d 1"}};
	BPopUpMenu* menu = new BPopUpMenu("capture", false, false);
	for (size_t i = 0; i < sizeof(kShots) / sizeof(kShots[0]); i++) {
		BMessage* message = new BMessage(kTopBarMsgCapture);
		message->AddInt32("shot", static_cast<int32>(i));
		menu->AddItem(new BMenuItem(kShots[i].label, message));
	}
	BMenuItem* chosen = _Go(menu, fCaptureRect);
	int32 shot;
	if (chosen != NULL && chosen->Message() != NULL
		&& chosen->Message()->what == kTopBarMsgCapture
		&& chosen->Message()->FindInt32("shot", &shot) == B_OK) {
		BString command("/boot/system/apps/Screenshot ");
		command << kShots[shot].options << " &";
		system(command.String());
	}
	delete menu;
}


void
TopBarView::_OpenVitals()
{
	BPath path;
	Nocturne::FindNocturneFile("apps/Nocturne/NocturneVitals", path);
	entry_ref ref;
	if (get_ref_for_path(path.Path(), &ref) == B_OK && be_roster->Launch(&ref) == B_OK)
		return;
	be_roster->Launch("application/x-vnd.Nocturne-Vitals");
}


void
TopBarView::_ShowBatteryMenu()
{
	BString status;
	status << "Battery " << fBattery.percent << "%";
	if (fBattery.charging)
		status << ", charging";
	BPopUpMenu* menu = new BPopUpMenu("battery", false, false);
	BMenuItem* statusItem = new BMenuItem(status.String(), NULL);
	statusItem->SetEnabled(false);
	menu->AddItem(statusItem);
	menu->AddSeparatorItem();
	menu->AddItem(
		new BMenuItem("Open PowerStatus" B_UTF8_ELLIPSIS, new BMessage(kTopBarMsgPowerStatus)));
	BMenuItem* chosen = _Go(menu, fBatteryRect);
	if (chosen != NULL && chosen->Message()->what == kTopBarMsgPowerStatus) {
		entry_ref ref;
		if (get_ref_for_path("/boot/system/apps/PowerStatus", &ref) == B_OK)
			be_roster->Launch(&ref);
	}
	delete menu;
}


void
TopBarView::_ShowVolumePanel()
{
	// the panel also lists outputs and applications, so it opens without a master gain
	if (!be_roster->IsRunning("application/x-vnd.Be.media-server"))
		return;
	// the panel floats a few pixels under the top bar
	BPoint point = ConvertToScreen(BPoint(fVolumeRect.left - 150, Bounds().bottom + 6));
	(new VolumePopover(point))->Show();
}


void
TopBarView::_ShowClockMenu()
{
	time_t now = time(NULL);
	char buffer[64];
	strftime(buffer, sizeof(buffer), "%A, %e %B %Y", localtime(&now));

	BPopUpMenu* menu = new BPopUpMenu("clock", false, false);
	BMenuItem* dateItem = new BMenuItem(buffer, NULL);
	dateItem->SetEnabled(false);
	menu->AddItem(dateItem);
	menu->AddSeparatorItem();
	bool twentyFour = fSettings.GetBool("clock24", true);
	BMenuItem* item = new BMenuItem("24-hour clock", new BMessage(kTopBarMsgClock24));
	item->SetMarked(twentyFour);
	menu->AddItem(item);
	item = new BMenuItem("12-hour clock", new BMessage(kTopBarMsgClock12));
	item->SetMarked(!twentyFour);
	menu->AddItem(item);
	menu->AddSeparatorItem();
	item = new BMenuItem("Show the date", new BMessage(kTopBarMsgClockDate));
	item->SetMarked(fSettings.GetBool("clockDate", true));
	menu->AddItem(item);
	item = new BMenuItem("Show seconds", new BMessage(kTopBarMsgClockSeconds));
	item->SetMarked(fSettings.GetBool("clockSeconds", false));
	menu->AddItem(item);
	menu->AddSeparatorItem();
	menu->AddItem(
		new BMenuItem("Time preferences" B_UTF8_ELLIPSIS, new BMessage(kTopBarMsgTimePrefs)));
	menu->AddSeparatorItem();
	BMenu* itemsMenu = new BMenu("Show in the bar");
	_AddItemsMenu(itemsMenu);
	menu->AddItem(itemsMenu);

	BMenuItem* chosen
		= GoGlassMenu(menu, ConvertToScreen(BPoint(fClockRect.Width() / 2 + fClockRect.left, 35)),
			true);
	if (_HandleToggle(chosen)) {
		delete menu;
		return;
	}
	if (chosen != NULL) {
		switch (chosen->Message()->what) {
		case kTopBarMsgClock24:
			fSettings.SetBool("clock24", true);
			break;
		case kTopBarMsgClock12:
			fSettings.SetBool("clock24", false);
			break;
		case kTopBarMsgClockDate:
			fSettings.SetBool("clockDate", !fSettings.GetBool("clockDate", true));
			break;
		case kTopBarMsgClockSeconds:
			fSettings.SetBool("clockSeconds", !fSettings.GetBool("clockSeconds", false));
			break;
		case kTopBarMsgTimePrefs:
			OpenPreferences("Time");
			break;
		}
		if (chosen->Message()->what != kTopBarMsgTimePrefs)
			fSettings.Save();
		Invalidate();
	}
	delete menu;
}


void
TopBarView::_OpenUpdates()
{
	BPath path;
	Nocturne::FindNocturneFile("apps/Nocturne/NocturneUpdates", path);
	entry_ref ref;
	if (get_ref_for_path(path.Path(), &ref) == B_OK && be_roster->Launch(&ref) == B_OK)
		return;
	be_roster->Launch("application/x-vnd.Nocturne-Updates");
}


// The keyboard icon opens Nocturne Keymap; Haiku's own Keymap preferences when it is not there.
void
TopBarView::_OpenKeymap()
{
	BPath path;
	Nocturne::FindNocturneFile("apps/Nocturne/NocturneKeymap", path);
	entry_ref ref;
	if (get_ref_for_path(path.Path(), &ref) == B_OK && be_roster->Launch(&ref) == B_OK)
		return;
	if (be_roster->Launch("application/x-vnd.Nocturne-Keymap") != B_OK)
		OpenPreferences("Keymap");
}


void
TopBarView::_OpenNetwork()
{
	BPoint point = ConvertToScreen(BPoint(fNetworkRect.left - 130, 35));
	(new NetworkPopover(point))->Show();
}


void
TopBarView::_OpenBluetooth()
{
	BPoint point = ConvertToScreen(BPoint(fBluetoothRect.left - 130, 35));
	(new BluetoothPopover(point))->Show();
}


void
TopBarView::_OpenPrinters()
{
	BPoint point = ConvertToScreen(BPoint(fPrinterRect.left - 130, 35));
	(new PrinterPopover(point))->Show();
}


void
TopBarView::_ShowWorkspaceMenu(BPoint where)
{
	int32 count = count_workspaces();
	BPopUpMenu* menu = new BPopUpMenu("workspaces", false, false);
	BMenuItem* addItem = new BMenuItem("Add a workspace", new BMessage(kTopBarMsgAddWorkspace));
	addItem->SetEnabled(count < kMaxWorkspaces);
	menu->AddItem(addItem);
	BMenuItem* removeItem =
		new BMenuItem("Remove a workspace", new BMessage(kTopBarMsgRemoveWorkspace));
	removeItem->SetEnabled(count > 1);
	menu->AddItem(removeItem);
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(
		"Workspace preferences" B_UTF8_ELLIPSIS, new BMessage(kTopBarMsgWorkspacePrefs)));

	BMenuItem* chosen = GoGlassMenu(menu, ConvertToScreen(BPoint(where.x, 35)), false);
	if (chosen != NULL) {
		switch (chosen->Message()->what) {
		case kTopBarMsgAddWorkspace:
			set_workspace_count(count + 1);
			break;
		case kTopBarMsgRemoveWorkspace:
			set_workspace_count(count - 1);
			break;
		case kTopBarMsgWorkspacePrefs:
			OpenPreferences("Screen");
			break;
		}
		Invalidate();
	}
	delete menu;
}


BMenuItem*
TopBarView::_Go(BPopUpMenu* menu, BRect anchor)
{
	return GoGlassMenu(menu, ConvertToScreen(BPoint(anchor.left, 35)), false);
}
