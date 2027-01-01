/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "DockView.h"

#include <algorithm>
#include <stdlib.h>
#include <vector>

#include <Alert.h>
#include <AppFileInfo.h>
#include <Application.h>
#include <Bitmap.h>
#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <FilePanel.h>
#include <FindDirectory.h>
#include <Font.h>
#include <GraphicsDefs.h>
#include <InterfaceDefs.h>
#include <List.h>
#include <Menu.h>
#include <MenuItem.h>
#include <Message.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <OS.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <Screen.h>
#include <String.h>
#include <SupportDefs.h>
#include <View.h>
#include <Window.h>
#include <WindowInfo.h>

#include "DockDefs.h"
#include "DockIcons.h"
#include "DockMenu.h"
#include "GlassMenu.h"
#include "NocturneDrawing.h"
#include "NocturneOpen.h"
#include "NocturneSystemIcons.h"
#include "PopupMenuBuilder.h"

using namespace Nocturne;


// Starts the launcher that sits next to the dock. Launching it by signature is not reliable: the
// roster may know no copy, or an old one from a build folder, and then nothing starts.
static void
LaunchLauncher()
{
	app_info dockInfo;
	if (be_app->GetAppInfo(&dockInfo) == B_OK) {
		BEntry dockEntry(&dockInfo.ref);
		BEntry folder;
		if (dockEntry.GetParent(&folder) == B_OK) {
			BPath path;
			if (folder.GetPath(&path) == B_OK && path.Append("NocturneLauncher") == B_OK) {
				entry_ref launcherRef;
				if (get_ref_for_path(path.Path(), &launcherRef) == B_OK
					&& be_roster->Launch(&launcherRef) == B_OK)
					return;
			}
		}
	}
	be_roster->Launch(kLauncherSignature);
}


void
DockView::FrameResized(float, float)
{
	Invalidate();
}


DockView::DockView()
	:
	BView(BRect(0, 0, 400, 66), "dock", B_FOLLOW_ALL, B_WILL_DRAW),
	fHover(-1),
	fPressedTile(-1),
	fDragging(false),
	fDropIndex(-1),
	fAddPanel(NULL),
	fCornersWanted(true),
	fBackdrop(NULL),
	fTransparency(0),
	fSettings("dock"),
	fScroll(2),
	fOverflow(false),
	fMoreBefore(false),
	fMoreAfter(false),
	fContentRight(0),
	fSlack(0),
	fLastShown(-1),
	fMagnify(true),
	fMagnifyOn(false),
	fMagnet(-1),
	fEdgeRunner(NULL),
	fEdgeDirection(0),
	fEdgeTicks(0),
	fMagnifyRunner(NULL),
	fLaunchRunner(NULL),
	fMagnifyTime(0),
	fHandleRect(kHandleLeft, 14, kHandleLeft + kHandleWidth - 1, 51),
	fMovingHandle(false),
	fGrabX(0),
	fOffset(0),
	fWatcher(NULL),
	fTile(40),
	fAutoHide(false),
	fCoverHide(true),
	fHidden(false),
	fOutsideTicks(0),
	fSettingsTime(0),
	fLastClickRunning(false),
	fLastClickTime(0)
{
	for (int32 i = 0; i < 4; i++)
		fCorners[i] = NULL;
	SetViewUIColor(B_MENU_BACKGROUND_COLOR);
}


DockView::~DockView()
{
	_ClearIconSizes();
	delete fMagnifyRunner;
	delete fLaunchRunner;
	delete fEdgeRunner;
	for (size_t i = 0; i < fTiles.size(); i++)
		delete fTiles[i].icon;
	for (int32 i = 0; i < 4; i++)
		delete fCorners[i];
	delete fBackdrop;
	delete fAddPanel;
	delete fWatcher;
}


void
DockView::AttachedToWindow()
{
	be_roster->StartWatching(BMessenger(this));
	Rebuild();
	// closing a window sends the dock no message, so the window list is checked now and then
	fWatcher = new BMessageRunner(
		BMessenger(this), new BMessage(kDockMsgWatchWindows), kWatchInterval);
}


// The pinned items are saved as "items=app:<signature>|path:<folder or file>|..." in the dock
// settings. Older settings had "pinned=<signature>,<signature>" and no folders.
void
DockView::LoadItems()
{
	fSettings.Load();
	fItems.clear();

	BString items = fSettings.Get("items", "");
	if (items.Length() == 0) {
		BString pinned = fSettings.Get("pinned",
				"application/x-vnd.Nocturne-Settings");
		BPath downloads;
		find_directory(B_USER_DIRECTORY, &downloads);
		downloads.Append("Downloads");
		// a fresh Haiku install has no Downloads folder
		create_directory(downloads.Path(), 0755);

		items = "";
		int32 position = 0;
		while (position <= pinned.Length()) {
			int32 comma = pinned.FindFirst(',', position);
			if (comma < 0)
				comma = pinned.Length();
			BString signature;
			pinned.CopyInto(signature, position, comma - position);
			signature.Trim();
			if (signature.Length() > 0) {
				if (items.Length() > 0)
					items << "|";
				items << "app:" << signature;
			}
			position = comma + 1;
		}
		items << "|path:" << downloads.Path();
	}

	int32 position = 0;
	while (position <= items.Length()) {
		int32 bar = items.FindFirst('|', position);
		if (bar < 0)
			bar = items.Length();
		BString entry;
		items.CopyInto(entry, position, bar - position);
		entry.Trim();
		position = bar + 1;

		DockItem item;
		if (entry.StartsWith("app:")) {
			item.isApp = true;
			entry.CopyInto(item.key, 4, entry.Length() - 4);
		} else if (entry.StartsWith("path:")) {
			item.isApp = false;
			entry.CopyInto(item.key, 5, entry.Length() - 5);
		} else
			continue;
		if (item.key.Length() > 0 && static_cast<int32>(fItems.size()) < kMaxTiles - 1)
			fItems.push_back(item);
	}

	// "seeded" says how far the list got. Level 5 keeps only Nocturne Settings and the Downloads
	// folder: an older dock had more pinned apps, the Trash and, at some point, HaikuDepot.
	// Level 6 adds the web browser after Settings, level 7 adds the Calculator after the browser
	// and level 8 adds the Player after the Calculator. Each step runs once, so anything the user
	// pins or removes afterwards stays.
	static const int32 kSeededLevel = 8;

	int32 seededLevel = atoi(fSettings.Get("seeded", "0").String());
	if (seededLevel < kSeededLevel) {
		if (seededLevel < 5) {
			BPath downloads;
			find_directory(B_USER_DIRECTORY, &downloads);
			downloads.Append("Downloads");
			create_directory(downloads.Path(), 0755);

			fItems.clear();
			DockItem settings;
			settings.isApp = true;
			settings.key = kSettingsSignature;
			fItems.push_back(settings);
			DockItem folder;
			folder.isApp = false;
			folder.key = downloads.Path();
			fItems.push_back(folder);
		}

		bool hasBrowser = false;
		size_t afterSettings = 0;
		for (size_t i = 0; i < fItems.size(); i++) {
			if (fItems[i].isApp && fItems[i].key == kSettingsSignature)
				afterSettings = i + 1;
			if (fItems[i].isApp && (fItems[i].key == kBrowserKey
					|| fItems[i].key == kFirefoxSignature
					|| fItems[i].key == kWebPositiveSignature))
				hasBrowser = true;
		}
		if (!hasBrowser) {
			DockItem browser;
			browser.isApp = true;
			browser.key = kBrowserKey;
			fItems.insert(fItems.begin() + afterSettings, browser);
		}

		bool hasCalculator = false;
		size_t afterBrowser = 0;
		for (size_t i = 0; i < fItems.size(); i++) {
			if (fItems[i].isApp && fItems[i].key == kCalculatorSignature)
				hasCalculator = true;
			if (fItems[i].isApp && fItems[i].key == kBrowserKey)
				afterBrowser = i + 1;
		}
		if (!hasCalculator && seededLevel < 7) {
			DockItem calculator;
			calculator.isApp = true;
			calculator.key = kCalculatorSignature;
			if (afterBrowser == 0)
				afterBrowser = afterSettings + 1;
			fItems.insert(fItems.begin() + std::min(afterBrowser, fItems.size()), calculator);
		}

		bool hasPlayer = false;
		size_t afterCalculator = 0;
		for (size_t i = 0; i < fItems.size(); i++) {
			if (fItems[i].isApp && fItems[i].key == kPlayerSignature)
				hasPlayer = true;
			if (fItems[i].isApp && fItems[i].key == kCalculatorSignature)
				afterCalculator = i + 1;
		}
		if (!hasPlayer && seededLevel < 8) {
			DockItem player;
			player.isApp = true;
			player.key = kPlayerSignature;
			if (afterCalculator == 0)
				afterCalculator = afterSettings + 1;
			fItems.insert(fItems.begin() + std::min(afterCalculator, fItems.size()), player);
		}

		BString level;
		level << kSeededLevel;
		fSettings.Set("seeded", level.String());
		SaveItems();
	}
	fOffset = fSettings.GetInt("offset", 0);
	// icons of 16, 24, 32 and 40 pixels with a tile inset around them, smallest first; icons
	// are drawn at exactly their size, since scaling blurs them; "tiny" is what small used
	// to be called
	BString size = fSettings.Get("size", "small");
	if (size == "mini")
		fTile = 16 + 2 * kTileInset;
	else if (size == "tiny" || size == "small")
		fTile = 24 + 2 * kTileInset;
	else if (size == "medium")
		fTile = 32 + 2 * kTileInset;
	else
		fTile = 40 + 2 * kTileInset;
	fAutoHide = fSettings.GetBool("autohide", false);
	fCoverHide = fSettings.GetBool("coverhide", true);
	fMagnify = fSettings.GetBool("magnify", true);
	fMagnifyOn = fMagnify && static_cast<int32>(fTile) - 2 * kTileInset >= kMagnifyMinimum;
	// how much of what is behind the bar shows through, in percent; app_server has no alpha
	// between windows, so the bar is drawn over a copy of the desktop taken behind it
	int32 transparency = std::max<int32>(0,
		std::min<int32>(80, fSettings.GetInt("transparency", 60)));
	if (transparency != fTransparency) {
		fTransparency = transparency;
		fCornersWanted = true;
	}
	if (!fAutoHide && !fCoverHide)
		fHidden = false;
	fSettingsTime = _SettingsTime();
}


