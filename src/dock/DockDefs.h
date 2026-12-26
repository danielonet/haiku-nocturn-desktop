/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef DOCK_DEFS_H
#define DOCK_DEFS_H


#include <DeskbarPrivate.h>
#include <OS.h>
#include <SupportDefs.h>


// The dock answers as the Deskbar: Tracker and BWindow::Zoom ask the application with this
// signature for the Deskbar frame and location, so desktop icons and zoomed windows stay
// clear of the top bar. Only one of the two runs at a time.
static const char* const kSignature = kDeskbarSignature;
static const char* const kLauncherSignature = "application/x-vnd.Nocturne-Launcher";
static const char* const kWeatherAppSignature = "application/x-vnd.przemub.Weather";
static const char* const kSettingsSignature = "application/x-vnd.Nocturne-Settings";
static const char* const kTrackerSignature = "application/x-vnd.Be-TRAK";
static const char* const kFirefoxSignature = "application/x-vnd.Mozilla-Firefox";
static const char* const kWebPositiveSignature = "application/x-vnd.Haiku-WebPositive";
// The pinned item for the web browser: Firefox when it is installed, else Haiku's WebPositive.
// It is looked up each time the dock is built, so installing Firefox changes the tile.
static const char* const kBrowserKey = "browser";
static const char* const kCalculatorSignature = "application/x-vnd.Nocturne-Calculator";
static const char* const kPlayerSignature = "application/x-vnd.Nocturne-Player";
static const float kGap = 6;
static const float kWorkspaceWidth = 24, kWorkspaceHeight = 16, kWorkspacePitch = 28;
	// the boxes of the workspace switcher in the top bar
static const int32 kMaxTiles = 15;
	// the most the dock shows at once, with the start button; more tiles scroll with the wheel,
	// or with the pointer resting at an end of the dock
static const bigtime_t kDoubleClickWindow = 600000; // two clicks this close are a double click
static const bigtime_t kMoveTimeout = 1000000; // how long a window is given to answer
static const bigtime_t kWatchInterval = 500000; // how often the window list is checked
static const float kHiddenStrip = 4; // what shows of a hidden dock, to reach it with the mouse
static const float kHandleLeft = 8, kHandleWidth = 10, kStartLeft = 24;
static const float kCornerRadius = 14;
static const float kBarPadding = 8; // between the tiles and the edge of the bar
static const float kBarGap = 9; // between the bar and the bottom of the screen
static const int32 kTileInset = 3;
// the fisheye needs icons at least this big, and keeps this much of the bar's height free
static const int32 kMagnifyMinimum = 24;
static const float kMagnifyMargin = 2;
static const bigtime_t kMagnifyInterval = 16000;
// the pointer at an end of the dock scrolls the tiles: how often that is looked at, how many looks
// the pointer must rest there before the first step, and how many looks lie between steps
static const bigtime_t kEdgeInterval = 100000;
static const bigtime_t kLaunchTickInterval = 60000; // how often the tile of a starting app blinks
static const int32 kEdgeFirstTicks = 4;
static const int32 kEdgeStepTicks = 2;
// how far in from the end of the tiles the scrolling zone reaches
static const float kEdgeZone = 18;
	// between a tile and its icon; icons are drawn at their own size, never scaled

enum {
	kMsgClock = 'clck',
	kMsgRefresh = 'rfrs',
	kDockMsgOpenItem = 'dkop',
	kDockMsgPinItem = 'dkpn',
	kDockMsgRemoveItem = 'dkrm',
	kDockMsgMoveLeft = 'dkml',
	kDockMsgMoveRight = 'dkmr',
	kDockMsgQuitApp = 'dkqt',
	kDockMsgMoveToDesktop = 'dkwk',
	kDockMsgAddItem = 'dkad',
	kDockMsgItemsChosen = 'dkrf',
	kDockMsgMoveTile = 'dkmv',
	kDockMsgCaptureCorners = 'dcap',
	kDockMsgWatchWindows = 'dwch',
	kDockMsgMinimizeWindow = 'dkmn',
	kDockMsgSetSize = 'dksz',
	kDockMsgToggleAutoHide = 'dkah',
	kDockMsgToggleCoverHide = 'dkch',
	kDockMsgToggleMagnify = 'dkmg',
	kDockMsgMagnifyTick = 'dkmt',
	kDockMsgEdgeTick = 'dked',
	kDockMsgLaunchTick = 'dklt',
	kDockMsgLaunchDone = 'dkld'
};
static const bigtime_t kBatterySampleInterval = 60000000;
static const bigtime_t kBatterySlowReading = 100000;
static const uint32 kTopBarMsgToggle = 'tbtg';
static const uint32 kTopBarMsgWeather = 'twth';
static const uint32 kTopBarMsgWeatherRefresh = 'twrf';
static const uint32 kTopBarMsgUpdates = 'tupd';
static const uint32 kTopBarMsgWeatherSettings = 'twst';
static const uint32 kTopBarMsgWeatherForecast = 'twfc';
static const uint32 kTopBarMsgWeatherUnits = 'twun';
static const int32 kWeatherPulseInterval = 20;
	// seconds between looks at the weather settings; the answer itself is fetched every
	// refresh minutes only
static const uint32 kTopBarMsgWindow = 'twin';
static const uint32 kTopBarMsgKeymap = 'tkmp';
static const uint32 kTopBarMsgCapture = 'tacp';
static const uint32 kTopBarMsgWorkspace = 'twsp';
static const uint32 kTopBarMsgPowerStatus = 'tbps';
static const int32 kExtrasPulseInterval = 3;
static const uint32 kTopBarMsgClock24 = 'tc24';
static const uint32 kTopBarMsgClock12 = 'tc12';
static const uint32 kTopBarMsgClockDate = 'tcdt';
static const uint32 kTopBarMsgClockSeconds = 'tcsc';
static const uint32 kTopBarMsgTimePrefs = 'ttpr';
static const uint32 kTopBarMsgAddWorkspace = 'twad';
static const uint32 kTopBarMsgRemoveWorkspace = 'twrm';
static const uint32 kTopBarMsgWorkspacePrefs = 'twpr';
static const int32 kMaxWorkspaces = 32;
static const int32 kNetworkPulseInterval = 5;
static const int32 kPowerPulseInterval = 3;
// the first look for updates comes two minutes after the bar starts, then every six hours
static const bigtime_t kFirstUpdateCheck = 120000000LL;
static const bigtime_t kUpdateCheckInterval = 6 * 3600 * 1000000LL;
static const float kTopBarHeight = 30;
static const bigtime_t kGuardInterval = 400000;
static const uint32 kMsgGuardWindows = 'guwd';
static const int32 kLookCheckInterval = 12;
// Tracker draws its own Trash icon when the Trash fills or empties; this puts ours back
static const int32 kTrashCheckInterval = 5;


#endif	// DOCK_DEFS_H
