/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef TOP_BAR_VIEW_H
#define TOP_BAR_VIEW_H


#include <map>

#include <Bitmap.h>
#include <GraphicsDefs.h>
#include <Menu.h>
#include <MenuItem.h>
#include <Message.h>
#include <OS.h>
#include <PopUpMenu.h>
#include <String.h>
#include <SupportDefs.h>
#include <View.h>

#include "BluetoothPopover.h"

#include "BatterySampler.h"
#include "DockWindows.h"
#include "LoadMeter.h"
#include "MixerVolume.h"
#include "NetworkStatus.h"
#include "NocturneSettings.h"
#include "NocturneWeather.h"
#include "PrinterEntry.h"


class TopBarView : public BView {
public:
	TopBarView(BRect frame);
	virtual ~TopBarView();
	virtual void AttachedToWindow();
	virtual void DetachedFromWindow();
	virtual void Pulse();
	virtual void MessageReceived(BMessage* message);
	virtual void Draw(BRect);
	virtual void MouseMoved(BPoint where, uint32, const BMessage*);
	virtual void MouseDown(BPoint where);

private:
	int32 _WorkspaceAt(BPoint where) const;
	int32 _ReadTransparency() const;
	time_t _SettingsTime() const;
	// The copy of the desktop is taken a moment after the reason for it, so the wallpaper has
	// been painted again by then.
	void _WantCapture(bigtime_t delay = 1500000);
	// app_server has no transparency between windows, so the bar copies the pixels behind it:
	// it hides for an instant, reads the screen and shows again.
	void _Capture();
	// The copies are kept for each desktop, so that moving to one the bar has seen shows its
	// wallpaper at once. The new desktop is looked at again for the case that it has changed.
	void _WorkspaceChanged();
	void _ForgetBackdrops();
	// The text color that reads on what is behind the bar: the average brightness of the copy,
	// mixed with the panel color by the part of the bar that is not transparent.
	rgb_color _TextOnDesktop(rgb_color panel) const;
	BString _ClockText() const;
	// Whether an adapter exists and how many devices are connected. The bar shows the glyph only
	// with an adapter.
	bool _UpdateBluetooth();
	bool _UpdateNetwork();
	// How many printers are set up and what is in their queues.
	bool _UpdatePrinters();
	bool _Shown(const char* key) const;
	// "Show in the bar": one marked entry per item, saved in the top bar settings.
	void _AddItemsMenu(BMenu* menu);
	// Returns true when the menu choice was one of the "Show in the bar" entries.
	bool _HandleToggle(BMenuItem* chosen);
	void _ShowItemsMenu(BPoint where);
	BString _WorkspaceTip(int32 workspace) const;
	BMenuItem* _WindowItem(const WindowEntry& window);
	// The windows of the active app first, then the other apps, each with its windows.
	void _ShowWindowMenu();
	void _ShowKeymapMenu();
	void _ShowCaptureMenu();
	// The load meter opens Nocturne Vitals, Nocturne's resource monitor, in place of the stock
	// ActivityMonitor (which stays installed).
	void _OpenVitals();
	// Load, key map and now playing change without notifications, so they are polled.
	bool _UpdateExtras();
	// battery charge, volume and mute change without any notification
	bool _UpdatePower();
	void _ShowBatteryMenu();
	void _ShowVolumePanel();
	void _ShowClockMenu();
	// The network widget opens a small panel with the connection and the Wi-Fi networks; its
	// button opens Nocturne Network, which replaces Haiku's Network preferences.
	void _OpenUpdates();
	void _OpenKeymap();
	void _StartUpdateCheck();
	// The Updates app and the check above both save their answer; the bar follows the file.
	bool _UpdateCountChanged();
	void _OpenNetwork();
	void _OpenBluetooth();
	void _OpenPrinters();
	void _ShowWorkspaceMenu(BPoint where);
	// The weather files are read again when either changed, for example from Nocturne Settings.
	bool _WeatherFilesChanged();
	time_t _FileTime(const char* component) const;
	void _LoadWeather();
	void _StartWeather(bool force);
	void _ShowWeatherMenu();
	BMenuItem* _Go(BPopUpMenu* menu, BRect anchor);

	int32 fHover;
	float fWorkspacesLeft;
	BRect fClockRect;
	BRect fNetworkRect;
	BRect fBluetoothRect;
	BRect fPrinterRect;
	BRect fUpdatesRect;
	int32 fUpdateCount;
	bool fUpdateChecking;
	bigtime_t fNextUpdateCheck;
	BRect fBatteryRect;
	BRect fVolumeRect;
	BRect fCaptureRect;
	BRect fAppNameRect;
	BRect fNowPlayingRect;
	BRect fKeyboardRect;
	BRect fKeyboardIconRect;
	BRect fMeterRect;
	BRect fWeatherRect;
	bool fWeatherFetching;
	BString fWeatherError;
	time_t fWeatherStamp;
	Nocturne::WeatherNow fWeather;
	Nocturne::Settings fWeatherConfig;
	int32 fLastWorkspace;
	int32 fLastWorkspaceCount;
	int32 fPulses;
	BString fClockText;
	NetworkStatus fNetwork;
	BluetoothStatus fBluetooth;
	PrinterStatus fPrinters;
	BatteryStatus fBattery;
	BatterySampler fBatterySampler;
	BString fKeymapName;
	time_t fKeymapModified;
	BString fNowPlaying;
	team_id fPlayerTeam;
	LoadMeter fLoad;
	MixerVolume fMixer;
	int32 fVolumeLevel;
	bool fMuted;
	Nocturne::Settings fSettings;
	BBitmap* fBackdrop;
		// one of fBackdrops, not owned
	std::map<int32, BBitmap*> fBackdrops;
	int32 fBackdropWorkspace;
	int32 fTransparency;
	bigtime_t fCaptureAt;
	bool fSaverShown;
	bigtime_t fCaptureAgainAt;
	time_t fSettingsTime;
};


#endif	// TOP_BAR_VIEW_H