time_t
DockView::_SettingsTime() const
{
	struct stat status;
	if (stat(fSettings.Path(), &status) != 0)
		return 0;
	return status.st_mtime;
}


void
DockView::SaveItems()
{
	BString items;
	for (size_t i = 0; i < fItems.size(); i++) {
		if (i > 0)
			items << "|";
		items << (fItems[i].isApp ? "app:" : "path:") << fItems[i].key;
	}
	fSettings.Set("items", items.String());
	fSettings.Save();
}


bool
DockView::AddItem(const DockItem& item, int32 position)
{
	for (size_t i = 0; i < fItems.size(); i++) {
		if (fItems[i].isApp == item.isApp && fItems[i].key == item.key)
			return true; // already there
	}
	if (static_cast<int32>(fItems.size()) >= kMaxTiles - 1) {
		BAlert* alert = new BAlert("Dock is full",
			"The dock is full (15 items, with the start button). Remove an item before adding "
			"another one.",
			"OK", NULL, NULL, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
		// the dock floats above normal windows, so the alert must be above it
		alert->SetFeel(B_MODAL_ALL_WINDOW_FEEL);
		alert->CenterOnScreen();
		alert->Go(NULL);
		return false;
	}
	if (position < 0 || position > static_cast<int32>(fItems.size()))
		position = static_cast<int32>(fItems.size());
	fItems.insert(fItems.begin() + position, item);
	SaveItems();
	Rebuild();
	return true;
}


bool
DockView::AddRef(const entry_ref& ref, int32 position)
{
	DockItem item;
	BFile file(&ref, B_READ_ONLY);
	char signature[B_MIME_TYPE_LENGTH];
	signature[0] = '\0';
	if (file.InitCheck() == B_OK) {
		BAppFileInfo appInfo(&file);
		if (appInfo.GetSignature(signature) != B_OK)
			signature[0] = '\0';
	}
	if (signature[0] != '\0') {
		item.isApp = true;
		item.key = signature;
	} else {
		BPath path(&ref);
		item.isApp = false;
		item.key = path.Path();
	}
	return AddItem(item, position);
}


void
DockView::RemoveItem(int32 itemIndex)
{
	if (itemIndex < 0 || itemIndex >= static_cast<int32>(fItems.size()))
		return;
	fItems.erase(fItems.begin() + itemIndex);
	SaveItems();
	Rebuild();
}


void
DockView::MoveItem(int32 from, int32 to)
{
	int32 count = static_cast<int32>(fItems.size());
	if (from < 0 || from >= count || to < 0 || to > count)
		return;
	DockItem item = fItems[from];
	fItems.erase(fItems.begin() + from);
	if (to > from)
		to--;
	fItems.insert(fItems.begin() + to, item);
	SaveItems();
	Rebuild();
}


void
DockView::Rebuild()
{
	_ClearIconSizes();
	for (size_t i = 0; i < fTiles.size(); i++)
		delete fTiles[i].icon;
	fTiles.clear();
	LoadItems();

	// the start button can not be removed or moved, so the dock is never empty
	Tile start;
	start.label = "Start";
	start.icon = NULL;
	start.running = start.active = false;
	start.isStart = true;
	start.separator = false;
	start.itemIndex = -1;
	start.unread = 0;
	start.windowToken = -1;
	start.minimized = false;
	start.team = -1;
	fTiles.push_back(start);
	Tile separator = start;
	separator.isStart = false;
	separator.separator = true;
	fTiles.push_back(separator);
	// the start tile is the leaf button of the Deskbar; the launcher's own icon is the fallback
	// the running launcher is the one to ask: a search by signature may find an older copy
	app_info launcherInfo;
	entry_ref launcherRef;
	if (be_roster->GetAppInfo(kLauncherSignature, &launcherInfo) == B_OK)
		launcherRef = launcherInfo.ref;
	int32 iconSize = static_cast<int32>(fTile) - 2 * kTileInset;
	if (launcherRef.name == NULL)
		be_roster->FindApp(kLauncherSignature, &launcherRef);
	fTiles[0].iconKind = kIconDeskbar;
	fTiles[0].iconRef = launcherRef;
	fTiles[0].icon = _RenderIcon(fTiles[0], iconSize);

	app_info active;
	be_roster->GetActiveAppInfo(&active);

	// the open windows; the ones that belong to a pinned item show on its tile, not on a tile of
	// their own
	// of this desktop only: the dock of each desktop lists the apps that are open there
	std::vector<WindowEntry> allWindows = ListWindows(be_app->Team());
	fWindowSignature = WindowSignature(allWindows);
	std::vector<WindowEntry> windows = WindowsOnDesktop(allWindows);
	std::vector<bool> onPinnedTile(windows.size(), false);

	// the pinned items, in the order the user chose
	std::vector<BString> pinnedSignatures;
	BPath downloadsPath;
	find_directory(B_USER_DIRECTORY, &downloadsPath);
	downloadsPath.Append("Downloads");
	for (size_t i = 0; i < fItems.size(); i++) {
		entry_ref ref;
		Tile tile;
		tile.icon = NULL;
		tile.running = tile.active = false;
		tile.isStart = tile.separator = false;
		tile.itemIndex = static_cast<int32>(i);
		tile.unread = 0;
		tile.windowToken = -1;
		tile.minimized = false;
		tile.team = -1;
		if (fItems[i].isApp) {
			BString signature = fItems[i].key == kBrowserKey ? BrowserSignature() : fItems[i].key;
			pinnedSignatures.push_back(signature);
			if (be_roster->FindApp(signature.String(), &ref) != B_OK)
				continue;
			tile.label = ref.name;
			tile.signature = signature;
			// the launcher always runs, hidden, so its tile shows nothing
			tile.running = signature != kLauncherSignature
				&& be_roster->IsRunning(signature.String());
			// an app that has windows, but none on this desktop, is not open here
			if (tile.running && HasWindowOf(allWindows, signature)
				&& !HasWindowOf(windows, signature))
				tile.running = false;
			tile.active = tile.running && signature == active.signature;
			_TakeWindows(tile, windows, onPinnedTile, signature);
		} else {
			if (get_ref_for_path(fItems[i].key.String(), &ref) != B_OK || !BEntry(&ref).Exists())
				continue;
			tile.label = ref.name;
			tile.path = fItems[i].key;
			BPath trash;
			find_directory(B_TRASH_DIRECTORY, &trash);
			if (fItems[i].key == trash.Path())
				tile.label = "Trash";
			// a folder that is open in Tracker counts as running
			_TakeWindows(tile, windows, onPinnedTile, kTrackerSignature, tile.label.String());
		}
		tile.iconKind = kIconRef;
		tile.iconRef = ref;
		if (!fItems[i].isApp && fItems[i].key == downloadsPath.Path())
			tile.iconKind = kIconDownloads;
		tile.icon = _RenderIcon(tile, iconSize);
		fTiles.push_back(tile);
	}

	// the other open windows come after the pinned items, then the running apps that have none
	bool separated = false;
	for (size_t i = 0; i < windows.size(); i++) {
		if (onPinnedTile[i] || !HasOwnTile(windows, i))
			continue;
		app_info info;
		bool hasInfo = be_roster->GetRunningAppInfo(windows[i].team, &info) == B_OK;

		if (!separated) {
			fTiles.push_back(separator);
			separated = true;
		}
		Tile tile = separator;
		tile.separator = false;
		tile.label = windows[i].name;
		tile.running = true;
		tile.windowToken = windows[i].token;
		tile.minimized = windows[i].minimized;
		tile.team = windows[i].team;
		if (hasInfo) {
			tile.signature = info.signature;
			tile.iconKind = tile.signature == kTrackerSignature ? kIconFolder : kIconRef;
			tile.iconRef = info.ref;
			tile.icon = _RenderIcon(tile, iconSize);
			tile.active = info.team == active.team;
		}
		fTiles.push_back(tile);
	}

	BList teams;
	be_roster->GetAppList(&teams);
	std::vector<BString> listed;
	for (int32 i = 0; i < teams.CountItems(); i++) {
		team_id team = static_cast<team_id>(reinterpret_cast<addr_t>(teams.ItemAt(i)));
		app_info info;
		if (be_roster->GetRunningAppInfo(team, &info) != B_OK)
			continue;
		if ((info.flags & B_BACKGROUND_APP) != 0)
			continue;
		BString signature(info.signature);
		// Tracker has no tile of its own, only its windows do, and the launcher is the start tile
		if (signature.Length() == 0 || signature == kSignature || signature == kTrackerSignature
			|| signature == kLauncherSignature)
			continue;
		bool known = false;
		// an app with windows on another desktop has no tile here; one without any window shows
		// on every desktop, as it has no desktop to be on
		for (size_t k = 0; k < allWindows.size(); k++)
			known = known || allWindows[k].team == team;
		for (size_t k = 0; k < listed.size(); k++)
			known = known || listed[k] == signature;
		for (size_t k = 0; k < pinnedSignatures.size(); k++)
			known = known || pinnedSignatures[k] == signature;
		if (known)
			continue;
		listed.push_back(signature);

		if (!separated) {
			fTiles.push_back(separator);
			separated = true;
		}
		Tile tile = separator;
		tile.separator = false;
		tile.label = info.ref.name;
		tile.signature = signature;
		tile.iconKind = kIconRef;
		tile.iconRef = info.ref;
		tile.icon = _RenderIcon(tile, iconSize);
		tile.running = true;
		tile.active = team == active.team;
		fTiles.push_back(tile);
	}

	_Layout();
	_Place();
}


// Gives a pinned tile the windows that are its own: those of the app with the signature, or when
// a title is given only the one with that title. The tile brings the first one that is not
// minimized to the front.
void
DockView::_TakeWindows(Tile& tile, const std::vector<WindowEntry>& windows,
	std::vector<bool>& taken, const BString& signature, const char* title)
{
	for (size_t i = 0; i < windows.size(); i++) {
		app_info info;
		if (be_roster->GetRunningAppInfo(windows[i].team, &info) != B_OK
			|| signature != info.signature
			|| (title != NULL && windows[i].name != title))
			continue;
		taken[i] = true;
		tile.running = true;
		if (tile.windowToken < 0 || (tile.minimized && !windows[i].minimized)) {
			tile.windowToken = windows[i].token;
			tile.team = windows[i].team;
			tile.minimized = windows[i].minimized;
		}
	}
}


// Which tiles are in sight: the start button always, then as many of the others as the dock
// shows at once, beginning at fScroll.
void
DockView::_Layout()
{
	int32 count = static_cast<int32>(fTiles.size());
	// the bar has room at both ends for the fisheye to grow into, so that it keeps its width
	fSlack = DockMagnifier::SlackFor(_Growth());
	// 14 tiles besides the start button, fewer when a large dock would not fit the screen
	BScreen screen;
	float room = screen.Frame().Width() - 32 - kStartLeft - fSlack - (fTile + kGap) - (1 + kGap)
		- 12 - 12 + kGap;
	const int32 slots = std::max<int32>(4,
		std::min<int32>(kMaxTiles - 1, static_cast<int32>(room / (fTile + kGap))));
	fRects.assign(count, BRect());

	int32 total = 0;
	for (int32 i = 2; i < count; i++) {
		if (!fTiles[i].separator)
			total++;
	}
	fOverflow = total > slots;
	if (!fOverflow)
		fScroll = 2;
	else {
		// the last first tile that still fills the dock
		int32 lastFirst = 2;
		int32 seen = 0;
		for (int32 i = count - 1; i >= 2; i--) {
			if (!fTiles[i].separator)
				seen++;
			if (seen == slots) {
				lastFirst = i;
				break;
			}
		}
		if (fScroll > lastFirst)
			fScroll = lastFirst;
		if (fScroll < 2)
			fScroll = 2;
		while (fScroll < lastFirst && fTiles[fScroll].separator)
			fScroll++;
	}

	fHandleRect = BRect(kHandleLeft, 8 + floorf((fTile - 38) / 2), kHandleLeft + kHandleWidth - 1,
		8 + floorf((fTile - 38) / 2) + 37);
	float x = kStartLeft + fSlack / 2;
	fRects[0] = BRect(x, 8, x + fTile - 1, 8 + fTile - 1);
	x += fTile + kGap;
	fRects[1] = BRect(x, 8, x, 8 + fTile - 1);
	x += 1 + kGap;

	int32 shown = 0;
	fMoreAfter = false;
	for (int32 i = fScroll; i < count; i++) {
		if (fTiles[i].separator) {
			if (shown >= slots) {
				fMoreAfter = true;
				break;
			}
			fRects[i] = BRect(x, 8, x, 8 + fTile - 1);
			x += 1 + kGap;
			continue;
		}
		if (shown >= slots) {
			fMoreAfter = true;
			break;
		}
		fRects[i] = BRect(x, 8, x + fTile - 1, 8 + fTile - 1);
		x += fTile + kGap;
		shown++;
	}
	fMoreBefore = fScroll > 2;
	fContentRight = x - kGap;
	if (fOverflow) {
		// the dock keeps its width while it scrolls, as if one separator was in sight
		fContentRight = kStartLeft + fSlack / 2 + (fTile + kGap) + (1 + kGap)
			+ slots * (fTile + kGap) - kGap + (1 + kGap);
	}

	fLastShown = -1;
	std::vector<MagnifySlot> magnifySlots(count);
	for (int32 i = 0; i < count; i++) {
		MagnifySlot& slot = magnifySlots[i];
		slot.valid = fRects[i].IsValid();
		slot.grows = !fTiles[i].separator;
		slot.left = slot.valid ? fRects[i].left : 0;
		slot.width = slot.valid ? fRects[i].Width() + 1 : 0;
		if (slot.valid)
			fLastShown = i;
	}
	fMagnifier.SetGrowth(_Growth());
	fMagnifier.SetSlots(magnifySlots);
	if (fMagnet >= count || (fMagnet >= 0 && !fRects[fMagnet].IsValid()))
		fMagnet = -1;
	fMagnifier.SetCenter(fMagnet);
	if (!fMagnifier.IsResting() && fMagnifyRunner == NULL && Window() != NULL) {
		BMessage tick(kDockMsgMagnifyTick);
		fMagnifyTime = system_time();
		fMagnifyRunner = new BMessageRunner(BMessenger(this), &tick, kMagnifyInterval);
	}
}


// Puts the window of the dock where it belongs: at the bottom of the screen, in the middle
// unless the user moved it by its handle.
void
DockView::_Place()
{
	if (Window() == NULL)
		return;
	float width = PreferredWidth();
	BScreen screen;
	float left = floorf((screen.Frame().Width() - width) / 2) + fOffset;
	left = std::max(0.0f, std::min(left, screen.Frame().Width() - width));
	float height = fTile + 2 * kBarPadding;
	float top = fHidden ? screen.Frame().Height() - kHiddenStrip
						: screen.Frame().Height() - height - kBarGap;
	BRect frame(left, top, 0, 0);
	frame.right = frame.left + width - 1;
	frame.bottom = frame.top + height - 1;
	if (frame != Window()->Frame()) {
		BRect old = Window()->Frame();
		Window()->ResizeTo(width, height);
		Window()->MoveTo(frame.left, frame.top);
		if (old.Width() != frame.Width() || old.Height() != frame.Height()
			|| old.left != frame.left)
			fCornersWanted = true;
	}
	// the corners of the bar copy what is behind them, see CaptureCorners()
	if (fCornersWanted && !fHidden)
		Window()->PostMessage(kDockMsgCaptureCorners, this);
	Invalidate();
}


// Where a menu of the dock opens: at the pointer's x, with its bottom edge just above the dock.
BPoint
DockView::_MenuPoint(BPoint where) const
{
	return BPoint(ConvertToScreen(where).x, Window()->Frame().top - 6);
}


// The options of the dock, for the menus that show on a right click.
void
DockView::_AddOptions(BMenu* menu)
{
	menu->AddSeparatorItem();
	BMenu* sizes = new BMenu("Size");
	static const char* const kSizeNames[] = {"mini", "small", "medium", "large"};
	static const char* const kSizeLabels[] = {"Mini", "Small", "Medium", "Large"};
	BString current = fSettings.Get("size", "small");
	if (current == "tiny")
		current = "small";
	for (int32 i = 0; i < 4; i++) {
		BMessage* message = new BMessage(kDockMsgSetSize);
		message->AddString("size", kSizeNames[i]);
		BMenuItem* item = new BMenuItem(kSizeLabels[i], message);
		item->SetMarked(current == kSizeNames[i]);
		sizes->AddItem(item);
	}
	menu->AddItem(sizes);
	BMenuItem* hide
		= new BMenuItem("Hide when the mouse leaves", new BMessage(kDockMsgToggleAutoHide));
	hide->SetMarked(fAutoHide);
	menu->AddItem(hide);
	BMenuItem* cover
		= new BMenuItem("Hide when a window covers it", new BMessage(kDockMsgToggleCoverHide));
	cover->SetMarked(fCoverHide);
	menu->AddItem(cover);
	BMenuItem* magnify = new BMenuItem("Magnify icons under the mouse",
		new BMessage(kDockMsgToggleMagnify));
	magnify->SetMarked(fMagnify);
	// the smallest icons are too small to grow
	magnify->SetEnabled(static_cast<int32>(fTile) - 2 * kTileInset >= kMagnifyMinimum);
	menu->AddItem(magnify);
}


bool
DockView::_HandleOption(const BMessage* message)
{
	if (message == NULL)
		return false;
	if (message->what == kDockMsgSetSize) {
		BString size;
		if (message->FindString("size", &size) != B_OK)
			return false;
		fSettings.Load();
		fSettings.Set("size", size.String());
		fSettings.Save();
		Rebuild();
		return true;
	}
	if (message->what == kDockMsgToggleAutoHide) {
		fSettings.Load();
		fSettings.SetBool("autohide", !fSettings.GetBool("autohide", false));
		fSettings.Save();
		Rebuild();
		return true;
	}
	if (message->what == kDockMsgToggleMagnify) {
		fSettings.Load();
		fSettings.SetBool("magnify", !fSettings.GetBool("magnify", true));
		fSettings.Save();
		Rebuild();
		return true;
	}
	if (message->what == kDockMsgToggleCoverHide) {
		fSettings.Load();
		fSettings.SetBool("coverhide", !fSettings.GetBool("coverhide", true));
		fSettings.Save();
		Rebuild();
		return true;
	}
	return false;
}


void
DockView::_SlideTo(float top)
{
	BWindow* window = Window();
	float from = window->Frame().top;
	for (int32 step = 1; step <= 6; step++) {
		window->MoveTo(window->Frame().left, from + (top - from) * step / 6);
		snooze(12000);
	}
}


void
DockView::_SetHidden(bool hidden)
{
	if (fHidden == hidden || Window() == NULL)
		return;
	fHidden = hidden;
	fOutsideTicks = 0;
	BScreen screen;
	_SlideTo(hidden ? screen.Frame().Height() - kHiddenStrip
					: screen.Frame().Height() - (fTile + 2 * kBarPadding) - kBarGap);
	if (!hidden && fCornersWanted)
		Window()->PostMessage(kDockMsgCaptureCorners, this);
}


// Runs a few times a second: picks up changes of the settings and of the window list, and
// hides the dock when the mouse has been away from it for a while.
void
DockView::_WatchTick()
{
	if (fSettingsTime != _SettingsTime()) {
		Rebuild();
		return;
	}
	// not while a tile is pressed or the handle is dragged: the tiles would move under the mouse
	bool busy = fPressedTile >= 0 || fMovingHandle || fDropIndex >= 0;
	if (!busy && WindowSignature(ListWindows(be_app->Team())) != fWindowSignature)
		Rebuild();

	// a window opened, closed or moved behind the dock: the copy of the desktop is out of date.
	// Wait until it stays the same for a tick, so a window being dragged is not followed.
	if (!busy && !fHidden && !fCornersWanted) {
		BString behind = BehindSignature(be_app->Team(), Window()->Frame());
		if (behind == fBehindSignature)
			fPendingSignature = behind;
		else if (behind == fPendingSignature) {
			fCornersWanted = true;
			Window()->PostMessage(kDockMsgCaptureCorners, this);
		} else
			fPendingSignature = behind;
	}

	// the rectangle the dock fills when it is shown, whether or not it is hidden now
	BScreen screen;
	float shownTop = screen.Frame().Height() - (fTile + 2 * kBarPadding) - kBarGap;
	BRect shown(Window()->Frame().left, shownTop, Window()->Frame().right,
		shownTop + fTile + 2 * kBarPadding);
	bool covered = fCoverHide && !fAutoHide && WindowCovers(be_app->Team(), shown);
	if (fHidden && !fAutoHide && fCoverHide && !covered && !busy) {
		// the window that covered the dock has gone or moved away
		_SetHidden(false);
		return;
	}

	if ((fAutoHide || covered) && !fHidden) {
		BPoint where;
		uint32 buttons = 0;
		GetMouse(&where, &buttons, false);
		bool outside = !Bounds().InsetBySelf(-8, -14).Contains(where);
		if (outside && !busy && buttons == 0) {
			fOutsideTicks++;
			if (fOutsideTicks >= 2)
				_SetHidden(true);
		} else
			fOutsideTicks = 0;
	}
}


// -1 at the left end of the tiles that scroll when more are hidden before them, 1 at the right
// end when more are hidden after them, else 0. The start button and the handle do not count.
int32
DockView::_EdgeAt(BPoint where) const
{
	if (!fOverflow || where.y < 0 || where.y > Bounds().bottom)
		return 0;
	float left = fRects[1].right;
	if (fMoreBefore && where.x >= left && where.x <= left + kEdgeZone)
		return -1;
	if (fMoreAfter && where.x >= fContentRight - kEdgeZone && where.x <= Bounds().right)
		return 1;
	return 0;
}


// Called as the pointer moves: at an end of the tiles it starts a runner that steps the tiles
// for as long as the pointer stays there, even without moving.
void
DockView::_WatchEdge(BPoint where)
{
	int32 direction = _EdgeAt(where);
	if (direction == 0) {
		_StopEdge();
		return;
	}
	if (fEdgeRunner != NULL && direction == fEdgeDirection)
		return;
	_StopEdge();
	fEdgeDirection = direction;
	fEdgeTicks = 0;
	BMessage tick(kDockMsgEdgeTick);
	fEdgeRunner = new BMessageRunner(BMessenger(this), &tick, kEdgeInterval);
}


void
DockView::_StopEdge()
{
	delete fEdgeRunner;
	fEdgeRunner = NULL;
	fEdgeDirection = 0;
	fEdgeTicks = 0;
}


void
DockView::_EdgeTick()
{
	if (fEdgeRunner == NULL || Window() == NULL)
		return;
	BPoint where;
	uint32 buttons;
	GetMouse(&where, &buttons, false);
	if (_EdgeAt(where) != fEdgeDirection) {
		_StopEdge();
		return;
	}
	fEdgeTicks++;
	if (fEdgeTicks >= kEdgeFirstTicks && (fEdgeTicks - kEdgeFirstTicks) % kEdgeStepTicks == 0)
		_ScrollBy(fEdgeDirection);
}


// The mouse wheel moves the tiles one at a time, when there are more than the dock shows.
void
DockView::_ScrollBy(int32 steps)
{
	if (!fOverflow)
		return;
	int32 count = static_cast<int32>(fTiles.size());
	int32 first = fScroll;
	while (steps > 0) {
		int32 next = first + 1;
		while (next < count && fTiles[next].separator)
			next++;
		if (next >= count)
			break;
		first = next;
		steps--;
	}
	while (steps < 0) {
		int32 previous = first - 1;
		while (previous >= 2 && fTiles[previous].separator)
			previous--;
		if (previous < 2)
			break;
		first = previous;
		steps++;
	}
	if (first == fScroll)
		return;
	fScroll = first;
	fHover = -1;
	_Layout();
	_Place();
}


float
DockView::PreferredWidth() const
{
	return fContentRight + fSlack / 2 + 12;
}


BRect
DockView::TileRect(int32 index) const
{
	if (index < 0 || index >= static_cast<int32>(fRects.size()))
		return BRect();
	return fRects[index];
}


// Where a tile is drawn now: its place at rest, with the fisheye's growth and the move of the
// row. Mouse clicks use the place at rest, which does not change under the pointer.
BRect
DockView::_DrawRect(int32 index) const
{
	BRect rect = TileRect(index);
	if (!rect.IsValid() || !fMagnifyOn)
		return rect;

	MagnifiedSlot slot = fMagnifier.SlotAt(index);
	float half = slot.extra / 2;
	return BRect(roundf(slot.left), roundf(rect.top - half), roundf(slot.left + slot.width - 1),
		roundf(rect.bottom + half));
}


// How much bigger than at rest the tile under the mouse gets: half its icon, but the bar is no
// higher than the tile with its padding, so the tile stops short of the edges of the bar.
float
DockView::_Growth() const
{
	if (!fMagnifyOn)
		return 0;

	float icon = fTile - 2 * kTileInset;
	return std::min(icon / 2, 2 * kBarPadding - 2 * kMagnifyMargin);
}


// The tile the fisheye is centered on for the mouse at this point: the nearest one, as long as
// the mouse is over it or in the gap beside it. Clicks use the place at rest, so the tiles that
// grow do not change which one is under the mouse.
int32
DockView::_MagnetAt(BPoint where) const
{
	if (!fMagnifyOn || fHidden || fDragging || fMovingHandle || !Bounds().Contains(where)
		|| fHandleRect.Contains(where))
		return -1;

	int32 best = -1;
	float bestDistance = 0;
	for (size_t i = 0; i < fTiles.size(); i++) {
		BRect rect = TileRect(i);
		if (fTiles[i].separator || !rect.IsValid())
			continue;
		float distance = fabsf(where.x - (rect.left + rect.right) / 2);
		if (distance > rect.Width() / 2 + kGap)
			continue;
		if (best < 0 || distance < bestDistance) {
			best = static_cast<int32>(i);
			bestDistance = distance;
		}
	}
	return best;
}


void
DockView::_SetMagnet(int32 index)
{
	if (index == fMagnet)
		return;

	fMagnet = index;
	fMagnifier.SetCenter(index);
	if (fMagnifyRunner == NULL && !fMagnifier.IsResting()) {
		BMessage tick(kDockMsgMagnifyTick);
		fMagnifyTime = system_time();
		fMagnifyRunner = new BMessageRunner(BMessenger(this), &tick, kMagnifyInterval);
	}
}


void
DockView::_MagnifyTick()
{
	bigtime_t now = system_time();
	float seconds = static_cast<float>(now - fMagnifyTime) / 1000000;
	fMagnifyTime = now;
	bool moving = fMagnifier.Step(seconds);
	Invalidate();
	if (!moving) {
		delete fMagnifyRunner;
		fMagnifyRunner = NULL;
	}
}


// The icon of a tile at a size, made from where it came from. The vector icons are drawn at
// the size, which keeps them sharp when the fisheye makes them bigger.
BBitmap*
DockView::_RenderIcon(const Tile& tile, int32 size) const
{
	BBitmap* icon = NULL;
	switch (tile.iconKind) {
		case kIconDeskbar:
			icon = Nocturne::SystemIconNamed("deskbar", size);
			if (icon == NULL && tile.iconRef.name != NULL)
				icon = IconForRef(tile.iconRef, size);
			break;
		case kIconRef:
			icon = IconForRef(tile.iconRef, size);
			break;
		case kIconDownloads:
			icon = DownloadsIcon(size);
			break;
		case kIconFolder:
			icon = FolderIcon(size);
			break;
		default:
			break;
	}
	return icon;
}


const BBitmap*
DockView::_IconAt(int32 index, int32 size)
{
	const Tile& tile = fTiles[index];
	if (tile.icon == NULL || size == static_cast<int32>(tile.icon->Bounds().Width()) + 1)
		return tile.icon;

	if (fIconSizes.size() != fTiles.size())
		fIconSizes.resize(fTiles.size());
	std::map<int32, BBitmap*>& sizes = fIconSizes[index];
	std::map<int32, BBitmap*>::iterator found = sizes.find(size);
	if (found != sizes.end())
		return found->second != NULL ? found->second : tile.icon;

	BBitmap* icon = _RenderIcon(tile, size);
	sizes[size] = icon;
	return icon != NULL ? icon : tile.icon;
}


void
DockView::_ClearIconSizes()
{
	for (size_t i = 0; i < fIconSizes.size(); i++) {
		for (std::map<int32, BBitmap*>::iterator it = fIconSizes[i].begin();
			it != fIconSizes[i].end(); ++it)
			delete it->second;
	}
	fIconSizes.clear();
}


int32
DockView::TileAt(BPoint where) const
{
	for (size_t i = 0; i < fTiles.size(); i++)
		if (!fTiles[i].separator && TileRect(i).Contains(where))
			return static_cast<int32>(i);
	return -1;
}


// Where an item dropped at this point goes in the list of pinned items.
int32
DockView::InsertionIndexAt(BPoint where) const
{
	int32 index = static_cast<int32>(fItems.size());
	for (size_t i = 0; i < fTiles.size(); i++) {
		if (fTiles[i].itemIndex < 0)
			continue;
		BRect rect = TileRect(i);
		if (!rect.IsValid())
			continue;
		if (where.x < (rect.left + rect.right) / 2) {
			index = fTiles[i].itemIndex;
			break;
		}
	}
	return index;
}


float
DockView::InsertionX(int32 insertionIndex) const
{
	float x = TileRect(0).right + kGap + 1 + kGap / 2;
	for (size_t i = 0; i < fTiles.size(); i++) {
		if (fTiles[i].itemIndex < 0 || !TileRect(i).IsValid())
			continue;
		if (fTiles[i].itemIndex == insertionIndex)
			return TileRect(i).left - kGap / 2;
		x = TileRect(i).right + kGap / 2;
	}
	return x;
}


// The window can not have rounded corners, so the pixels in the corners are copies of what was
// behind the dock when it was last moved or resized, and the rounded bar is drawn over them.
void
DockView::CaptureCorners()
{
	if (Window() == NULL)
		return;
	BWindow* window = Window();
	BRect frame = window->Frame();
	if (MouseInside(frame) || ScreenSaverShown(be_app->Team())) {
		// the pointer or the screen saver would be in the copy: the next tick sees a signature
		// that is out of date and asks again
		fBehindSignature = "deferred";
		fCornersWanted = false;
		return;
	}
	fBehindSignature = BehindSignature(be_app->Team(), frame);
	fPendingSignature = fBehindSignature;
	window->Hide();
	// let the windows behind the dock paint again, which a slow machine does slowly
	snooze(250000);

	const float size = kCornerRadius + 2;
	BScreen screen;
	delete fBackdrop;
	fBackdrop = NULL;
	if (fTransparency > 0) {
		BBitmap* backdrop = new BBitmap(BRect(0, 0, frame.Width(), frame.Height()), B_RGB32);
		if (screen.ReadBitmap(backdrop, false, &frame) == B_OK)
			fBackdrop = backdrop;
		else
			delete backdrop;
	}
	for (int32 i = 0; i < 4; i++) {
		BPoint corner((i % 2 == 0) ? frame.left : frame.right - size + 1,
			(i / 2 == 0) ? frame.top : frame.bottom - size + 1);
		BRect area(corner.x, corner.y, corner.x + size - 1, corner.y + size - 1);
		delete fCorners[i];
		fCorners[i] = NULL;
		BBitmap* bitmap = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGB32);
		if (screen.ReadBitmap(bitmap, false, &area) == B_OK)
			fCorners[i] = bitmap;
		else
			delete bitmap;
	}
	fCornersWanted = false;
	window->Show();
}


