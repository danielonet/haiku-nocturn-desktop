/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "TopBarView.h"

#include <algorithm>
#include <vector>

#include <Application.h>
#include <Bitmap.h>
#include <Entry.h>
#include <FindDirectory.h>
#include <Font.h>
#include <GraphicsDefs.h>
#include <InterfaceDefs.h>
#include <MenuItem.h>
#include <Message.h>
#include <Messenger.h>
#include <NetworkDevice.h>
#include <NetworkRoster.h>
#include <NodeMonitor.h>
#include <OS.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <Screen.h>
#include <String.h>
#include <SupportDefs.h>
#include <View.h>
#include <Window.h>

#include "BluetoothPopover.h"
#include "DockDefs.h"
#include "DockIcons.h"
#include "DockMenu.h"
#include "GlassMenu.h"
#include "Keymaps.h"
#include "NetworkPopover.h"
#include "NocturneDrawing.h"
#include "NocturneUpdates.h"
#include "PopupMenuBuilder.h"
#include "PrinterServer.h"
#include "TopBarGlyphs.h"
#include "VolumePopover.h"
#include "WeatherJob.h"


using namespace Nocturne;


TopBarView::TopBarView(BRect frame)
	:
	BView(frame, "topbar", B_FOLLOW_LEFT_RIGHT, B_WILL_DRAW | B_PULSE_NEEDED),
	fHover(-1),
	fWorkspacesLeft(0),
	fClockRect(0, 0, -1, -1),
	fNetworkRect(0, 0, -1, -1),
	fBluetoothRect(0, 0, -1, -1),
	fPrinterRect(0, 0, -1, -1),
	fBatteryRect(0, 0, -1, -1),
	fVolumeRect(0, 0, -1, -1),
	fCaptureRect(0, 0, -1, -1),
	fAppNameRect(0, 0, -1, -1),
	fNowPlayingRect(0, 0, -1, -1),
	fKeyboardRect(0, 0, -1, -1),
	fKeyboardIconRect(0, 0, -1, -1),
	fMeterRect(0, 0, -1, -1),
	fWeatherRect(0, 0, -1, -1),
	fUpdatesRect(0, 0, -1, -1),
	fUpdateCount(0),
	fUpdateChecking(false),
	fNextUpdateCheck(system_time() + kFirstUpdateCheck),
	fWeatherFetching(false),
	fWeatherStamp(0),
	fWeatherConfig("weather"),
	fLastWorkspace(-1),
	fLastWorkspaceCount(-1),
	fPulses(0),
	fKeymapModified(0),
	fPlayerTeam(-1),
	fVolumeLevel(0),
	fMuted(false),
	fSettings("topbar"),
	fBackdrop(NULL),
	fBackdropWorkspace(-1),
	fTransparency(100),
	fCaptureAt(0),
	fSaverShown(false),
	fCaptureAgainAt(0),
	fSettingsTime(0)
{
	SetViewColor(B_TRANSPARENT_COLOR);
	fSettings.Load();
	fTransparency = _ReadTransparency();
	fSettingsTime = _SettingsTime();
}


TopBarView::~TopBarView()
{
	_ForgetBackdrops();
}


void
TopBarView::AttachedToWindow()
{
	be_roster->StartWatching(BMessenger(this), B_REQUEST_ACTIVATED);
	BNetworkRoster::Default().StartWatching(BMessenger(this),
		B_WATCH_NETWORK_INTERFACE_CHANGES | B_WATCH_NETWORK_LINK_CHANGES
			| B_WATCH_NETWORK_WLAN_CHANGES);
	Window()->SetPulseRate(1000000);
	// the wallpaper is an attribute of the Desktop folder; the bar shows a copy of it
	BPath desktop;
	node_ref desktopNode;
	BEntry desktopEntry;
	if (find_directory(B_DESKTOP_DIRECTORY, &desktop) == B_OK
		&& desktopEntry.SetTo(desktop.Path()) == B_OK
		&& desktopEntry.GetNodeRef(&desktopNode) == B_OK)
		watch_node(&desktopNode, B_WATCH_ATTR, BMessenger(this));
	_WantCapture();
	fNetwork = ReadNetworkStatus();
	fBluetooth = ReadBluetoothStatus();
	_UpdatePrinters();
	fBattery = fBatterySampler.Status();
	_UpdateExtras();
	fClockText = _ClockText();
	_LoadWeather();
	_StartWeather(false);
	fUpdateCount = LoadUpdateCount();
}


