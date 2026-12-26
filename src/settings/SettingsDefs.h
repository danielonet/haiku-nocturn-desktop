/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef SETTINGS_DEFS_H
#define SETTINGS_DEFS_H


#include <SupportDefs.h>


static const char* const kDockSignature = "application/x-vnd.Be-TSKB";
static const char* const kLauncherSignature = "application/x-vnd.Nocturne-Launcher";
extern const char* const kSignature;

static const int32 kInstallRows = 5;
static const int32 kDesktops = 4;

// What the button of the row being installed says; it opens the Details window.
static const char* const kInstallingLabel = "Installing - more details";


enum {
	kMsgPage = 'page',
	kMsgSearch = 'srch',
	kMsgPalette = 'palt',
	kMsgAppearanceDefaults = 'apdf',
	kMsgApplyAll = 'apal',
	kMsgAccent = 'accn',
	kMsgFontSet = 'fset',
	kMsgNocturneLook = 'nlok',
	kMsgWindowHeader = 'whdr',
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
	kMsgSaverTest = 'stst',
	kMsgTurnOn = 'tnon',
	kMsgDockTransparency = 'dktr',
	kMsgTopBarTransparency = 'tbtr',
	kMsgInstall = 'inst',
	kMsgInstallProgress = 'ipro',
	kMsgInstallDone = 'idon',
	kMsgOptionalChoose = 'opch',
	kMsgOptionalChecked = 'opck',
	kMsgOptionalInstall = 'opin',
	kMsgInstallOptional = 'inop',
	kMsgResetDefaults = 'rdef',
	kMsgResetStock = 'rstk',
	kMsgRemove = 'rmov',
	kMsgWallpaperPick = 'wlpk',
	kMsgWallpaperOther = 'wlot',
	kMsgWallpaperFile = 'wlfl',
	kMsgWallpaperDefault = 'wldf'
};

static const int32 kThemeCount = 4;
static const int32 kLauncherKinds = 6;
static const int32 kPageCount = 8;
extern const char* const kPageNames[kPageCount];
// what else a person may type to find a page
extern const char* const kPageWords[kPageCount];


// As large as the design, but never larger than the screen.


#endif	// SETTINGS_DEFS_H