void
DockView::Draw(BRect)
{
	rgb_color panel = ui_color(B_MENU_BACKGROUND_COLOR);
	rgb_color line = ui_color(B_CONTROL_BORDER_COLOR);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	rgb_color mark = tint_color(ui_color(B_PANEL_TEXT_COLOR), B_DARKEN_1_TINT);
	// the glass bar has a faint white edge and white dividers instead of the palette's line
	if (fBackdrop != NULL)
		line = make_color(255, 255, 255, 40);

	// the corners first, then the rounded bar over them
	const float size = kCornerRadius + 2;
	BRect bounds = Bounds();
	SetDrawingMode(B_OP_COPY);
	for (int32 i = 0; i < 4; i++) {
		BPoint at((i % 2 == 0) ? bounds.left : bounds.right - size + 1,
			(i / 2 == 0) ? bounds.top : bounds.bottom - size + 1);
		if (fCorners[i] != NULL)
			DrawBitmap(fCorners[i], at);
	}
	if (fBackdrop != NULL)
		DrawBitmap(fBackdrop, bounds);
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	BRect bar = bounds;
	if (fBackdrop != NULL)
		panel.alpha = static_cast<uint8>(255 * (100 - fTransparency) / 100);
	SetHighColor(panel);
	FillRoundRect(bar, kCornerRadius, kCornerRadius);
	bar.InsetBy(0.5f, 0.5f);
	SetHighColor(line);
	StrokeRoundRect(bar, kCornerRadius, kCornerRadius);

	// the handle: two columns of dots, to drag the dock sideways
	SetHighColor(fHover == -2 || fMovingHandle ? accent : mark);
	// the small sizes have two dots fewer on each side, or the lowest would hang under the tiles
	int32 dotRows = fTile <= 28 ? 4 : 5;
	float dotsTop = floorf(kBarPadding + (fTile - ((dotRows - 1) * 6 + 2)) / 2);
	for (int32 row = 0; row < dotRows; row++) {
		float y = dotsTop + row * 6;
		FillRect(BRect(fHandleRect.left + 1, y, fHandleRect.left + 2, y + 1));
		FillRect(BRect(fHandleRect.left + 6, y, fHandleRect.left + 7, y + 1));
	}

	for (size_t i = 0; i < fTiles.size(); i++) {
		const Tile& t = fTiles[i];
		BRect r = _DrawRect(i);
		if (!r.IsValid())
			continue;
		// the side of the tile as drawn, bigger than fTile while the fisheye grows it
		float box = r.Width() + 1;
		if (t.separator) {
			SetHighColor(line);
			StrokeLine(BPoint(r.left, r.top + 2), BPoint(r.left, r.bottom - 2));
			continue;
		}
		// only the tile under the mouse is lit
		bool lit = static_cast<int32>(i) == fHover;
		// the soft white box that holds the icon, plain: no edge and no shine
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		float radius = floorf(box * 11 / 40);
		SetHighColor(255, 255, 255, lit ? 40 : 23);
		FillRoundRect(r, radius, radius);
		if (t.running && t.active) {
			// the app in front: its box is washed with the accent
			SetHighColor(accent.red, accent.green, accent.blue, 62);
			FillRoundRect(r, radius, radius);
		}
		// an open app has an accent edge
		if (t.running) {
			SetHighColor(accent.red, accent.green, accent.blue, t.active ? 242 : 140);
			StrokeRoundRect(r.InsetByCopy(0.5f, 0.5f), radius, radius);
		}
		SetDrawingMode(B_OP_COPY);
		if (t.isStart && t.icon == NULL) {
			float leaf = floorf(box * 28 / 40);
			float offset = floorf((box - leaf) / 2);
			DrawLeaf(this, BPoint(r.left + offset, r.top + offset), leaf, accent);
		} else if (t.icon != NULL) {
			SetDrawingMode(B_OP_ALPHA);
			if (t.minimized) {
				// a minimized window shows a faded icon
				SetBlendingMode(B_CONSTANT_ALPHA, B_ALPHA_OVERLAY);
				SetHighColor(0, 0, 0, 110);
			} else if (_IsLaunching(t)) {
				// an app that is starting blinks
				SetBlendingMode(B_CONSTANT_ALPHA, B_ALPHA_OVERLAY);
				SetHighColor(0, 0, 0,
					static_cast<uint8>(255 * LaunchTracker::Visibility(system_time())));
			} else
				SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
			// at the size the tile has now, made again rather than stretched
			const BBitmap* icon = _IconAt(static_cast<int32>(i),
				static_cast<int32>(box) - 2 * kTileInset);
			BBitmap* litCopy = lit && !t.minimized && !_IsLaunching(t) ? LitCopy(icon) : NULL;
			BPoint at(r.left + kTileInset, r.top + kTileInset);
			if (litCopy == NULL && icon != NULL) {
				// an icon that could not be made at the size sits in the middle
				float spare = box - icon->Bounds().Width() - 1;
				at = BPoint(r.left + floorf(spare / 2), r.top + floorf(spare / 2));
			}
			DrawBitmap(litCopy != NULL ? litCopy : icon, at);
			delete litCopy;
			SetDrawingMode(B_OP_COPY);
		} else {
			// letter tile for apps without an icon
			SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
			BFont f(be_bold_font);
			f.SetSize(floorf(box * 20 / 40));
			SetFont(&f);
			BString letter;
			letter << t.label.ByteAt(0);
			letter.ToUpper();
			DrawString(letter.String(),
				BPoint(r.left + floorf((box - StringWidth(letter.String())) / 2),
					r.top + floorf(box * 27 / 40)));
		}
	}

	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);

	// where a dragged item would land
	if (fDropIndex >= 0) {
		float x = InsertionX(fDropIndex);
		SetHighColor(accent);
		FillRoundRect(BRect(x - 1, 8, x + 1, 8 + fTile - 1), 1.5f, 1.5f);
	}
	SetDrawingMode(B_OP_COPY);
}