void
TopBarView::DetachedFromWindow()
{
	be_roster->StopWatching(BMessenger(this));
	BNetworkRoster::Default().StopWatching(BMessenger(this));
	stop_watching(BMessenger(this));
}


void
TopBarView::Pulse()
{
	// the bar is redrawn only when something it shows has changed
	bool changed = false;
	if (_SettingsTime() != fSettingsTime) {
		fSettingsTime = _SettingsTime();
		fSettings.Load();
		int32 transparency = _ReadTransparency();
		if (transparency != fTransparency) {
			fTransparency = transparency;
			_ForgetBackdrops();
			_WantCapture();
		}
		changed = true;
	}
	// what the screen saver shows must not be copied, and the copy is renewed once it has gone
	bool saverShown = ScreenSaverShown(be_app->Team());
	if (fSaverShown && !saverShown) {
		_WantCapture();
		fCaptureAgainAt = system_time() + 5000000;
	}
	fSaverShown = saverShown;
	if (fCaptureAt != 0 && !fSaverShown && system_time() >= fCaptureAt) {
		fCaptureAt = 0;
		_Capture();
		changed = true;
	}
	if (fCaptureAgainAt != 0 && system_time() >= fCaptureAgainAt) {
		fCaptureAgainAt = 0;
		_WantCapture();
	}
	BString clock = _ClockText();
	if (clock != fClockText) {
		fClockText = clock;
		changed = true;
	}
	if (current_workspace() != fBackdropWorkspace) {
		_WorkspaceChanged();
		changed = true;
	}
	if (current_workspace() != fLastWorkspace || count_workspaces() != fLastWorkspaceCount)
		changed = true;
	fPulses++;
	if (fPulses % kNetworkPulseInterval == 0) {
		changed = _UpdateNetwork() || changed;
		changed = _UpdateBluetooth() || changed;
		changed = _UpdatePrinters() || changed;
	}
	if (fPulses % kPowerPulseInterval == 0)
		changed = _UpdatePower() || changed;
	if (fPulses % kExtrasPulseInterval == 0)
		changed = _UpdateExtras() || changed;
	if (fPulses % kWeatherPulseInterval == 0)
		_StartWeather(false);
	if (system_time() >= fNextUpdateCheck)
		_StartUpdateCheck();
	if (_UpdateCountChanged())
		changed = true;
	if (_WeatherFilesChanged()) {
		_LoadWeather();
		// a new city or a first fetch: look at once instead of waiting for the next check
		_StartWeather(false);
		changed = true;
	}
	if (changed)
		Invalidate();
}