void
DockView::MouseMoved(BPoint where, uint32 transit, const BMessage* dragMessage)
{
	if (fHidden) {
		_SetMagnet(-1);
		_SetHidden(false);
		return;
	}
	if (fMovingHandle) {
		_SetMagnet(-1);
		BScreen screen;
		float width = Window()->Frame().Width() + 1;
		float left = ConvertToScreen(where).x - fGrabX;
		left = std::max(0.0f, std::min(left, screen.Frame().Width() - width));
		Window()->MoveTo(left, Window()->Frame().top);
		return;
	}

	_WatchEdge(transit == B_EXITED_VIEW || transit == B_OUTSIDE_VIEW ? BPoint(-1, -1) : where);

	bool dropTarget = dragMessage != NULL
		&& (dragMessage->what == kDockMsgMoveTile || dragMessage->what == B_SIMPLE_DATA);
	if (dropTarget && transit != B_EXITED_VIEW && transit != B_OUTSIDE_VIEW) {
		_SetMagnet(-1);
		int32 index = InsertionIndexAt(where);
		if (index != fDropIndex) {
			fDropIndex = index;
			Invalidate();
		}
		return;
	}
	if (fDropIndex >= 0) {
		fDropIndex = -1;
		Invalidate();
	}

	// a pressed tile that moves further than a few pixels starts a drag
	if (!fDragging && fPressedTile >= 0 && fPressedTile < static_cast<int32>(fTiles.size())
		&& (fTiles[fPressedTile].itemIndex >= 0 || fTiles[fPressedTile].signature.Length() > 0)) {
		if (fabsf(where.x - fPressPoint.x) + fabsf(where.y - fPressPoint.y) > 5) {
			fDragging = true;
			_SetMagnet(-1);
			StartDrag(fPressedTile);
			return;
		}
	}

	// leaving the dock lets the tiles shrink again; inside it the fisheye follows the mouse
	_SetMagnet(transit == B_EXITED_VIEW || transit == B_OUTSIDE_VIEW ? -1 : _MagnetAt(where));

	int32 h = TileAt(where);
	if (h < 0 && fHandleRect.Contains(where))
		h = -2;
	if (h != fHover) {
		fHover = h;
		Invalidate();
		if (h >= 0)
			SetToolTip(fTiles[h].label.String());
		else if (h == -2)
			SetToolTip("Drag to move the dock, double click to center it");
		else
			SetToolTip(static_cast<const char*>(NULL));
	}
}


void
DockView::StartDrag(int32 tileIndex)
{
	const Tile& tile = fTiles[tileIndex];
	BMessage drag(kDockMsgMoveTile);
	drag.AddInt32("item", tile.itemIndex);
	drag.AddString("signature", tile.signature);
	drag.AddString("path", tile.path);

	BBitmap* image = NULL;
	if (tile.icon != NULL)
		image = new BBitmap(tile.icon);
	// the dragged copy is semi transparent; the bitmap is owned by the app_server link
	DragMessage(&drag, image, B_OP_ALPHA, BPoint(16, 16));
}


static int32
LaunchApp(void* data)
{
	BMessage* message = static_cast<BMessage*>(data);
	BString signature;
	message->FindString("signature", &signature);
	BMessenger target;
	message->FindMessenger("target", &target);

	// Launch() does not return before the app has registered, which takes long for a big app. It
	// runs here so that the dock keeps blinking the tile and stays free to ignore more clicks.
	status_t result = be_roster->Launch(signature.String());
	BMessage done(kDockMsgLaunchDone);
	done.AddString("signature", signature);
	done.AddInt32("status", result);
	target.SendMessage(&done);
	delete message;
	return 0;
}


// A click on an app that is not running starts it, once: more clicks wait until it has shown a
// window, and its tile blinks until then.
void
DockView::_StartLaunch(const BString& signature)
{
	if (fLaunching.AnyLaunching(system_time()))
		return;

	BMessage* message = new BMessage;
	message->AddString("signature", signature);
	message->AddMessenger("target", BMessenger(this));
	thread_id thread = spawn_thread(LaunchApp, "nocturne launch", B_NORMAL_PRIORITY, message);
	if (thread < 0) {
		delete message;
		return;
	}
	fLaunching.Start(signature, system_time());
	resume_thread(thread);
	if (fLaunchRunner == NULL) {
		BMessage tick(kDockMsgLaunchTick);
		fLaunchRunner = new BMessageRunner(BMessenger(this), &tick, kLaunchTickInterval);
	}
	Invalidate();
}