void
TopBarView::MessageReceived(BMessage* message)
{
	switch (message->what) {
	case kTopBarMsgUpdates:
		fUpdateChecking = false;
		_UpdateCountChanged();
		Invalidate();
		break;
	case kTopBarMsgWeather:
		fWeatherFetching = false;
		message->FindString("error", &fWeatherError);
		_LoadWeather();
		Invalidate();
		break;
	case B_SOME_APP_ACTIVATED:
		Invalidate();
		break;
	case kTopBarMsgWorkspace:
		if (current_workspace() != fBackdropWorkspace)
			_WorkspaceChanged();
		Invalidate();
		break;
	case B_NODE_MONITOR:
		// a new wallpaper: the copies of the other desktops are out of date
		_ForgetBackdrops();
		_WantCapture();
		break;
	case B_NETWORK_MONITOR:
		if (_UpdateNetwork())
			Invalidate();
		break;
	case B_MOUSE_WHEEL_CHANGED: {
		float delta = 0;
		if (message->FindFloat("be:wheel_delta_y", &delta) != B_OK || delta == 0)
			break;
		BPoint where;
		uint32 buttons;
		GetMouse(&where, &buttons, false);
		if (fVolumeRect.Contains(where)) {
			fMixer.SetLevel(
				std::max<int32>(0, std::min<int32>(100, fMixer.Level() - delta * 5)));
			if (_UpdatePower())
				Invalidate();
			break;
		}
		int32 target = current_workspace() + (delta > 0 ? 1 : -1);
		if (target >= 0 && target < count_workspaces())
			activate_workspace(target);
		break;
	}
	default:
		BView::MessageReceived(message);
		break;
	}
}