bool
DockView::_IsLaunching(const Tile& tile) const
{
	return tile.signature.Length() > 0 && fLaunching.IsLaunching(tile.signature, system_time());
}


void
DockView::_LaunchTick()
{
	// the wait is over when the app shows a window, or after the timeout
	std::vector<WindowEntry> windows = ListWindows(be_app->Team());
	std::vector<BString> keys = fLaunching.Keys();
	for (size_t i = 0; i < keys.size(); i++) {
		if (HasWindowOf(windows, keys[i]))
			fLaunching.Finish(keys[i]);
	}
	if (!fLaunching.Expire(system_time())) {
		delete fLaunchRunner;
		fLaunchRunner = NULL;
		Rebuild();
	}
	Invalidate();
}


void
DockView::Activate(const Tile& tile)
{
	// The launcher keeps running hidden, so activating its team would show nothing:
	// both the start button and its own tile toggle its window.
	if (tile.isStart || tile.signature == kLauncherSignature) {
		BMessenger launcher(kLauncherSignature);
		if (launcher.IsValid() && launcher.SendMessage('togl') == B_OK)
			return;
		LaunchLauncher();
		return;
	}
	if (tile.windowToken >= 0) {
		do_window_action(tile.windowToken, B_BRING_TO_FRONT, BRect(), false);
		be_roster->ActivateApp(tile.team);
		return;
	}
	if (tile.signature.Length() > 0) {
		if (be_roster->IsRunning(tile.signature.String())) {
			team_id team = be_roster->TeamFor(tile.signature.String());
			be_roster->ActivateApp(team);
		} else
			_StartLaunch(tile.signature);
		return;
	}
	if (tile.path.Length() > 0) {
		entry_ref ref;
		if (get_ref_for_path(tile.path.String(), &ref) == B_OK)
			Nocturne::OpenRef(ref);
	}
}


// What names a tile from one click to the next: the tiles are made again whenever an app starts or
// is activated, so their places in the dock can not be used.
BString
DockView::_ClickKey(const Tile& tile) const
{
	BString key;
	if (tile.isStart || tile.separator)
		return key;
	if (tile.windowToken >= 0)
		key << "window " << tile.windowToken;
	else
		key << tile.signature << "|" << tile.path;
	return key;
}


bool
DockView::_IsDoubleClick(const Tile& tile) const
{
	return _ClickKey(tile).Length() > 0 && _ClickKey(tile) == fLastClickKey
		&& system_time() - fLastClickTime < kDoubleClickWindow;
}


// The windows a tile stands for on this desktop: all of an app's for a tile of an app, the one
// window for a tile of a window or of a folder.
std::vector<WindowEntry>
DockView::_WindowsOf(const Tile& tile) const
{
	std::vector<WindowEntry> windows = WindowsOnDesktop(ListWindows(be_app->Team()));
	std::vector<WindowEntry> own;
	bool wholeApp = tile.signature.Length() > 0 && tile.itemIndex >= 0;
	for (size_t i = 0; i < windows.size(); i++) {
		app_info info;
		if (wholeApp) {
			if (be_roster->GetRunningAppInfo(windows[i].team, &info) == B_OK
				&& tile.signature == info.signature)
				own.push_back(windows[i]);
		} else if (tile.windowToken >= 0 && windows[i].token == tile.windowToken)
			own.push_back(windows[i]);
	}
	return own;
}


// There is no call for this on a window of another app, so the window is asked to change its own
// workspaces, as the "hey" command does.
void
DockView::_MoveToDesktop(const std::vector<WindowEntry>& windows, int32 desktop)
{
	for (size_t i = 0; i < windows.size(); i++) {
		BMessage message(B_SET_PROPERTY);
		message.AddSpecifier("Workspaces");
		message.AddSpecifier("Window", windows[i].name.String());
		message.AddInt32("data", 1L << desktop);
		BMessenger(NULL, windows[i].team)
			.SendMessage(&message, static_cast<BHandler*>(NULL), kMoveTimeout);
	}
	Rebuild();
}


void
DockView::ShowAddPanel()
{
	if (fAddPanel == NULL) {
		BMessenger target(this);
		fAddPanel = new BFilePanel(B_OPEN_PANEL, &target, NULL, B_FILE_NODE | B_DIRECTORY_NODE,
			true, new BMessage(kDockMsgItemsChosen));
		fAddPanel->Window()->SetTitle("Add to the dock");
	}
	fAddPanel->SetPanelDirectory("/boot/system/apps");
	fAddPanel->Show();
}