void
TopBarView::Draw(BRect)
{
	rgb_color panel = ui_color(B_MENU_BACKGROUND_COLOR);
	rgb_color line = ui_color(B_CONTROL_BORDER_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	BRect bounds = Bounds();
	if (fTransparency > 0 && fBackdrop != NULL) {
		// the bar is as see-through as the setting says: a copy of the desktop behind it,
		// with the panel color over it for what is not transparent
		SetDrawingMode(B_OP_COPY);
		DrawBitmap(fBackdrop, bounds);
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		panel.alpha = static_cast<uint8>(255 * (100 - fTransparency) / 100);
		SetHighColor(panel);
		FillRect(bounds);
		line.alpha = panel.alpha;
		// light text on a dark desktop and dark text on a light one
		text = _TextOnDesktop(panel);
	} else {
		SetDrawingMode(B_OP_COPY);
		SetHighColor(panel);
		FillRect(bounds);
		line.alpha = 255;
	}
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	if (line.alpha > 0) {
		SetHighColor(line);
		StrokeLine(BPoint(0, bounds.bottom), BPoint(bounds.right, bounds.bottom));
	}
	rgb_color dim = tint_color(text, text.IsLight() ? B_DARKEN_2_TINT : B_LIGHTEN_2_TINT);

	DrawLeaf(this, BPoint(12, 6), 18, accent);

	app_info info;
	BString name = "Tracker";
	if (be_roster->GetActiveAppInfo(&info) == B_OK) {
		BEntry entry(&info.ref);
		char fileName[B_FILE_NAME_LENGTH];
		if (entry.GetName(fileName) == B_OK)
			name = fileName;
	}
	BFont bold(be_bold_font);
	bold.SetSize(13);
	SetFont(&bold);
	SetHighColor(text);
	DrawString(name.String(), BPoint(42, 20));
	fAppNameRect = BRect(36, 0, 42 + StringWidth(name.String()) + 8, bounds.bottom - 1);

	// the date and the time, in the middle of the bar: the date plain, the time bold
	BFont plain(be_plain_font);
	plain.SetSize(13);
	fClockText = _ClockText();
	int32 split = fClockText.FindLast("  ");
	BString date;
	BString clockTime;
	fClockText.CopyInto(date, 0, split >= 0 ? split : 0);
	fClockText.CopyInto(clockTime, split >= 0 ? split + 2 : 0, fClockText.Length());
	SetFont(&plain);
	float dateWidth = date.Length() > 0 ? StringWidth(date.String()) + 8 : 0;
	SetFont(&bold);
	float clockWidth = dateWidth + StringWidth(clockTime.String());
	float clockLeft = floorf((bounds.Width() - clockWidth) / 2);
	SetHighColor(text);
	SetFont(&plain);
	DrawString(date.String(), BPoint(clockLeft, 20));
	SetFont(&bold);
	DrawString(clockTime.String(), BPoint(clockLeft + dateWidth, 20));
	SetFont(&plain);
	fClockRect = BRect(clockLeft - 8, 0, clockLeft + clockWidth + 8, bounds.bottom - 1);

	// the items from the right edge leftwards; each can be turned off from the bar's menu
	float cursor = bounds.right - 14;
	BRect none(0, 0, -1, -1);
	fBatteryRect = fVolumeRect = fNetworkRect = fKeyboardRect = fBluetoothRect = none;
	fKeyboardIconRect = fPrinterRect = none;
	fUpdatesRect = none;
	fMeterRect = fNowPlayingRect = fWeatherRect = fCaptureRect = none;
	fWorkspacesLeft = -1000;

	// from the right: updates, sound, keyboard, language, network, Bluetooth, printers,
	// battery, screenshot, workspaces, then the meter and the weather
	if (fUpdateCount > 0 && _Shown("updates")) {
		float updatesLeft = cursor - 18;
		DrawUpdatesMark(this, BPoint(updatesLeft, 6), accent);
		fUpdatesRect = BRect(updatesLeft - 6, 0, updatesLeft + 24, bounds.bottom - 1);
		cursor = updatesLeft - 12;
	}

	if (_Shown("volume")) {
		DrawSpeakerGlyph(this, BPoint(cursor - 20, 7), fVolumeLevel, fMuted, text, dim);
		fVolumeRect = BRect(cursor - 26, 0, cursor + 2, bounds.bottom - 1);
		cursor -= 34;
	}

	if (_Shown("keyboardIcon")) {
		float iconLeft = cursor - 22;
		DrawKeyboardGlyph(this, BPoint(iconLeft, 6), text);
		fKeyboardIconRect = BRect(iconLeft - 6, 0, iconLeft + 28, bounds.bottom - 1);
		cursor = iconLeft - 12;
	}

	if (fKeymapName.Length() > 0 && _Shown("keyboard")) {
		// the layout in a pill with a small keyboard in front of it
		BFont small(be_bold_font);
		small.SetSize(11);
		SetFont(&small);
		BString abbreviation = KeymapAbbreviation(fKeymapName);
		float abbreviationWidth = StringWidth(abbreviation.String());
		BRect pill(cursor - abbreviationWidth - 32, 6, cursor, 24);
		SetHighColor(dim);
		StrokeRoundRect(pill, 6, 6);
		StrokeRoundRect(
			BRect(pill.left + 7, pill.top + 5, pill.left + 18, pill.bottom - 5), 1, 1);
		SetHighColor(text);
		DrawString(abbreviation.String(), BPoint(pill.left + 24, 19));
		fKeyboardRect = BRect(pill.left - 4, 0, pill.right + 4, bounds.bottom - 1);
		SetFont(&plain);
		cursor = pill.left - 14;
	}

	if (_Shown("network")) {
		float networkLeft = cursor - 20;
		DrawNetworkGlyph(this, BPoint(networkLeft, 7), fNetwork, text, dim);
		fNetworkRect = BRect(networkLeft - 6, 0, networkLeft + 28, bounds.bottom - 1);
		cursor = networkLeft - 14;
	}
	if (fBluetooth.present && _Shown("bluetooth")) {
		float bluetoothLeft = cursor - 14;
		DrawBluetoothGlyph(this, BPoint(bluetoothLeft, 7), fBluetooth, text, dim, accent);
		fBluetoothRect = BRect(bluetoothLeft - 8, 0, bluetoothLeft + 20, bounds.bottom - 1);
		cursor = bluetoothLeft - 14;
	}
	if (_Shown("printers")) {
		// shown without a printer too: the panel is where the first one is set up
		float printerLeft = cursor - 18;
		DrawPrinterGlyph(this, BPoint(printerLeft, 7), fPrinters, text, dim, accent);
		fPrinterRect = BRect(printerLeft - 6, 0, printerLeft + 24, bounds.bottom - 1);
		cursor = printerLeft - 14;
	}

	if (fBattery.present && _Shown("battery")) {
		DrawBatteryGlyph(this, BPoint(cursor - 24, 7), fBattery, text, dim);
		fBatteryRect = BRect(cursor - 30, 0, cursor + 4, bounds.bottom - 1);
		cursor -= 42;
	}

	if (_Shown("capture")) {
		float captureLeft = cursor - 18;
		DrawCameraGlyph(this, BPoint(captureLeft, 6), text);
		fCaptureRect = BRect(captureLeft - 6, 0, captureLeft + 24, bounds.bottom - 1);
		cursor = captureLeft - 14;
	}

	// the switcher: outlined boxes, the current one filled with the accent and its number
	int32 count = count_workspaces();
	int32 current = current_workspace();
	if (_Shown("workspaces")) {
		float workspacesLeft
			= cursor - 6 - count * kWorkspacePitch + (kWorkspacePitch - kWorkspaceWidth);
		BFont number(be_bold_font);
		number.SetSize(10);
		for (int32 i = 0; i < count; i++) {
			float left = workspacesLeft + i * kWorkspacePitch;
			BRect rect(left, 7, left + kWorkspaceWidth, 7 + kWorkspaceHeight);
			if (i == current) {
				SetHighColor(accent);
				FillRoundRect(rect, 4, 4);
				BString label;
				label << i + 1;
				SetFont(&number);
				SetHighColor(make_color(0x1a, 0x16, 0x06));
				float labelLeft = rect.left + (rect.Width() - StringWidth(label.String())) / 2;
				DrawString(label.String(), BPoint(labelLeft, rect.bottom - 4));
				SetFont(&plain);
			} else {
				SetHighColor(i == fHover || fBackdrop != NULL
						? dim : tint_color(line, B_LIGHTEN_1_TINT));
				StrokeRoundRect(rect, 4, 4);
			}
		}
		fWorkspacesLeft = workspacesLeft;
		cursor = workspacesLeft - 16;
	}

	if (_Shown("meter")) {
		float meterLeft = cursor - 16;
		DrawLoadMeter(this, BPoint(meterLeft, 7), fLoad, text, dim);
		fMeterRect = BRect(meterLeft - 6, 0, meterLeft + 22, bounds.bottom - 1);
		cursor = meterLeft - 16;
	}

	if (fWeatherConfig.GetBool("enabled", false) && fWeather.valid && _Shown("weather")) {
		BString temperature
			= WeatherTemperature(fWeather.temperature, fWeatherConfig.Get("units", "c") == "f");
		float width = StringWidth(temperature.String());
		float left = cursor - 24 - width;
		DrawWeatherGlyph(this, BPoint(left, 6), WeatherKindForCode(fWeather.code),
			fWeather.isDay, text, dim, accent);
		SetHighColor(text);
		DrawString(temperature.String(), BPoint(left + 24, 20));
		fWeatherRect = BRect(left - 6, 0, left + 24 + width + 6, bounds.bottom - 1);
		cursor = left - 14;
	}
	fLastWorkspace = current;

	// what MediaPlayer is playing, in the room between the app name and the other items
	if (fNowPlaying.Length() > 0 && _Shown("nowPlaying")) {
		float left = fAppNameRect.right + 24;
		// the clock in the middle limits the room as well
		float room = std::min(cursor, fClockRect.left) - 16 - left;
		if (room > 60) {
			BString title = "\xE2\x99\xAA ";
			title << fNowPlaying;
			TruncateString(&title, B_TRUNCATE_END, std::min(room, 280.0f));
			SetHighColor(dim);
			DrawString(title.String(), BPoint(left, 20));
			fNowPlayingRect =
				BRect(left - 6, 0, left + StringWidth(title.String()) + 6, bounds.bottom - 1);
		}
	}
	fLastWorkspaceCount = count;
}


void
TopBarView::MouseMoved(BPoint where, uint32, const BMessage*)
{
	int32 hover = _WorkspaceAt(where);
	if (hover != fHover) {
		fHover = hover;
		BString tip;
		if (hover >= 0)
			tip = _WorkspaceTip(hover);
		SetToolTip(tip.Length() > 0 ? tip.String() : NULL);
		Invalidate();
	}
}


void
TopBarView::MouseDown(BPoint where)
{
	int32 buttons = 0;
	Window()->CurrentMessage()->FindInt32("buttons", &buttons);
	bool secondary = (buttons & B_SECONDARY_MOUSE_BUTTON) != 0;

	if (where.x < 36) {
		BPopUpMenu* menu = PopupMenuBuilder::Build();
		BMenuItem* chosen = GoGlassMenu(menu, ConvertToScreen(BPoint(4, 35)), false, false, true);
		if (chosen != NULL)
			HandleMenuResult(chosen->Message());
		delete menu;
		return;
	}
	bool onWorkspaces = where.x >= fWorkspacesLeft - 4
		&& where.x < fWorkspacesLeft + count_workspaces() * kWorkspacePitch;
	if (fCaptureRect.Contains(where)) {
		if (secondary)
			_ShowCaptureMenu();
		else
			system("/boot/system/apps/Screenshot &");
		return;
	}
	if (secondary && !onWorkspaces) {
		_ShowItemsMenu(where);
		return;
	}
	if (fClockRect.Contains(where)) {
		_ShowClockMenu();
		return;
	}
	if (fWeatherRect.Contains(where)) {
		_ShowWeatherMenu();
		return;
	}
	if (fNetworkRect.Contains(where)) {
		_OpenNetwork();
		return;
	}
	if (fBluetoothRect.Contains(where)) {
		_OpenBluetooth();
		return;
	}
	if (fPrinterRect.Contains(where)) {
		_OpenPrinters();
		return;
	}
	if (fUpdatesRect.Contains(where)) {
		_OpenUpdates();
		return;
	}
	if (fAppNameRect.Contains(where)) {
		_ShowWindowMenu();
		return;
	}
	if (fNowPlayingRect.Contains(where)) {
		if (fPlayerTeam >= 0)
			be_roster->ActivateApp(fPlayerTeam);
		return;
	}
	if (fKeyboardRect.Contains(where)) {
		_ShowKeymapMenu();
		return;
	}
	if (fKeyboardIconRect.Contains(where)) {
		_OpenKeymap();
		return;
	}
	if (fMeterRect.Contains(where)) {
		_OpenVitals();
		return;
	}
	if (fBatteryRect.Contains(where)) {
		_ShowBatteryMenu();
		return;
	}
	if (fVolumeRect.Contains(where)) {
		_ShowVolumePanel();
		return;
	}
	if (onWorkspaces) {
		int32 workspace = _WorkspaceAt(where);
		if (secondary)
			_ShowWorkspaceMenu(where);
		else if (workspace >= 0)
			activate_workspace(workspace);
	}
}


int32
TopBarView::_WorkspaceAt(BPoint where) const
{
	int32 count = count_workspaces();
	for (int32 i = 0; i < count; i++) {
		BRect rect(fWorkspacesLeft + i * kWorkspacePitch - 2, 4,
			fWorkspacesLeft + i * kWorkspacePitch + kWorkspaceWidth + 2, 26);
		if (rect.Contains(where))
			return i;
	}
	return -1;
}


int32
TopBarView::_ReadTransparency() const
{
	return std::max<int32>(0,
		std::min<int32>(100, fSettings.GetInt("transparency", 100)));
}


time_t
TopBarView::_SettingsTime() const
{
	struct stat status;
	if (stat(fSettings.Path(), &status) != 0)
		return 0;
	return status.st_mtime;
}


void
TopBarView::_WantCapture(bigtime_t delay)
{
	fCaptureAt = system_time() + delay;
}


void
TopBarView::_WorkspaceChanged()
{
	fBackdropWorkspace = current_workspace();
	std::map<int32, BBitmap*>::const_iterator found = fBackdrops.find(fBackdropWorkspace);
	fBackdrop = NULL;
	if (found != fBackdrops.end()
		&& found->second->Bounds().Width() == Bounds().Width()
		&& found->second->Bounds().Height() == Bounds().Height())
		fBackdrop = found->second;

	// A copy of this desktop is right until the wallpaper changes, which forgets all copies. The
	// first look at a desktop is taken again a few seconds later, because a slow machine paints
	// its wallpaper late.
	if (fBackdrop != NULL) {
		fCaptureAt = 0;
		fCaptureAgainAt = 0;
		return;
	}
	_WantCapture(400000);
	fCaptureAgainAt = system_time() + 5000000;
}


void
TopBarView::_ForgetBackdrops()
{
	for (std::map<int32, BBitmap*>::iterator it = fBackdrops.begin(); it != fBackdrops.end();
			++it)
		delete it->second;
	fBackdrops.clear();
	fBackdrop = NULL;
}


void
TopBarView::_Capture()
{
	if (Window() == NULL)
		return;
	BWindow* window = Window();
	BRect frame = window->Frame();
	if (MouseInside(frame)) {
		// the pointer would be in the copy and stay on the bar as a ghost: try again soon
		_WantCapture(500000);
		return;
	}
	if (fTransparency == 0) {
		_ForgetBackdrops();
		return;
	}
	window->Hide();
	snooze(250000);
	BBitmap* backdrop = new BBitmap(BRect(0, 0, frame.Width(), frame.Height()), B_RGB32);
	if (BScreen().ReadBitmap(backdrop, false, &frame) == B_OK) {
		BBitmap*& kept = fBackdrops[current_workspace()];
		delete kept;
		kept = backdrop;
		fBackdrop = backdrop;
		fBackdropWorkspace = current_workspace();
	} else
		delete backdrop;
	window->Show();
}


rgb_color
TopBarView::_TextOnDesktop(rgb_color panel) const
{
	uint32 red = 0, green = 0, blue = 0;
	int32 count = 0;
	const uint8* bits = static_cast<const uint8*>(fBackdrop->Bits());
	int32 rowBytes = fBackdrop->BytesPerRow();
	int32 height = static_cast<int32>(fBackdrop->Bounds().Height()) + 1;
	int32 width = static_cast<int32>(fBackdrop->Bounds().Width()) + 1;
	for (int32 y = 0; y < height; y += 3) {
		for (int32 x = 0; x < width; x += 8) {
			const uint8* pixel = bits + y * rowBytes + x * 4;
			blue += pixel[0];
			green += pixel[1];
			red += pixel[2];
			count++;
		}
	}
	if (count == 0)
		return ui_color(B_PANEL_TEXT_COLOR);
	float cover = panel.alpha / 255.0f;
	float brightness = (0.299f * red + 0.587f * green + 0.114f * blue) / count;
	float panelBrightness = 0.299f * panel.red + 0.587f * panel.green + 0.114f * panel.blue;
	brightness = brightness * (1 - cover) + panelBrightness * cover;
	return brightness < 140 ? make_color(245, 245, 233) : make_color(29, 32, 39);
}


BString
TopBarView::_ClockText() const
{
	bool twentyFour = fSettings.GetBool("clock24", true);
	BString format = fSettings.GetBool("clockDate", true) ? "%a %e %b  " : "%a  ";
	if (twentyFour)
		format << (fSettings.GetBool("clockSeconds", false) ? "%H:%M:%S" : "%H:%M");
	else
		format << (fSettings.GetBool("clockSeconds", false) ? "%l:%M:%S %p" : "%l:%M %p");
	time_t now = time(NULL);
	struct tm* local = localtime(&now);
	char buffer[64];
	strftime(buffer, sizeof(buffer), format.String(), local);
	return BString(buffer);
}


bool
TopBarView::_UpdateBluetooth()
{
	BluetoothStatus status = ReadBluetoothStatus();
	bool changed = status.present != fBluetooth.present
		|| status.connected != fBluetooth.connected;
	fBluetooth = status;
	return changed;
}


bool
TopBarView::_UpdateNetwork()
{
	NetworkStatus status = ReadNetworkStatus();
	bool changed = status.known != fNetwork.known || status.connected != fNetwork.connected
		|| status.wireless != fNetwork.wireless || status.signal != fNetwork.signal
		|| status.name != fNetwork.name || status.address != fNetwork.address;
	fNetwork = status;
	return changed;
}


bool
TopBarView::_UpdatePrinters()
{
	std::vector<PrinterEntry> printers;
	ReadPrinters(printers);
	PrinterStatus status = PrinterStatusFor(printers);
	bool changed = status.count != fPrinters.count || status.waiting != fPrinters.waiting
		|| status.failed != fPrinters.failed;
	fPrinters = status;
	return changed;
}


bool
TopBarView::_Shown(const char* key) const
{
	BString name = "show";
	name << key;
	return fSettings.GetBool(name.String(), true);
}


bool
TopBarView::_UpdateExtras()
{
	bool changed = false;
	int32 cpu = fLoad.CpuPercent();
	int32 memory = fLoad.MemoryPercent();
	fLoad.Sample();
	if (std::abs(fLoad.CpuPercent() - cpu) >= 2 || fLoad.MemoryPercent() != memory)
		changed = true;

	BPath settings;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &settings) == B_OK) {
		settings.Append("Key_map");
		time_t modified = 0;
		BEntry(settings.Path()).GetModificationTime(&modified);
		if (modified != fKeymapModified || fKeymapName.Length() == 0) {
			fKeymapModified = modified;
			BString name = CurrentKeymapName();
			if (name != fKeymapName) {
				fKeymapName = name;
				changed = true;
			}
		}
	}

	BString playing;
	fPlayerTeam = be_roster->TeamFor("application/x-vnd.Haiku-MediaPlayer");
	if (fPlayerTeam >= 0) {
		std::vector<WindowEntry> windows = ListWindows(be_app->Team());
		for (size_t i = 0; i < windows.size(); i++) {
			// the player's windows carry the file name while a file is open
			if (windows[i].team == fPlayerTeam && windows[i].name != "MediaPlayer") {
				playing = windows[i].name;
				break;
			}
		}
	}
	if (playing != fNowPlaying) {
		fNowPlaying = playing;
		changed = true;
	}
	return changed;
}


bool
TopBarView::_UpdatePower()
{
	BatteryStatus battery = fBatterySampler.Status();
	int32 level = fMixer.Level();
	bool muted = fMixer.IsMuted();
	bool changed = battery.present != fBattery.present || battery.percent != fBattery.percent
		|| battery.charging != fBattery.charging || level != fVolumeLevel || muted != fMuted;
	fBattery = battery;
	fVolumeLevel = level;
	fMuted = muted;
	return changed;
}


void
TopBarView::_StartUpdateCheck()
{
	fNextUpdateCheck = system_time() + kUpdateCheckInterval;
	if (fUpdateChecking)
		return;
	fUpdateChecking = true;
	BMessenger* target = new BMessenger(this);
	thread_id thread = spawn_thread(UpdateCheckThread, "updates", B_LOW_PRIORITY, target);
	if (thread < 0) {
		delete target;
		fUpdateChecking = false;
		return;
	}
	resume_thread(thread);
}


bool
TopBarView::_UpdateCountChanged()
{
	int32 count = LoadUpdateCount();
	if (count == fUpdateCount)
		return false;
	fUpdateCount = count;
	return true;
}