void
DockView::ShowTileMenu(int32 tileIndex, BPoint where)
{
	const Tile& tile = fTiles[tileIndex];
	BPopUpMenu* menu = new BPopUpMenu("tile", false, false);
	bool pinned = tile.itemIndex >= 0;
	bool isApp = tile.signature.Length() > 0;

	menu->AddItem(new BMenuItem(tile.running ? "Show" : "Open", new BMessage(kDockMsgOpenItem)));
	if (tile.windowToken >= 0) {
		menu->AddItem(new BMenuItem(tile.minimized ? "Restore" : "Minimize",
			new BMessage(kDockMsgMinimizeWindow)));
	}
	if (isApp && tile.running && tile.signature != kTrackerSignature)
		menu->AddItem(new BMenuItem("Close", new BMessage(kDockMsgQuitApp)));
	std::vector<WindowEntry> toMove = _WindowsOf(tile);
	if (!toMove.empty() && count_workspaces() > 1) {
		BMenu* desktops = new BMenu("Move to desktop");
		for (int32 i = 0; i < count_workspaces(); i++) {
			BMessage* message = new BMessage(kDockMsgMoveToDesktop);
			message->AddInt32("desktop", i);
			BString name;
			name << "Desktop " << i + 1;
			BMenuItem* item = new BMenuItem(name, message);
			item->SetEnabled(i != current_workspace());
			desktops->AddItem(item);
		}
		menu->AddItem(desktops);
	}
	menu->AddSeparatorItem();
	if (pinned) {
		BMenuItem* left = new BMenuItem("Move left", new BMessage(kDockMsgMoveLeft));
		left->SetEnabled(tile.itemIndex > 0);
		menu->AddItem(left);
		BMenuItem* right = new BMenuItem("Move right", new BMessage(kDockMsgMoveRight));
		right->SetEnabled(tile.itemIndex < static_cast<int32>(fItems.size()) - 1);
		menu->AddItem(right);
		menu->AddItem(new BMenuItem(isApp ? "Unpin from the dock" : "Remove from the dock",
			new BMessage(kDockMsgRemoveItem)));
	} else
		menu->AddItem(new BMenuItem("Keep in the dock", new BMessage(kDockMsgPinItem)));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem("Add to the dock" B_UTF8_ELLIPSIS, new BMessage(kDockMsgAddItem)));
	_AddOptions(menu);

	BMenuItem* chosen = GoGlassMenu(menu, _MenuPoint(where), false, true);
	if (chosen != NULL && chosen->Message() != NULL) {
		if (_HandleOption(chosen->Message())) {
			delete menu;
			return;
		}
		switch (chosen->Message()->what) {
		case kDockMsgOpenItem:
			Activate(tile);
			break;
		case kDockMsgMinimizeWindow:
			do_window_action(tile.windowToken, B_MINIMIZE_WINDOW, BRect(), false);
			break;
		case kDockMsgQuitApp:
			BMessenger(tile.signature.String()).SendMessage(B_QUIT_REQUESTED);
			break;
		case kDockMsgMoveToDesktop:
			_MoveToDesktop(toMove, chosen->Message()->GetInt32("desktop", 0));
			break;
		case kDockMsgMoveLeft:
			MoveItem(tile.itemIndex, tile.itemIndex - 1);
			break;
		case kDockMsgMoveRight:
			MoveItem(tile.itemIndex, tile.itemIndex + 2);
			break;
		case kDockMsgRemoveItem:
			RemoveItem(tile.itemIndex);
			break;
		case kDockMsgPinItem: {
			DockItem item;
			item.isApp = true;
			item.key = tile.signature;
			AddItem(item, -1);
			break;
		}
		case kDockMsgAddItem:
			ShowAddPanel();
			break;
		}
	}
	delete menu;
}


void
DockView::MouseDown(BPoint where)
{
	int32 i = TileAt(where);
	BMessage* current = Window()->CurrentMessage();
	int32 buttons = 0;
	current->FindInt32("buttons", &buttons);
	bool secondary = (buttons & B_SECONDARY_MOUSE_BUTTON) != 0;

	if (!secondary && fHandleRect.Contains(where)) {
		int32 clicks = 1;
		current->FindInt32("clicks", &clicks);
		if (clicks >= 2) {
			fOffset = 0;
			fSettings.SetInt("offset", 0);
			fSettings.Save();
			fCornersWanted = true;
			_Place();
			return;
		}
		fMovingHandle = true;
		fGrabX = where.x;
		SetMouseEventMask(B_POINTER_EVENTS, B_NO_POINTER_HISTORY);
		return;
	}

	if (i < 0) {
		if (secondary) {
			BPopUpMenu* menu = new BPopUpMenu("dock", false, false);
			menu->AddItem(
				new BMenuItem("Add to the dock" B_UTF8_ELLIPSIS, new BMessage(kDockMsgAddItem)));
			_AddOptions(menu);
			BMenuItem* chosen = GoGlassMenu(menu, _MenuPoint(where), false, true);
			if (chosen != NULL && !_HandleOption(chosen->Message()))
				ShowAddPanel();
			delete menu;
		}
		return;
	}

	if (secondary) {
		if (fTiles[i].isStart) {
			BPopUpMenu* menu = PopupMenuBuilder::Build();
			_AddOptions(menu);
			BMenuItem* chosen
				= GoGlassMenu(menu, _MenuPoint(BPoint(TileRect(i).left, 0)), false, true, true);
			if (chosen != NULL) {
				if (chosen->Message() != NULL && chosen->Message()->what == kDockMsgAddItem)
					ShowAddPanel();
				else if (!_HandleOption(chosen->Message()))
					HandleMenuResult(chosen->Message());
			}
			delete menu;
		} else
			ShowTileMenu(i, where);
		return;
	}

	// A double click closes an app that was running at the first click. When it was not, the
	// first click is already opening it, so the second does nothing.
	int32 clicks = 1;
	current->FindInt32("clicks", &clicks);
	if (clicks >= 2 && _IsDoubleClick(fTiles[i])) {
		const Tile& tile = fTiles[i];
		if (fLastClickRunning && tile.running && tile.signature.Length() > 0
			&& tile.signature != kTrackerSignature && tile.signature != kLauncherSignature)
			BMessenger(tile.signature.String()).SendMessage(B_QUIT_REQUESTED);
		fLastClickTime = 0;
		return;
	}

	// a click opens the item when the button is released, unless the tile was dragged
	fPressedTile = i;
	fPressPoint = where;
	fDragging = false;
	SetMouseEventMask(B_POINTER_EVENTS, B_NO_POINTER_HISTORY);
}


void
DockView::MouseUp(BPoint where)
{
	if (fMovingHandle) {
		fMovingHandle = false;
		BScreen screen;
		BRect frame = Window()->Frame();
		fOffset = static_cast<int32>(
			frame.left - floorf((screen.Frame().Width() - (frame.Width() + 1)) / 2));
		fSettings.SetInt("offset", fOffset);
		fSettings.Save();
		fCornersWanted = true;
		Window()->PostMessage(kDockMsgCaptureCorners, this);
		Invalidate();
		return;
	}

	int32 pressed = fPressedTile;
	bool dragged = fDragging;
	fPressedTile = -1;
	fDragging = false;
	if (pressed >= 0 && pressed < static_cast<int32>(fTiles.size()) && !dragged
		&& TileAt(where) == pressed) {
		fLastClickKey = _ClickKey(fTiles[pressed]);
		fLastClickRunning = fTiles[pressed].running;
		fLastClickTime = system_time();
		Activate(fTiles[pressed]);
	}
}


void
DockView::MessageReceived(BMessage* m)
{
	switch (m->what) {
	case B_SOME_APP_LAUNCHED:
	case B_SOME_APP_QUIT:
	case B_SOME_APP_ACTIVATED:
		Rebuild();
		break;
	case kDockMsgWatchWindows:
		_WatchTick();
		break;
	case kDockMsgMagnifyTick:
		_MagnifyTick();
		break;
	case kDockMsgEdgeTick:
		_EdgeTick();
		break;
	case kDockMsgLaunchTick:
		_LaunchTick();
		break;
	case kDockMsgLaunchDone: {
		// an app that could not be started is not waited for
		BString signature;
		status_t result = B_ERROR;
		if (m->FindString("signature", &signature) == B_OK
			&& m->FindInt32("status", &result) == B_OK && result != B_OK
			&& result != B_ALREADY_RUNNING)
			fLaunching.Finish(signature);
		break;
	}
	case B_MOUSE_WHEEL_CHANGED: {
		float delta = 0;
		if (m->FindFloat("be:wheel_delta_y", &delta) != B_OK || delta == 0)
			m->FindFloat("be:wheel_delta_x", &delta);
		if (delta != 0)
			_ScrollBy(delta > 0 ? 1 : -1);
		break;
	}
	case kDockMsgCaptureCorners:
		if (fCornersWanted)
			CaptureCorners();
		Invalidate();
		break;
	case kDockMsgItemsChosen:
	case B_REFS_RECEIVED: {
		entry_ref ref;
		for (int32 i = 0; m->FindRef("refs", i, &ref) == B_OK; i++) {
			if (!AddRef(ref, -1))
				break;
		}
		break;
	}
	case kDockMsgMoveTile:
	case B_SIMPLE_DATA: {
		if (!m->WasDropped()) {
			BView::MessageReceived(m);
			break;
		}
		BPoint dropPoint = ConvertFromScreen(m->DropPoint());
		int32 position = InsertionIndexAt(dropPoint);
		fDropIndex = -1;
		Invalidate();
		if (m->what == kDockMsgMoveTile) {
			int32 from = -1;
			m->FindInt32("item", &from);
			if (from >= 0) {
				MoveItem(from, position);
			} else {
				// a running app that was not pinned is dropped into the pinned items
				BString signature;
				if (m->FindString("signature", &signature) == B_OK && signature.Length() > 0) {
					DockItem item;
					item.isApp = true;
					item.key = signature;
					AddItem(item, position);
				}
			}
		} else {
			entry_ref ref;
			for (int32 i = 0; m->FindRef("refs", i, &ref) == B_OK; i++) {
				if (!AddRef(ref, position + i))
					break;
			}
		}
		break;
	}
	default:
		BView::MessageReceived(m);
	}
}
