/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Dock and top bar. A 30px top bar (leaf menu, active app, workspaces,
// status, clock) and a floating, centered dock with a start button, pinned
// favorites, running apps, folders and Trash. Replaces the Deskbar; the
// Deskbar comes back when this app quits (Nocturne Settings does both).

#include <algorithm>
#include <ctype.h>
#include <device/power_managment.h>
#include <fcntl.h>
#include <net/if.h>
#include <set>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <vector>

#include <Alert.h>
#include <AppFileInfo.h>
#include <Application.h>
#include <AutoLocker.h>
#include <Bitmap.h>
#include <Button.h>
#include <CheckBox.h>
#include <Deskbar.h>
#include <DecoratorPrivate.h>
#include <DeskbarPrivate.h>
#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <FilePanel.h>
#include <FindDirectory.h>
#include <Font.h>
#include <GradientLinear.h>
#include <InterfacePrivate.h>
#include <List.h>
#include <Locker.h>
#include <MediaRoster.h>
#include <Menu.h>
#include <MenuItem.h>
#include <Message.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <MimeType.h>
#include <NetworkAddress.h>
#include <NetworkDevice.h>
#include <NetworkInterface.h>
#include <NetworkNotifications.h>
#include <NetworkRoster.h>
#include <Node.h>
#include <NodeInfo.h>
#include <NodeMonitor.h>
#include <OS.h>
#include <ParameterWeb.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <Screen.h>
#include <Shape.h>
#include <Slider.h>
#include <String.h>
#include <View.h>
#include <Window.h>
#include <WindowInfo.h>

#include "BluetoothPopover.h"
#include "GlassMenu.h"
#include "NetworkPopover.h"
#include "NocturneLog.h"
#include "NocturnePaths.h"
#include "NocturneSettings.h"
#include "NocturneSystemIcons.h"
#include "NocturneUpdates.h"
#include "NocturneWeather.h"
#include "VolumePopover.h"

using namespace Nocturne;

// The dock answers as the Deskbar: Tracker and BWindow::Zoom ask the application with this
// signature for the Deskbar frame and location, so desktop icons and zoomed windows stay
// clear of the top bar. Only one of the two runs at a time.
static const char* kSignature = kDeskbarSignature;
static const char* kLauncherSignature = "application/x-vnd.Nocturne-Launcher";
static const char* kWeatherAppSignature = "application/x-vnd.przemub.Weather";
static const char* kSettingsSignature = "application/x-vnd.Nocturne-Settings";
static const char* kTrackerSignature = "application/x-vnd.Be-TRAK";
static const char* kFirefoxSignature = "application/x-vnd.Mozilla-Firefox";
static const char* kWebPositiveSignature = "application/x-vnd.Haiku-WebPositive";
// The pinned item for the web browser: Firefox when it is installed, else Haiku's WebPositive.
// It is looked up each time the dock is built, so installing Firefox changes the tile.
static const char* kBrowserKey = "browser";
static const char* kCalculatorSignature = "application/x-vnd.Nocturne-Calculator";
static const char* kPlayerSignature = "application/x-vnd.Nocturne-Player";
static const float kGap = 6;
static const float kWorkspaceWidth = 24, kWorkspaceHeight = 16, kWorkspacePitch = 28;
	// the boxes of the workspace switcher in the top bar

static const int32 kMaxTiles = 15;
	// the most the dock shows at once, with the start button; more tiles scroll with the wheel
static const bigtime_t kDoubleClickWindow = 600000; // two clicks this close are a double click
static const bigtime_t kMoveTimeout = 1000000; // how long a window is given to answer
static const bigtime_t kWatchInterval = 500000; // how often the window list is checked
static const float kHiddenStrip = 4; // what shows of a hidden dock, to reach it with the mouse
static const float kHandleLeft = 8, kHandleWidth = 10, kStartLeft = 24;
static const float kCornerRadius = 14;
static const float kBarPadding = 8; // between the tiles and the edge of the bar
static const float kBarGap = 9; // between the bar and the bottom of the screen
static const int32 kTileInset = 3;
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
	kDockMsgToggleCoverHide = 'dkch'
};


// A pinned item of the dock: an app (by signature) or a folder or file (by path).
struct DockItem {
	bool isApp;
	BString key;
};


struct Tile {
	BString label;
	BString signature; // app signature, empty for folders and start
	BString path; // folder or file path
	BBitmap* icon;
	bool running;
	bool active;
	bool isStart;
	bool separator;
	int32 itemIndex; // position in the pinned items, -1 for the start tile and unpinned apps
	int32 unread;
	int32 windowToken; // the window this tile stands for, -1 for apps, folders and start
	bool minimized;
	team_id team; // the team of the window, -1 otherwise
};


// One polygon of the Downloads icon. The points are in the 64 by 64 grid of the design icon
// (design/icons/32/downloads-folder.svg) and are scaled to the bitmap.
static void
DrawDownloadsShape(BView* view, const float (*points)[2], int32 count, float scale,
	rgb_color color, bool outline)
{
	BPoint polygon[16];
	for (int32 i = 0; i < count && i < 16; i++)
		polygon[i].Set(points[i][0] * scale, points[i][1] * scale);
	view->SetHighColor(color);
	if (outline) {
		view->SetPenSize(std::max(1.0f, 4 * scale));
		view->StrokePolygon(polygon, count);
	} else
		view->FillPolygon(polygon, count);
}


// The Downloads folder as in the design: an open folder with papers, a blue box in front and a
// green arrow pointing down. Drawn here because Haiku has no special icon for it. The gradients
// of the design icon are flat colors here.
static BBitmap*
DownloadsIcon(int32 size)
{
	BBitmap* icon = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGBA32, true);
	BView* view = new BView(icon->Bounds(), "icon", B_FOLLOW_NONE, B_WILL_DRAW);
	icon->AddChild(view);
	icon->Lock();
	view->SetHighColor(0, 0, 0, 0);
	view->SetDrawingMode(B_OP_COPY);
	view->FillRect(icon->Bounds());
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	view->SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);

	float scale = size / 64.0f;
	const rgb_color kOutline = {10, 10, 12, 255};
	static const float kShadow[][2] = {{42, 61}, {48, 61}, {52, 57}, {56, 57}, {62, 51}, {48, 47}};
	static const float kFolderOutline[][2] = {{3, 15}, {13, 41}, {42, 59}, {60, 12}, {48, 10},
		{44, 12}, {26, 8}, {24, 13}, {16, 11}, {16, 19}};
	static const float kBack[][2] = {{26, 8}, {14, 41}, {42, 58}, {60, 12}, {48, 10}, {44, 12}};
	static const float kPaper[][2] = {{16, 11}, {16, 41}, {42, 57}, {49, 22}};
	static const float kPaperEdge[][2] = {{16, 11}, {49, 22}, {42, 57}, {52, 20}};
	static const float kFront[][2] = {{3, 15}, {13, 41}, {42, 59}, {38, 30}};
	static const float kFrontFold[][2] = {{3, 15}, {38, 30}, {42, 59}, {40.5, 28}};
	static const float kBox[][2] = {{2, 38}, {2, 58}, {22, 58}, {22, 38}};
	static const float kLabel[][2] = {{4, 38}, {4, 47}, {19, 48}, {19, 38}};
	static const float kFoot[][2] = {{4, 58}, {4, 52}, {5, 50}, {17, 50}, {18, 52}, {18, 58},
		{12, 58}, {12, 53}, {8, 53}, {8, 58}};
	static const float kArrow[][2] = {{14, 36}, {14, 46}, {24, 46}, {21, 43}, {26, 38}, {22, 34},
		{17, 39}};

	DrawDownloadsShape(view, kShadow, 6, scale, (rgb_color){0, 0, 0, 100}, false);
	DrawDownloadsShape(view, kFolderOutline, 10, scale, kOutline, true);
	DrawDownloadsShape(view, kBack, 6, scale, (rgb_color){216, 112, 34, 255}, false);
	DrawDownloadsShape(view, kPaper, 4, scale, (rgb_color){222, 222, 222, 255}, false);
	DrawDownloadsShape(view, kPaperEdge, 4, scale, (rgb_color){112, 112, 112, 255}, false);
	DrawDownloadsShape(view, kFront, 4, scale, (rgb_color){248, 187, 79, 255}, false);
	DrawDownloadsShape(view, kFrontFold, 4, scale, (rgb_color){160, 61, 3, 255}, false);
	DrawDownloadsShape(view, kBox, 4, scale, kOutline, true);
	DrawDownloadsShape(view, kBox, 4, scale, (rgb_color){64, 52, 220, 255}, false);
	DrawDownloadsShape(view, kLabel, 4, scale, (rgb_color){241, 241, 241, 255}, false);
	DrawDownloadsShape(view, kFoot, 10, scale, (rgb_color){176, 176, 176, 255}, false);
	DrawDownloadsShape(view, kArrow, 7, scale, kOutline, true);
	DrawDownloadsShape(view, kArrow, 7, scale, (rgb_color){94, 226, 80, 255}, false);

	view->Sync();
	icon->Unlock();
	icon->RemoveChild(view);
	delete view;
	return icon;
}


static BString
BrowserSignature()
{
	entry_ref ref;
	if (be_roster->FindApp(kFirefoxSignature, &ref) == B_OK)
		return kFirefoxSignature;
	return kWebPositiveSignature;
}


// Raises the color and the light of every pixel in place, keeping each pixel's own transparency.
// Only the icon under the mouse is treated, see LitCopy().
static void
BoostBitmap(BBitmap* bitmap, float saturation, float brightness)
{
	if (bitmap == NULL || bitmap->ColorSpace() != B_RGBA32)
		return;
	uint8* bits = static_cast<uint8*>(bitmap->Bits());
	int32 length = bitmap->BitsLength();
	for (int32 i = 0; i + 3 < length; i += 4) {
		if (bits[i + 3] == 0)
			continue;
		float blue = bits[i];
		float green = bits[i + 1];
		float red = bits[i + 2];
		float luma = 0.299f * red + 0.587f * green + 0.114f * blue;
		blue = (luma + (blue - luma) * saturation) * brightness;
		green = (luma + (green - luma) * saturation) * brightness;
		red = (luma + (red - luma) * saturation) * brightness;
		bits[i] = static_cast<uint8>(std::max(0.0f, std::min(255.0f, blue)));
		bits[i + 1] = static_cast<uint8>(std::max(0.0f, std::min(255.0f, green)));
		bits[i + 2] = static_cast<uint8>(std::max(0.0f, std::min(255.0f, red)));
	}
}


// A brighter copy of an icon, for the one under the mouse.
static BBitmap*
LitCopy(const BBitmap* icon)
{
	BBitmap* copy = new BBitmap(icon);
	BoostBitmap(copy, 1.35f, 1.3f);
	return copy;
}


static BBitmap*
IconForRef(const entry_ref& ref, int32 size)
{
	// Haiku's own programs are drawn in the Nocturne style
	BBitmap* systemIcon = Nocturne::SystemIconFor(ref, size);
	if (systemIcon != NULL)
		return systemIcon;

	BBitmap* icon = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGBA32);

	// Applications inside a package have no icon attribute, only the icon in their
	// resources, and Tracker would answer with the generic application icon.
	BFile file(&ref, B_READ_ONLY);
	BAppFileInfo appFileInfo(&file);
	if (file.InitCheck() == B_OK
		&& appFileInfo.GetIcon(icon, static_cast<icon_size>(size)) == B_OK) {
		return icon;
	}

	if (BNodeInfo::GetTrackerIcon(&ref, icon, static_cast<icon_size>(size)) == B_OK)
		return icon;

	// The item may be missing or have no icon of its own: show the icon of
	// its kind, a folder or an application, instead of a letter tile.
	BEntry entry(&ref, true);
	const char* type = entry.IsDirectory() ? "application/x-vnd.Be-directory"
										   : "application/x-vnd.Be-elfexecutable";
	BMimeType mimeType(type);
	if (mimeType.GetIcon(icon, static_cast<icon_size>(size)) == B_OK)
		return icon;
	delete icon;
	return NULL;
}


// The icon of a folder window: Tracker's own icon is a dog, and the window is a folder.
static BBitmap*
FolderIcon(int32 size)
{
	BBitmap* icon = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGBA32);
	BMimeType mimeType("application/x-vnd.Be-directory");
	if (mimeType.GetIcon(icon, static_cast<icon_size>(size)) == B_OK)
		return icon;
	delete icon;
	return NULL;
}


static void
DrawLeaf(BView* view, BPoint at, float size, rgb_color color)
{
	// The Nocturne leaf as in the icon set: a filled leaf with a light-to-dark
	// gradient, a vein and a short stem.
	float scale = size / 24.0f;
	BShape shape;
	shape.MoveTo(BPoint(at.x + 5 * scale, at.y + 20 * scale));
	shape.BezierTo(BPoint(at.x + 5 * scale, at.y + 11 * scale),
		BPoint(at.x + 11 * scale, at.y + 5 * scale), BPoint(at.x + 20 * scale, at.y + 4 * scale));
	shape.BezierTo(BPoint(at.x + 19 * scale, at.y + 13 * scale),
		BPoint(at.x + 13 * scale, at.y + 19 * scale), BPoint(at.x + 5 * scale, at.y + 20 * scale));
	shape.Close();

	BGradientLinear gradient;
	rgb_color light = color;
	light.red = color.red + (255 - color.red) * 6 / 10;
	light.green = color.green + (255 - color.green) * 6 / 10;
	light.blue = color.blue + (255 - color.blue) * 6 / 10;
	gradient.AddColor(light, 0);
	gradient.AddColor(color, 255);
	gradient.SetStart(BPoint(at.x + 20 * scale, at.y + 4 * scale));
	gradient.SetEnd(BPoint(at.x + 5 * scale, at.y + 20 * scale));

	view->SetViewColor(B_TRANSPARENT_COLOR);
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	view->MovePenTo(B_ORIGIN);
	view->FillShape(&shape, gradient);

	view->SetHighColor(tint_color(color, B_DARKEN_3_TINT));
	view->SetPenSize(1.4f * scale < 1 ? 1 : 1.4f * scale);
	view->StrokeLine(BPoint(at.x + 6 * scale, at.y + 19 * scale),
		BPoint(at.x + 16 * scale, at.y + 8 * scale));
	view->StrokeLine(BPoint(at.x + 6 * scale, at.y + 19 * scale),
		BPoint(at.x + 3 * scale, at.y + 22 * scale));
	view->SetDrawingMode(B_OP_COPY);
}


struct WindowEntry {
	int32 token;
	team_id team;
	BString name;
	uint32 workspaces;
	bool minimized;
	BRect frame;
};


// The titled, normal windows of other apps, as the Deskbar's window list shows them.
static std::vector<WindowEntry>
ListWindows(team_id ownTeam)
{
	std::vector<WindowEntry> windows;
	int32 count = 0;
	int32* tokens = get_token_list(-1, &count);
	if (tokens == NULL)
		return windows;

	for (int32 i = 0; i < count; i++) {
		client_window_info* info = get_window_info(tokens[i]);
		if (info == NULL)
			continue;
		bool listed = info->team != ownTeam && info->feel == B_NORMAL_WINDOW_FEEL
			&& (info->show_hide_level <= 0 || info->is_mini) && info->name[0] != '\0';
		if (listed) {
			WindowEntry entry;
			entry.token = tokens[i];
			entry.team = info->team;
			entry.name = info->name;
			entry.workspaces = info->workspaces;
			entry.minimized = info->is_mini;
			float border = info->border_size;
			entry.frame.Set(info->window_left - border, info->window_top - border,
				info->window_right + border, info->window_bottom + border);
			windows.push_back(entry);
		}
		free(info);
	}
	free(tokens);
	return windows;
}


// Changes whenever a window opens, closes, is renamed, is minimized or moves to another desktop,
// and when the desktop shown changes, because the dock lists the apps of that desktop.
static BString
WindowSignature(const std::vector<WindowEntry>& windows)
{
	BString signature;
	signature << "desktop " << current_workspace() << "\n";
	for (size_t i = 0; i < windows.size(); i++) {
		signature << windows[i].token << (windows[i].minimized ? "m" : "") << "@"
				  << windows[i].workspaces << ":" << windows[i].name << "\n";
	}
	return signature;
}


// The windows that are on the desktop shown.
static std::vector<WindowEntry>
WindowsOnDesktop(const std::vector<WindowEntry>& windows)
{
	std::vector<WindowEntry> here;
	uint32 desktop = 1UL << current_workspace();
	for (size_t i = 0; i < windows.size(); i++) {
		if ((windows[i].workspaces & desktop) != 0)
			here.push_back(windows[i]);
	}
	return here;
}


// True when one of the windows belongs to the app with the signature.
static bool
HasWindowOf(const std::vector<WindowEntry>& windows, const BString& signature)
{
	for (size_t i = 0; i < windows.size(); i++) {
		app_info info;
		if (be_roster->GetRunningAppInfo(windows[i].team, &info) == B_OK
			&& signature == info.signature)
			return true;
	}
	return false;
}


// True when the mouse pointer is inside the rectangle (in screen coordinates). A copy of the
// screen taken then can have the pointer in it, which stays on the bar as a ghost.
static bool
MouseInside(BRect frame)
{
	BPoint where;
	uint32 buttons;
	get_mouse(&where, &buttons);
	return frame.Contains(where);
}


// Describes the workspace and the windows of other apps that are on screen behind the dock, and
// where they are. It differs from an earlier one when what the dock copied from the desktop is
// out of date: each workspace can have its own wallpaper.
static BString
BehindSignature(team_id ownTeam, BRect dockRect)
{
	BString signature;
	signature << "workspace " << current_workspace() << "\n";
	int32 count = 0;
	int32* tokens = get_token_list(-1, &count);
	if (tokens == NULL)
		return signature;

	uint32 workspace = 1UL << current_workspace();
	for (int32 i = 0; i < count; i++) {
		client_window_info* info = get_window_info(tokens[i]);
		if (info == NULL)
			continue;
		BRect frame(info->window_left, info->window_top, info->window_right,
			info->window_bottom);
		if (info->team != ownTeam && info->show_hide_level <= 0 && !info->is_mini
			&& (info->workspaces & workspace) != 0 && frame.Intersects(dockRect)) {
			signature << tokens[i] << ":" << frame.left << "," << frame.top << ","
				<< frame.right << "," << frame.bottom << "\n";
		}
		free(info);
	}
	free(tokens);
	return signature;
}


// True when a window of another app that is on screen now reaches into the rectangle where the
// dock sits while it is shown.
static bool
WindowCovers(team_id ownTeam, BRect dockRect)
{
	std::vector<WindowEntry> windows = ListWindows(ownTeam);
	uint32 workspace = 1UL << current_workspace();
	for (size_t i = 0; i < windows.size(); i++) {
		const WindowEntry& window = windows[i];
		if (window.minimized || (window.workspaces & workspace) == 0)
			continue;
		if (window.frame.Intersects(dockRect))
			return true;
	}
	return false;
}


static BString
AppNameForTeam(team_id team)
{
	app_info info;
	if (be_roster->GetRunningAppInfo(team, &info) == B_OK) {
		BEntry entry(&info.ref);
		char name[B_FILE_NAME_LENGTH];
		if (entry.GetName(name) == B_OK)
			return BString(name);
	}
	return BString("Unknown");
}


class PopupMenuBuilder {
public:
	// The Haiku menu: applications, preferences, restart, shut down.
	static BPopUpMenu*
	Build()
	{
		BPopUpMenu* menu = new BPopUpMenu("haiku", false, false);
		menu->AddItem(new BMenuItem("About Haiku", new BMessage('abou')));
		menu->AddItem(
			new BMenuItem("Add to the dock" B_UTF8_ELLIPSIS, new BMessage(kDockMsgAddItem)));
		menu->AddSeparatorItem();
		BMenu* apps = new BMenu("Applications");
		_FillFolder(apps, B_SYSTEM_APPS_DIRECTORY);
		menu->AddItem(apps);
		BMenu* prefs = new BMenu("Preferences");
		_FillFolder(prefs, B_SYSTEM_PREFERENCES_DIRECTORY);
		menu->AddItem(prefs);
		menu->AddItem(new BMenuItem("Arrange desktop icons", new BMessage('icns')));
		menu->AddSeparatorItem();
		menu->AddItem(new BMenuItem("Restart", new BMessage('rest')));
		menu->AddItem(new BMenuItem("Shut down", new BMessage('shut')));
		return menu;
	}

private:
	static void
	_FillFolder(BMenu* menu, directory_which which)
	{
		BPath path;
		find_directory(which, &path);
		BDirectory dir(path.Path());
		entry_ref ref;
		std::vector<BString> names;
		while (dir.GetNextRef(&ref) == B_OK)
			names.push_back(BString(ref.name));
		// sorted, case-insensitive
		for (size_t i = 0; i < names.size(); i++)
			for (size_t j = i + 1; j < names.size(); j++)
				if (names[j].ICompare(names[i]) < 0)
					std::swap(names[i], names[j]);
		for (size_t i = 0; i < names.size(); i++) {
			BPath p(path);
			p.Append(names[i].String());
			entry_ref r;
			if (get_ref_for_path(p.Path(), &r) != B_OK)
				continue;
			BMessage* m = new BMessage('open');
			m->AddRef("refs", &r);
			menu->AddItem(new BMenuItem(names[i].String(), m));
		}
	}
};


static void
HandleMenuResult(BMessage* m)
{
	if (m == NULL)
		return;
	switch (m->what) {
	case 'open': {
		entry_ref ref;
		if (m->FindRef("refs", &ref) == B_OK)
			be_roster->Launch(&ref);
		break;
	}
	case 'rest':
		system("shutdown -r &");
		break;
	case 'shut':
		system("shutdown &");
		break;
	case 'abou':
		be_roster->Launch("application/x-vnd.Haiku-About");
		break;
	case 'icns':
		// restarts Tracker, so open folder windows close
		system("nocturne_icons &");
		break;
	}
}


// ------------------------------------------------------------------ dock

class DockView : public BView {
public:
	DockView();
	virtual ~DockView();
	virtual void AttachedToWindow();

	virtual void
	FrameResized(float, float)
	{
		Invalidate();
	}

	virtual void Draw(BRect update);
	virtual void MouseDown(BPoint where);
	virtual void MouseUp(BPoint where);
	virtual void MouseMoved(BPoint where, uint32 transit, const BMessage* dragMessage);
	virtual void MessageReceived(BMessage* message);
	void Rebuild();
	float PreferredWidth() const;

private:
	void _Layout();
	void _Place();
	void _ScrollBy(int32 steps);
	int32 _ArrowAt(BPoint where) const;
	void _AddOptions(BMenu* menu);
	void _TakeWindows(Tile& tile, const std::vector<WindowEntry>& windows,
		std::vector<bool>& taken, const BString& signature, const char* title = NULL);
	BPoint _MenuPoint(BPoint where) const;
	bool _HandleOption(const BMessage* message);
	void _WatchTick();
	void _SlideTo(float top);
	void _SetHidden(bool hidden);
	time_t _SettingsTime() const;
	BRect TileRect(int32 index) const;
	int32 TileAt(BPoint where) const;
	void Activate(const Tile& tile);
	BString _ClickKey(const Tile& tile) const;
	bool _IsDoubleClick(const Tile& tile) const;
	std::vector<WindowEntry> _WindowsOf(const Tile& tile) const;
	void _MoveToDesktop(const std::vector<WindowEntry>& windows, int32 desktop);
	void LoadItems();
	void SaveItems();
	bool AddItem(const DockItem& item, int32 position);
	bool AddRef(const entry_ref& ref, int32 position);
	void RemoveItem(int32 itemIndex);
	void MoveItem(int32 from, int32 to);
	int32 InsertionIndexAt(BPoint where) const;
	float InsertionX(int32 insertionIndex) const;
	void ShowTileMenu(int32 tileIndex, BPoint where);
	void ShowAddPanel();
	void CaptureCorners();
	void StartDrag(int32 tileIndex);

	std::vector<Tile> fTiles;
	std::vector<DockItem> fItems;
	int32 fHover;
	int32 fPressedTile;
	BPoint fPressPoint;
	bool fDragging;
	int32 fDropIndex;
	// where a dragged item would go, -1 when nothing is dragged over the dock
	BFilePanel* fAddPanel;
	BBitmap* fCorners[4];
	BBitmap* fBackdrop;
	int32 fTransparency;
	bool fCornersWanted;
	Settings fSettings;
	std::vector<BRect> fRects;
	// where each tile is drawn now, an invalid rect for tiles scrolled out of sight
	int32 fScroll;
	// the first tile after the start button that is in sight
	bool fOverflow;
	bool fMoreBefore;
	bool fMoreAfter;
	float fContentRight;
	BRect fHandleRect;
	bool fMovingHandle;
	float fGrabX;
	int32 fOffset;
	// how far the user moved the dock from the middle of the screen
	BString fWindowSignature;
	BString fBehindSignature;
	BString fPendingSignature;
	BMessageRunner* fWatcher;
	float fTile;
	// the side of a tile: 36, 40 or 56 for the small, medium and large dock
	bool fAutoHide;
	bool fCoverHide;
	bool fHidden;
	int32 fOutsideTicks;
	time_t fSettingsTime;
	// the tile last clicked, to tell a double click, which closes a running app
	BString fLastClickKey;
	bool fLastClickRunning;
	bigtime_t fLastClickTime;
};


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


// ------------------------------------------------------------------ items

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
	// how much of what is behind the bar shows through, in percent; app_server has no alpha
	// between windows, so the bar is drawn over a copy of the desktop taken behind it
	int32 transparency = std::max(0, std::min(80, fSettings.GetInt("transparency", 60)));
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
	int32 startSize = static_cast<int32>(fTile) - 2 * kTileInset;
	fTiles[0].icon = Nocturne::SystemIconNamed("deskbar", startSize);
	if (fTiles[0].icon == NULL
		&& (launcherRef.name != NULL
			|| be_roster->FindApp(kLauncherSignature, &launcherRef) == B_OK))
		fTiles[0].icon = IconForRef(launcherRef, startSize);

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
		tile.icon = IconForRef(ref, static_cast<int32>(fTile) - 2 * kTileInset);
		if (!fItems[i].isApp && fItems[i].key == downloadsPath.Path()) {
			delete tile.icon;
			tile.icon = DownloadsIcon(static_cast<int32>(fTile) - 2 * kTileInset);
		}
		fTiles.push_back(tile);
	}

	// the other open windows come after the pinned items, then the running apps that have none
	bool separated = false;
	for (size_t i = 0; i < windows.size(); i++) {
		if (onPinnedTile[i])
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
			tile.icon = tile.signature == kTrackerSignature
				? FolderIcon(static_cast<int32>(fTile) - 2 * kTileInset)
				: IconForRef(info.ref, static_cast<int32>(fTile) - 2 * kTileInset);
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
		tile.icon = IconForRef(info.ref, static_cast<int32>(fTile) - 2 * kTileInset);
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
	// 14 tiles besides the start button, fewer when a large dock would not fit the screen
	BScreen screen;
	float room = screen.Frame().Width() - 32 - kStartLeft - (fTile + kGap) - (1 + kGap) - 12 - 12
		+ kGap;
	const int32 slots
		= std::max<int32>(4, std::min<int32>(kMaxTiles - 1, static_cast<int32>(room / (fTile + kGap))));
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
	float x = kStartLeft;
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
		fContentRight = kStartLeft + (fTile + kGap) + (1 + kGap) + slots * (fTile + kGap) - kGap
			+ (1 + kGap);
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


// -1 over the arrow before the first tile shown, 1 over the arrow after the last one, else 0.
int32
DockView::_ArrowAt(BPoint where) const
{
	float top = 8;
	float bottom = 8 + fTile;
	if (where.y < top || where.y > bottom)
		return 0;
	if (fMoreBefore) {
		float edge = TileRect(fScroll).left - 3;
		if (where.x >= edge - 10 && where.x <= edge + 1)
			return -1;
	}
	if (fMoreAfter) {
		float edge = fContentRight + 3;
		if (where.x >= edge - 1 && where.x <= edge + 10)
			return 1;
	}
	return 0;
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
	return fContentRight + 12;
}


BRect
DockView::TileRect(int32 index) const
{
	if (index < 0 || index >= static_cast<int32>(fRects.size()))
		return BRect();
	return fRects[index];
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
	if (MouseInside(frame)) {
		// the pointer would be in the copy: the next tick sees a signature that is out of date
		// and asks again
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
		BRect r = TileRect(i);
		if (!r.IsValid())
			continue;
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
		float radius = floorf(fTile * 11 / 40);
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
			float leaf = floorf(fTile * 28 / 40);
			DrawLeaf(this, BPoint(r.left + floorf((fTile - leaf) / 2), r.top + floorf((fTile - leaf) / 2)),
				leaf, accent);
		} else if (t.icon != NULL) {
			SetDrawingMode(B_OP_ALPHA);
			if (t.minimized) {
				// a minimized window shows a faded icon
				SetBlendingMode(B_CONSTANT_ALPHA, B_ALPHA_OVERLAY);
				SetHighColor(0, 0, 0, 110);
			} else
				SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
			BBitmap* litCopy = lit && !t.minimized ? LitCopy(t.icon) : NULL;
			DrawBitmap(litCopy != NULL ? litCopy : t.icon,
				BPoint(r.left + kTileInset, r.top + kTileInset));
			delete litCopy;
			SetDrawingMode(B_OP_COPY);
		} else {
			// letter tile for apps without an icon
			SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
			BFont f(be_bold_font);
			f.SetSize(floorf(fTile * 20 / 40));
			SetFont(&f);
			BString letter;
			letter << t.label.ByteAt(0);
			letter.ToUpper();
			DrawString(letter.String(),
				BPoint(r.left + floorf((fTile - StringWidth(letter.String())) / 2),
					r.top + floorf(fTile * 27 / 40)));
		}
	}

	// more tiles than the dock shows: an arrow on the side where they are
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	SetHighColor(accent);
	float middle = 8 + fTile / 2;
	if (fMoreBefore) {
		float edge = TileRect(fScroll).left - 3;
		FillTriangle(BPoint(edge, middle - 6), BPoint(edge, middle + 6), BPoint(edge - 6, middle));
	}
	if (fMoreAfter) {
		float edge = fContentRight + 3;
		FillTriangle(BPoint(edge, middle - 6), BPoint(edge, middle + 6), BPoint(edge + 6, middle));
	}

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
		_SetHidden(false);
		return;
	}
	if (fMovingHandle) {
		BScreen screen;
		float width = Window()->Frame().Width() + 1;
		float left = ConvertToScreen(where).x - fGrabX;
		left = std::max(0.0f, std::min(left, screen.Frame().Width() - width));
		Window()->MoveTo(left, Window()->Frame().top);
		return;
	}

	bool dropTarget = dragMessage != NULL
		&& (dragMessage->what == kDockMsgMoveTile || dragMessage->what == B_SIMPLE_DATA);
	if (dropTarget && transit != B_EXITED_VIEW && transit != B_OUTSIDE_VIEW) {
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
			StartDrag(fPressedTile);
			return;
		}
	}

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
			be_roster->Launch(tile.signature.String());
		return;
	}
	if (tile.path.Length() > 0) {
		entry_ref ref;
		if (get_ref_for_path(tile.path.String(), &ref) == B_OK)
			be_roster->Launch(&ref);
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

	if (!secondary) {
		int32 arrow = _ArrowAt(where);
		if (arrow != 0) {
			_ScrollBy(arrow * 4);
			return;
		}
	}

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


class DockWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "DockWindow")
	DockWindow()
		:
		BWindow(BRect(0, 0, 400, 66), "Nocturne Dock", B_NO_BORDER_WINDOW_LOOK,
			B_FLOATING_ALL_WINDOW_FEEL,
			B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_AVOID_FOCUS | B_ASYNCHRONOUS_CONTROLS,
			B_ALL_WORKSPACES)
	{
		AddChild(new DockView());
	}

	virtual void
	WorkspaceActivated(int32 workspace, bool active)
	{
		// the dock lists the apps of the desktop shown, so it does not wait for its next check
		if (active)
			PostMessage(kDockMsgWatchWindows, ChildAt(0));
	}
};


// --------------------------------------------------------------- top bar

// What the network glyph in the top bar shows.
struct NetworkStatus {
	NetworkStatus()
		:
		known(false),
		connected(false),
		wireless(false),
		signal(0)
	{
	}

	bool known;
	// an interface other than the loopback exists
	bool connected;
	bool wireless;
	int32 signal;
	// 0 to 3 bars
	BString name;
	// the network name for Wi-Fi, the interface for a cable
	BString address;
};


static NetworkStatus
ReadNetworkStatus()
{
	NetworkStatus status;
	BNetworkRoster& roster = BNetworkRoster::Default();
	uint32 cookie = 0;
	BNetworkInterface interface;
	while (roster.GetNextInterface(&cookie, interface) == B_OK) {
		if ((interface.Flags() & IFF_LOOPBACK) != 0)
			continue;

		bool connected = (interface.Flags() & IFF_UP) != 0 && interface.HasLink();
		BString address;
		int32 index = interface.FindFirstAddress(AF_INET);
		if (index >= 0) {
			BNetworkInterfaceAddress interfaceAddress;
			if (interface.GetAddressAt(index, interfaceAddress) == B_OK)
				address = interfaceAddress.Address().ToString(false);
		}
		connected = connected && address.Length() > 0 && address != "0.0.0.0";

		// a connected interface wins over one that is down
		if (status.known && (status.connected || !connected))
			continue;

		status.known = true;
		status.connected = connected;
		status.address = address;
		status.name = interface.Name();
		BNetworkDevice device(interface.Name());
		status.wireless = device.IsWireless();
		status.signal = 0;
		if (status.wireless && connected) {
			uint32 networkCookie = 0;
			wireless_network network;
			if (device.GetNextAssociatedNetwork(networkCookie, network) == B_OK) {
				status.name = network.name;
				status.signal =
					network.signal_strength > 66 ? 3 : (network.signal_strength > 33 ? 2 : 1);
			} else
				status.signal = 3;
		}
	}
	return status;
}


// Draws the glyph for Wi-Fi (arcs, lit by signal), cable (a plug) or no
// connection (dimmed, with a slash). `at` is the left edge of a 22 pixel box.
static void
DrawNetworkGlyph(BView* view, BPoint at, const NetworkStatus& status, rgb_color lit, rgb_color dim)
{
	float centerX = at.x + 11;
	view->SetPenSize(1.4);
	if (status.wireless || !status.known) {
		float baseY = at.y + 15;
		for (int32 bar = 1; bar <= 3; bar++) {
			view->SetHighColor(status.connected && bar <= status.signal ? lit : dim);
			float radius = bar * 4;
			view->StrokeArc(BPoint(centerX, baseY), radius, radius, 45, 90);
		}
		view->SetHighColor(status.connected ? lit : dim);
		view->FillEllipse(BPoint(centerX, baseY - 0.5), 1.4, 1.4);
	} else {
		view->SetHighColor(status.connected ? lit : dim);
		view->StrokeRoundRect(BRect(centerX - 7, at.y + 2, centerX + 7, at.y + 11), 2, 2);
		for (int32 pin = -1; pin <= 1; pin++) {
			view->StrokeLine(
				BPoint(centerX + pin * 4, at.y + 6), BPoint(centerX + pin * 4, at.y + 11));
		}
		view->StrokeLine(BPoint(centerX, at.y + 11), BPoint(centerX, at.y + 15));
	}
	if (!status.connected) {
		view->SetHighColor(lit);
		view->StrokeLine(BPoint(centerX - 9, at.y + 15), BPoint(centerX + 9, at.y));
	}
	view->SetPenSize(1);
}


static void
OpenPreferences(const char* name)
{
	BPath path;
	if (find_directory(B_SYSTEM_PREFERENCES_DIRECTORY, &path) != B_OK)
		return;
	path.Append(name);
	entry_ref ref;
	if (get_ref_for_path(path.Path(), &ref) == B_OK)
		be_roster->Launch(&ref);
}


// What the battery glyph in the top bar shows.
struct BatteryStatus {
	BatteryStatus()
		:
		present(false),
		percent(0),
		charging(false)
	{
	}

	bool present;
	// false on machines without a battery: the glyph is left out
	int32 percent;
	bool charging;
};


// Reads the battery once a minute in a thread of its own, the way Haiku's PowerStatus does: the
// device stays open, a reading asks only for the charge (one ACPI method), and the capacity when
// full is asked for once, and again only when the charge goes between zero and something, which
// means a battery was taken out or put in. Asking the ACPI firmware is slow on some machines and
// can keep the whole system busy, so the top bar never waits for it and only takes the last
// result. When a reading turns out to be slow, the battery is taken off the top bar and the
// reason goes to the log.
class BatterySampler {
public:
								BatterySampler();
								~BatterySampler();

			BatteryStatus		Status();

private:
	static	int32				_Run(void* self);
			void				_Loop();
			bool				_Open();
			bool				_Read(BatteryStatus& status, bigtime_t& duration);
			bool				_ReadFullCharge();

private:
			BLocker				fLock;
			BatteryStatus		fStatus;
			sem_id				fQuit;
			thread_id			fThread;
			int					fDevice;
			int32				fFullCharge;
			int32				fLastCapacity;
			int32				fSamples;
			bool				fReportedMissing;
};


static const bigtime_t kBatterySampleInterval = 60000000;
static const bigtime_t kBatterySlowReading = 100000;


BatterySampler::BatterySampler()
	:
	fLock("battery"),
	fQuit(create_sem(0, "battery quit")),
	fThread(-1),
	fDevice(-1),
	fFullCharge(0),
	fLastCapacity(-1),
	fSamples(0),
	fReportedMissing(false)
{
	fThread = spawn_thread(_Run, "battery sampler", B_LOW_PRIORITY, this);
	if (fThread >= 0)
		resume_thread(fThread);
	else
		Nocturne::Log::Error("battery: cannot start the sampler: %s", strerror(fThread));
}


BatterySampler::~BatterySampler()
{
	// the thread is waiting on the semaphore, or reading: deleting it wakes it for good
	delete_sem(fQuit);
	if (fThread >= 0) {
		status_t result;
		wait_for_thread(fThread, &result);
	}
	if (fDevice >= 0)
		close(fDevice);
}


BatteryStatus
BatterySampler::Status()
{
	AutoLocker<BLocker> locker(fLock);
	return fStatus;
}


int32
BatterySampler::_Run(void* self)
{
	static_cast<BatterySampler*>(self)->_Loop();
	return 0;
}


void
BatterySampler::_Loop()
{
	for (;;) {
		BatteryStatus status;
		bigtime_t duration = 0;
		bool present = _Read(status, duration);
		if (present && fSamples++ == 0) {
			Nocturne::Log::Info("battery: %d%%, a reading takes %d ms", static_cast<int>(
				status.percent), static_cast<int>(duration / 1000));
		}
		if (!present && !fReportedMissing) {
			// without this line a missing icon leaves no trace in the log
			Nocturne::Log::Info("battery: none could be read, the top bar shows no battery");
			fReportedMissing = true;
		}

		if (duration > kBatterySlowReading) {
			Nocturne::Log::Error("battery: a reading took %d ms, longer than %d ms: the battery "
				"is left off the top bar", static_cast<int>(duration / 1000),
				static_cast<int>(kBatterySlowReading / 1000));
			return;
		}

		{
			AutoLocker<BLocker> locker(fLock);
			fStatus = status;
		}
		// the semaphore is deleted when the top bar closes: that ends the wait early
		if (acquire_sem_etc(fQuit, 1, B_RELATIVE_TIMEOUT, kBatterySampleInterval) != B_TIMED_OUT)
			return;
	}
}


// Opens the first battery device that holds a battery. A machine may list a slot that is empty
// before the one in use.
bool
BatterySampler::_Open()
{
	if (fDevice >= 0)
		return true;

	BDirectory directory("/dev/power/acpi_battery");
	entry_ref ref;
	while (directory.GetNextRef(&ref) == B_OK) {
		BPath path(&ref);
		fDevice = open(path.Path(), O_RDWR);
		if (fDevice < 0)
			continue;
		fFullCharge = 0;
		fLastCapacity = -1;
		if (_ReadFullCharge())
			return true;
		close(fDevice);
		fDevice = -1;
	}
	return false;
}


// The capacity of the battery when it is full, or what it was designed for when the firmware does
// not know it.
bool
BatterySampler::_ReadFullCharge()
{
	acpi_extended_battery_info extended;
	if (ioctl(fDevice, GET_EXTENDED_BATTERY_INFO, &extended, sizeof(extended)) != B_OK)
		return false;

	fFullCharge = extended.last_full_charge > 0 ? extended.last_full_charge
		: extended.design_capacity;
	return fFullCharge > 0;
}


// False when there is no battery or it cannot be read. "duration" is the time the firmware took
// for the charge: the capacity is read only once and may be slow without harm.
bool
BatterySampler::_Read(BatteryStatus& status, bigtime_t& duration)
{
	if (!_Open())
		return false;

	acpi_battery_info info;
	bigtime_t start = system_time();
	bool read = ioctl(fDevice, GET_BATTERY_INFO, &info, sizeof(info)) == B_OK;
	duration += system_time() - start;
	if (!read) {
		// the device may be gone: open it again next time
		close(fDevice);
		fDevice = -1;
		return false;
	}
	// a charge that is more than the battery holds is a bad reading
	if (info.capacity < 0 || info.capacity > fFullCharge)
		return false;

	if (fLastCapacity >= 0 && (fLastCapacity == 0) != (info.capacity == 0)) {
		// a battery was put in or taken out: its size may have changed
		if (!_ReadFullCharge() || info.capacity > fFullCharge)
			return false;
	}
	fLastCapacity = info.capacity;

	status.present = true;
	status.percent = std::min(100, static_cast<int32>(info.capacity * 100 / fFullCharge));
	status.charging = (info.state & BATTERY_CHARGING) != 0;
	return true;
}


// A small picture of the weather, 18 by 18 pixels: sun or moon when it is clear, a cloud with
// rain, snow or a bolt otherwise.
static void
DrawWeatherGlyph(BView* view, BPoint at, WeatherKind kind, bool day, rgb_color lit, rgb_color dim,
	rgb_color accent)
{
	view->SetPenSize(1);
	if (kind == kWeatherClear) {
		if (day) {
			view->SetHighColor(accent);
			view->FillEllipse(BRect(at.x + 5, at.y + 5, at.x + 12, at.y + 12));
			for (int32 i = 0; i < 8; i++) {
				float angle = i * 3.14159265f / 4;
				view->StrokeLine(BPoint(at.x + 8.5f + sinf(angle) * 6, at.y + 8.5f - cosf(angle) * 6),
					BPoint(at.x + 8.5f + sinf(angle) * 8.5f, at.y + 8.5f - cosf(angle) * 8.5f));
			}
		} else {
			// a crescent: a disc with a bar-colored disc taken out of it
			view->SetHighColor(lit);
			view->FillEllipse(BRect(at.x + 2, at.y + 2, at.x + 15, at.y + 15));
			view->SetHighColor(ui_color(B_MENU_BACKGROUND_COLOR));
			view->FillEllipse(BRect(at.x + 6, at.y, at.x + 18, at.y + 12));
		}
		return;
	}

	view->SetHighColor(kind == kWeatherFog ? dim : lit);
	view->FillEllipse(BRect(at.x, at.y + 5, at.x + 8, at.y + 13));
	view->FillEllipse(BRect(at.x + 4, at.y + 1, at.x + 13, at.y + 10));
	view->FillEllipse(BRect(at.x + 9, at.y + 5, at.x + 17, at.y + 13));
	view->FillRect(BRect(at.x + 4, at.y + 8, at.x + 13, at.y + 13));
	view->SetHighColor(accent);
	switch (kind) {
		case kWeatherRain:
			for (int32 i = 0; i < 3; i++) {
				view->StrokeLine(BPoint(at.x + 4 + i * 4, at.y + 15), BPoint(at.x + 3 + i * 4, at.y + 17));
			}
			break;
		case kWeatherSnow:
			for (int32 i = 0; i < 3; i++)
				view->FillRect(BRect(at.x + 3 + i * 4, at.y + 15, at.x + 4 + i * 4, at.y + 16));
			break;
		case kWeatherStorm:
			view->StrokeLine(BPoint(at.x + 10, at.y + 12), BPoint(at.x + 7, at.y + 15));
			view->StrokeLine(BPoint(at.x + 7, at.y + 15), BPoint(at.x + 10, at.y + 15));
			view->StrokeLine(BPoint(at.x + 10, at.y + 15), BPoint(at.x + 8, at.y + 18));
			break;
		case kWeatherFog:
			view->SetHighColor(dim);
			view->StrokeLine(BPoint(at.x + 2, at.y + 15), BPoint(at.x + 15, at.y + 15));
			view->StrokeLine(BPoint(at.x + 4, at.y + 17), BPoint(at.x + 13, at.y + 17));
			break;
		default:
			break;
	}
}


// A battery outline with four segments, lit to the charge: green, then the accent. Low charge is
// drawn in the failure color.
static void
DrawBatteryGlyph(BView* view, BPoint at, const BatteryStatus& status, rgb_color lit, rgb_color dim)
{
	BRect body(at.x, at.y + 3, at.x + 21, at.y + 13);
	view->SetPenSize(1);
	view->SetHighColor(dim);
	view->StrokeRoundRect(body, 2, 2);
	view->FillRect(BRect(body.right + 1, at.y + 6, body.right + 2, at.y + 10));

	bool low = status.percent <= 15 && !status.charging;
	int32 segments = (status.percent + 24) / 25;
	rgb_color empty = dim;
	empty.alpha = 60;
	for (int32 i = 0; i < 4; i++) {
		BRect segment(body.left + 2 + i * 4.75f, body.top + 2, body.left + 5 + i * 4.75f,
			body.bottom - 2);
		if (i >= segments)
			view->SetHighColor(empty);
		else if (low)
			view->SetHighColor(ui_color(B_FAILURE_COLOR));
		else
			view->SetHighColor(i < 2 ? ui_color(B_SUCCESS_COLOR) : lit);
		view->FillRect(segment);
	}
	if (status.charging) {
		// a small bolt over the bar
		view->SetHighColor(ui_color(B_MENU_BACKGROUND_COLOR));
		view->StrokeLine(BPoint(body.left + 12, body.top + 1), BPoint(body.left + 8, body.top + 5));
		view->StrokeLine(BPoint(body.left + 8, body.top + 5), BPoint(body.left + 13, body.top + 5));
		view->StrokeLine(
			BPoint(body.left + 13, body.top + 5), BPoint(body.left + 9, body.bottom - 1));
	}
}


// The master volume of the system mixer, found the way the Deskbar's volume control finds it.
class MixerVolume {
public:
	MixerVolume()
		:
		fWeb(NULL),
		fGain(NULL),
		fMute(NULL)
	{
	}

	~MixerVolume()
	{
		delete fWeb;
	}

	bool
	Connect()
	{
		if (fGain != NULL)
			return true;
		if (!be_roster->IsRunning("application/x-vnd.Be.media-server"))
			return false;
		BMediaRoster* roster = BMediaRoster::Roster();
		media_node mixer;
		if (roster == NULL || roster->GetAudioMixer(&mixer) != B_OK)
			return false;
		if (roster->GetParameterWebFor(mixer, &fWeb) != B_OK)
			return false;
		for (int32 i = 0; i < fWeb->CountParameters(); i++) {
			BParameter* parameter = fWeb->ParameterAt(i);
			if (parameter->Type() == BParameter::B_CONTINUOUS_PARAMETER
				&& strcmp(parameter->Kind(), B_MASTER_GAIN) == 0)
				fGain = static_cast<BContinuousParameter*>(parameter);
			else if (parameter->Type() == BParameter::B_DISCRETE_PARAMETER
				&& strcmp(parameter->Kind(), B_MUTE) == 0)
				fMute = static_cast<BDiscreteParameter*>(parameter);
		}
		return fGain != NULL;
	}

	// 0 to 100
	int32
	Level()
	{
		if (!Connect())
			return 0;
		float values[8];
		size_t size = sizeof(values);
		bigtime_t when;
		if (fGain->GetValue(values, &size, &when) != B_OK || size < sizeof(float))
			return 0;
		float range = fGain->MaxValue() - fGain->MinValue();
		if (range <= 0)
			return 0;
		return static_cast<int32>((values[0] - fGain->MinValue()) * 100 / range + 0.5f);
	}

	void
	SetLevel(int32 level)
	{
		if (!Connect())
			return;
		float value = fGain->MinValue() + (fGain->MaxValue() - fGain->MinValue()) * level / 100;
		float values[8];
		int32 channels = std::min<int32>(fGain->CountChannels(), 8);
		for (int32 i = 0; i < channels; i++)
			values[i] = value;
		fGain->SetValue(values, channels * sizeof(float), system_time());
	}

	bool
	IsMuted()
	{
		if (!Connect() || fMute == NULL)
			return false;
		int32 value = 0;
		size_t size = sizeof(value);
		bigtime_t when;
		return fMute->GetValue(&value, &size, &when) == B_OK && value != 0;
	}

	void
	SetMuted(bool muted)
	{
		if (!Connect() || fMute == NULL)
			return;
		int32 value = muted ? 1 : 0;
		fMute->SetValue(&value, sizeof(value), system_time());
	}

private:
	BParameterWeb* fWeb;
	BContinuousParameter* fGain;
	BDiscreteParameter* fMute;
};


// A camera: a body with a lens and a small bump on top.
static void
DrawCameraGlyph(BView* view, BPoint at, rgb_color lit)
{
	view->SetHighColor(lit);
	view->SetPenSize(1.4);
	view->StrokeRoundRect(BRect(at.x + 1, at.y + 4, at.x + 17, at.y + 15), 2, 2);
	view->SetPenSize(1);
	view->FillRect(BRect(at.x + 5, at.y + 2, at.x + 9, at.y + 4));
	view->SetPenSize(1.4);
	view->StrokeEllipse(BPoint(at.x + 9, at.y + 9.5f), 3.2f, 3.2f);
	view->SetPenSize(1);
}


// A keyboard: a rounded body with three rows of keys and a space bar.
static void
DrawKeyboardGlyph(BView* view, BPoint at, rgb_color lit)
{
	view->SetHighColor(lit);
	view->SetPenSize(1.4);
	view->StrokeRoundRect(BRect(at.x, at.y + 3, at.x + 21, at.y + 14), 3, 3);
	view->SetPenSize(1);
	for (int32 row = 0; row < 2; row++) {
		for (int32 key = 0; key < 5; key++) {
			float left = at.x + 3.5f + key * 3.4f;
			float top = at.y + 5.5f + row * 2.8f;
			view->FillRect(BRect(left, top, left + 1.8f, top + 1.3f));
		}
	}
	view->FillRect(BRect(at.x + 6, at.y + 11, at.x + 15, at.y + 12));
}


// The key maps Haiku ships and the user added, as paths.
static void
ListKeymaps(std::vector<BPath>& keymaps)
{
	directory_which places[] = {
		B_SYSTEM_DATA_DIRECTORY, B_USER_DATA_DIRECTORY, B_USER_NONPACKAGED_DATA_DIRECTORY};
	for (size_t i = 0; i < sizeof(places) / sizeof(places[0]); i++) {
		BPath path;
		if (find_directory(places[i], &path) != B_OK)
			continue;
		path.Append("Keymaps");
		BDirectory directory(path.Path());
		entry_ref ref;
		while (directory.GetNextRef(&ref) == B_OK) {
			BPath keymap(&ref);
			// the names go into a shell command, so odd ones are left out
			if (strchr(keymap.Path(), '\'') == NULL)
				keymaps.push_back(keymap);
		}
	}
}


// The name of the key map in use: the Keymaps file that has the same bytes as Key_map.
static BString
CurrentKeymapName()
{
	BPath settings;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &settings) != B_OK)
		return BString();
	settings.Append("Key_map");
	BFile current(settings.Path(), B_READ_ONLY);
	off_t size = 0;
	if (current.GetSize(&size) != B_OK || size <= 0 || size > 65536)
		return BString();
	std::vector<char> currentData(size);
	if (current.Read(&currentData[0], size) != size)
		return BString();

	std::vector<BPath> keymaps;
	ListKeymaps(keymaps);
	for (size_t i = 0; i < keymaps.size(); i++) {
		BFile file(keymaps[i].Path(), B_READ_ONLY);
		off_t fileSize = 0;
		if (file.GetSize(&fileSize) != B_OK || fileSize != size)
			continue;
		std::vector<char> data(size);
		if (file.Read(&data[0], size) == size && memcmp(&data[0], &currentData[0], size) == 0)
			return BString(keymaps[i].Leaf());
	}
	return BString();
}


// "US-International" becomes "US", "German" becomes "GER".
static BString
KeymapAbbreviation(const BString& name)
{
	BString abbreviation;
	for (int32 i = 0; i < name.Length() && abbreviation.Length() < 3; i++) {
		char c = name.ByteAt(i);
		if (c == ' ' || c == '-' || c == '(')
			break;
		abbreviation << static_cast<char>(toupper(c));
	}
	return abbreviation;
}


// CPU and memory use for the small meter.
class LoadMeter {
public:
	LoadMeter()
		:
		fLastTime(0),
		fLastActive(0),
		fCpuPercent(0),
		fMemoryPercent(0),
		fUsedBytes(0),
		fTotalBytes(0)
	{
	}

	void
	Sample()
	{
		system_info system;
		if (get_system_info(&system) != B_OK)
			return;
		cpu_info cpus[64];
		uint32 count = std::min<uint32>(system.cpu_count, 64);
		if (get_cpu_info(0, count, cpus) != B_OK || count == 0)
			return;
		bigtime_t active = 0;
		for (uint32 i = 0; i < count; i++)
			active += cpus[i].active_time;
		bigtime_t now = system_time();
		if (fLastTime > 0 && now > fLastTime) {
			float used = static_cast<float>(active - fLastActive) / ((now - fLastTime) * count);
			fCpuPercent = std::max<int32>(0, std::min<int32>(100, used * 100 + 0.5f));
		}
		fLastTime = now;
		fLastActive = active;
		fUsedBytes = static_cast<uint64>(system.used_pages) * B_PAGE_SIZE;
		fTotalBytes = static_cast<uint64>(system.max_pages) * B_PAGE_SIZE;
		fMemoryPercent = fTotalBytes == 0 ? 0 : static_cast<int32>(fUsedBytes * 100 / fTotalBytes);
	}

	int32
	CpuPercent() const
	{
		return fCpuPercent;
	}

	int32
	MemoryPercent() const
	{
		return fMemoryPercent;
	}

	uint64
	UsedBytes() const
	{
		return fUsedBytes;
	}

	uint64
	TotalBytes() const
	{
		return fTotalBytes;
	}

private:
	bigtime_t fLastTime;
	bigtime_t fLastActive;
	int32 fCpuPercent;
	int32 fMemoryPercent;
	uint64 fUsedBytes;
	uint64 fTotalBytes;
};


// Two thin bars, CPU and memory, filled from the bottom.
static void
DrawLoadMeter(BView* view, BPoint at, const LoadMeter& meter, rgb_color lit, rgb_color dim)
{
	int32 values[2] = {meter.CpuPercent(), meter.MemoryPercent()};
	for (int32 i = 0; i < 2; i++) {
		BRect bar(at.x + i * 9, at.y + 1, at.x + i * 9 + 6, at.y + 15);
		view->SetHighColor(dim);
		view->StrokeRect(bar);
		float height = (bar.Height() - 2) * values[i] / 100.0f;
		if (height >= 1) {
			view->SetHighColor(values[i] > 90 ? ui_color(B_FAILURE_COLOR) : lit);
			view->FillRect(
				BRect(bar.left + 1, bar.bottom - 1 - height, bar.right - 1, bar.bottom - 1));
		}
	}
}


// A filled dot with an exclamation mark: there is something to update.
static void
DrawUpdatesMark(BView* view, BPoint at, rgb_color accent)
{
	view->SetHighColor(accent);
	view->SetDrawingMode(B_OP_COPY);
	view->FillEllipse(BRect(at.x, at.y, at.x + 17, at.y + 17));
	view->SetHighColor(make_color(0x1a, 0x16, 0x06));
	view->FillRect(BRect(at.x + 8, at.y + 4, at.x + 9, at.y + 10));
	view->FillRect(BRect(at.x + 8, at.y + 12, at.x + 9, at.y + 13));
}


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


// Runs UpdateWeather() away from the window thread, because it waits for the network.
struct WeatherJob {
	BMessenger target;
	bool force;
};


// Runs the update check away from the window thread, because pkgman waits for the network.
static int32
UpdateCheckThread(void* data)
{
	BMessenger* target = static_cast<BMessenger*>(data);
	std::vector<UpdateItem> items;
	BString error;
	status_t status = CheckForUpdates(items, error);
	if (status == B_OK)
		SaveUpdateState(static_cast<int32>(items.size()));
	BMessage done(kTopBarMsgUpdates);
	done.AddInt32("status", status);
	target->SendMessage(&done);
	delete target;
	return 0;
}


static int32
WeatherThread(void* data)
{
	WeatherJob* job = static_cast<WeatherJob*>(data);
	BString error;
	bool changed = UpdateWeather(job->force, error);
	BMessage done(kTopBarMsgWeather);
	done.AddBool("changed", changed);
	done.AddString("error", error);
	job->target.SendMessage(&done);
	delete job;
	return 0;
}
static const uint32 kTopBarMsgWindow = 'twin';
static const uint32 kTopBarMsgKeymap = 'tkmp';
static const uint32 kTopBarMsgCapture = 'tacp';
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
// seconds between network checks, as a backup for the notifications

class TopBarView : public BView {
public:
	TopBarView(BRect frame)
		:
		BView(frame, "topbar", B_FOLLOW_LEFT_RIGHT, B_WILL_DRAW | B_PULSE_NEEDED),
		fHover(-1),
		fWorkspacesLeft(0),
		fClockRect(0, 0, -1, -1),
		fNetworkRect(0, 0, -1, -1),
		fBluetoothRect(0, 0, -1, -1),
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
		fTransparency(100),
		fCaptureAt(0),
		fCaptureAgainAt(0),
		fSettingsTime(0)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		fSettings.Load();
		fTransparency = _ReadTransparency();
		fSettingsTime = _SettingsTime();
	}

	virtual ~TopBarView()
	{
		delete fBackdrop;
	}

	virtual void
	AttachedToWindow()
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
		fBattery = fBatterySampler.Status();
		_UpdateExtras();
		fClockText = _ClockText();
		_LoadWeather();
		_StartWeather(false);
		fUpdateCount = LoadUpdateCount();
	}

	virtual void
	DetachedFromWindow()
	{
		be_roster->StopWatching(BMessenger(this));
		BNetworkRoster::Default().StopWatching(BMessenger(this));
		stop_watching(BMessenger(this));
	}

	virtual void
	Pulse()
	{
		// the bar is redrawn only when something it shows has changed
		bool changed = false;
		if (_SettingsTime() != fSettingsTime) {
			fSettingsTime = _SettingsTime();
			fSettings.Load();
			int32 transparency = _ReadTransparency();
			if (transparency != fTransparency) {
				fTransparency = transparency;
				_WantCapture();
			}
			changed = true;
		}
		if (fCaptureAt != 0 && system_time() >= fCaptureAt) {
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
		if (current_workspace() != fLastWorkspace || count_workspaces() != fLastWorkspaceCount) {
			changed = true;
			// each workspace has its own wallpaper, which a slow machine paints late: look
			// again a few seconds later
			_WantCapture();
			fCaptureAgainAt = system_time() + 5000000;
		}
		fPulses++;
		if (fPulses % kNetworkPulseInterval == 0) {
			changed = _UpdateNetwork() || changed;
			changed = _UpdateBluetooth() || changed;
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

	virtual void
	MessageReceived(BMessage* message)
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
		case B_NODE_MONITOR:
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

	virtual void
	Draw(BRect)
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
		fKeyboardIconRect = none;
		fUpdatesRect = none;
		fMeterRect = fNowPlayingRect = fWeatherRect = fCaptureRect = none;
		fWorkspacesLeft = -1000;

		// from the right: updates, sound, keyboard, language, network, Bluetooth, battery,
		// screenshot, workspaces, then the meter and the weather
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

	virtual void
	MouseMoved(BPoint where, uint32, const BMessage*)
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

	virtual void
	MouseDown(BPoint where)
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
			OpenPreferences("Keymap");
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

private:
	int32
	_WorkspaceAt(BPoint where) const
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
	_ReadTransparency() const
	{
		return std::max(0, std::min(100, fSettings.GetInt("transparency", 100)));
	}

	time_t
	_SettingsTime() const
	{
		struct stat status;
		if (stat(fSettings.Path(), &status) != 0)
			return 0;
		return status.st_mtime;
	}

	// The copy of the desktop is taken a moment after the reason for it, so the wallpaper has
	// been painted again by then.
	void
	_WantCapture()
	{
		fCaptureAt = system_time() + 1500000;
	}

	// app_server has no transparency between windows, so the bar copies the pixels behind it:
	// it hides for an instant, reads the screen and shows again.
	void
	_Capture()
	{
		if (Window() == NULL)
			return;
		BWindow* window = Window();
		BRect frame = window->Frame();
		if (MouseInside(frame)) {
			// the pointer would be in the copy and stay on the bar as a ghost: try again later
			_WantCapture();
			return;
		}
		delete fBackdrop;
		fBackdrop = NULL;
		if (fTransparency == 0)
			return;
		window->Hide();
		snooze(250000);
		BBitmap* backdrop = new BBitmap(BRect(0, 0, frame.Width(), frame.Height()), B_RGB32);
		if (BScreen().ReadBitmap(backdrop, false, &frame) == B_OK)
			fBackdrop = backdrop;
		else
			delete backdrop;
		window->Show();
	}

	// The text color that reads on what is behind the bar: the average brightness of the copy,
	// mixed with the panel color by the part of the bar that is not transparent.
	rgb_color
	_TextOnDesktop(rgb_color panel) const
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
	_ClockText() const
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

	// Whether an adapter exists and how many devices are connected. The bar shows the glyph only
	// with an adapter.
	bool
	_UpdateBluetooth()
	{
		BluetoothStatus status = ReadBluetoothStatus();
		bool changed = status.present != fBluetooth.present
			|| status.connected != fBluetooth.connected;
		fBluetooth = status;
		return changed;
	}

	bool
	_UpdateNetwork()
	{
		NetworkStatus status = ReadNetworkStatus();
		bool changed = status.known != fNetwork.known || status.connected != fNetwork.connected
			|| status.wireless != fNetwork.wireless || status.signal != fNetwork.signal
			|| status.name != fNetwork.name || status.address != fNetwork.address;
		fNetwork = status;
		return changed;
	}

	bool
	_Shown(const char* key) const
	{
		BString name = "show";
		name << key;
		return fSettings.GetBool(name.String(), true);
	}

	// "Show in the bar": one marked entry per item, saved in the top bar settings.
	void
	_AddItemsMenu(BMenu* menu)
	{
		static const struct {
			const char* key;
			const char* label;
		} kItems[] = {{"weather", "Weather"}, {"nowPlaying", "Now playing"}, {"meter", "CPU and memory"},
			{"workspaces", "Workspaces"}, {"keyboard", "Keyboard layout"},
			{"keyboardIcon", "Keyboard settings"}, {"network", "Network"},
			{"bluetooth", "Bluetooth"}, {"volume", "Volume"}, {"battery", "Battery"}, {"updates", "Updates"},
			{"capture", "Screenshot"}};

		for (size_t i = 0; i < sizeof(kItems) / sizeof(kItems[0]); i++) {
			BMessage* message = new BMessage(kTopBarMsgToggle);
			message->AddString("key", kItems[i].key);
			BMenuItem* item = new BMenuItem(kItems[i].label, message);
			item->SetMarked(_Shown(kItems[i].key));
			menu->AddItem(item);
		}
	}

	// Returns true when the menu choice was one of the "Show in the bar" entries.
	bool
	_HandleToggle(BMenuItem* chosen)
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
	_ShowItemsMenu(BPoint where)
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
	_WorkspaceTip(int32 workspace) const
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
	_WindowItem(const WindowEntry& window)
	{
		BString label = window.name;
		if (window.minimized)
			label << " (minimized)";
		BMessage* message = new BMessage(kTopBarMsgWindow);
		message->AddInt32("token", window.token);
		message->AddInt32("team", window.team);
		return new BMenuItem(label.String(), message);
	}

	// The windows of the active app first, then the other apps, each with its windows.
	void
	_ShowWindowMenu()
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
	_ShowKeymapMenu()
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
	_ShowCaptureMenu()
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

	// The load meter opens Vitals, Nocturne's resource monitor, in place of the stock
	// ActivityMonitor (which stays installed).
	void
	_OpenVitals()
	{
		BPath path;
		Nocturne::FindNocturneFile("apps/Nocturne/Vitals", path);
		entry_ref ref;
		if (get_ref_for_path(path.Path(), &ref) == B_OK && be_roster->Launch(&ref) == B_OK)
			return;
		be_roster->Launch("application/x-vnd.Nocturne-Vitals");
	}

	// Load, key map and now playing change without notifications, so they are polled.
	bool
	_UpdateExtras()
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

	// battery charge, volume and mute change without any notification
	bool
	_UpdatePower()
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
	_ShowBatteryMenu()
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
	_ShowVolumePanel()
	{
		// the panel also lists outputs and applications, so it opens without a master gain
		if (!be_roster->IsRunning("application/x-vnd.Be.media-server"))
			return;
		// the panel floats a few pixels under the top bar
		BPoint point = ConvertToScreen(BPoint(fVolumeRect.left - 150, Bounds().bottom + 6));
		(new VolumePopover(point))->Show();
	}

	void
	_ShowClockMenu()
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

	// The network widget opens a small panel with the connection and the Wi-Fi networks; its
	// button opens Nocturne Network, which replaces Haiku's Network preferences.
	void
	_OpenUpdates()
	{
		BPath path;
		Nocturne::FindNocturneFile("apps/Nocturne/NocturneUpdates", path);
		entry_ref ref;
		if (get_ref_for_path(path.Path(), &ref) == B_OK && be_roster->Launch(&ref) == B_OK)
			return;
		be_roster->Launch("application/x-vnd.Nocturne-Updates");
	}

	void
	_StartUpdateCheck()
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

	// The Updates app and the check above both save their answer; the bar follows the file.
	bool
	_UpdateCountChanged()
	{
		int32 count = LoadUpdateCount();
		if (count == fUpdateCount)
			return false;
		fUpdateCount = count;
		return true;
	}

	void
	_OpenNetwork()
	{
		BPoint point = ConvertToScreen(BPoint(fNetworkRect.left - 130, 35));
		(new NetworkPopover(point))->Show();
	}

	void
	_OpenBluetooth()
	{
		BPoint point = ConvertToScreen(BPoint(fBluetoothRect.left - 130, 35));
		(new BluetoothPopover(point))->Show();
	}

	void
	_ShowWorkspaceMenu(BPoint where)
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

	// The weather files are read again when either changed, for example from Nocturne Settings.
	bool
	_WeatherFilesChanged()
	{
		time_t stamp = _FileTime("weather") + _FileTime("weather-now");
		if (stamp == fWeatherStamp)
			return false;
		return true;
	}

	time_t
	_FileTime(const char* component) const
	{
		Settings file(component);
		struct stat status;
		if (stat(file.Path(), &status) != 0)
			return 0;
		return status.st_mtime;
	}

	void
	_LoadWeather()
	{
		fWeatherStamp = _FileTime("weather") + _FileTime("weather-now");
		fWeatherConfig.Load();
		LoadWeatherNow(fWeather);
	}

	void
	_StartWeather(bool force)
	{
		if (fWeatherFetching || !fWeatherConfig.GetBool("enabled", false))
			return;
		fWeatherFetching = true;
		WeatherJob* job = new WeatherJob;
		job->target = BMessenger(this);
		job->force = force;
		thread_id thread = spawn_thread(WeatherThread, "weather", B_LOW_PRIORITY, job);
		if (thread < 0) {
			delete job;
			fWeatherFetching = false;
			return;
		}
		resume_thread(thread);
	}

	void
	_ShowWeatherMenu()
	{
		BPopUpMenu* menu = new BPopUpMenu("weather", false, false);
		BString summary(fWeather.place);
		BMenuItem* place = new BMenuItem(summary.String(), NULL);
		place->SetEnabled(false);
		menu->AddItem(place);
		BString conditions(WeatherKindLabel(WeatherKindForCode(fWeather.code)));
		conditions << ", " << (fWeather.isDay ? "daytime" : "night");
		BMenuItem* now = new BMenuItem(conditions.String(), NULL);
		now->SetEnabled(false);
		menu->AddItem(now);
		if (fWeatherError.Length() > 0) {
			BMenuItem* error = new BMenuItem(fWeatherError.String(), NULL);
			error->SetEnabled(false);
			menu->AddItem(error);
		}
		menu->AddSeparatorItem();
		menu->AddItem(new BMenuItem("Refresh now", new BMessage(kTopBarMsgWeatherRefresh)));
		bool fahrenheit = fWeatherConfig.Get("units", "c") == "f";
		BMenuItem* units = new BMenuItem(
			fahrenheit ? "Show degrees Celsius" : "Show degrees Fahrenheit",
			new BMessage(kTopBarMsgWeatherUnits));
		menu->AddItem(units);
		menu->AddItem(new BMenuItem(
			"Weather settings" B_UTF8_ELLIPSIS, new BMessage(kTopBarMsgWeatherSettings)));
		entry_ref ref;
		if (be_roster->FindApp(kWeatherAppSignature, &ref) == B_OK) {
			menu->AddItem(new BMenuItem(
				"Open the full forecast" B_UTF8_ELLIPSIS, new BMessage(kTopBarMsgWeatherForecast)));
		}
		menu->AddSeparatorItem();
		BMenu* itemsMenu = new BMenu("Show in the bar");
		_AddItemsMenu(itemsMenu);
		menu->AddItem(itemsMenu);

		BMenuItem* chosen
			= GoGlassMenu(menu, ConvertToScreen(BPoint(fWeatherRect.left, 35)), false);
		if (!_HandleToggle(chosen) && chosen != NULL && chosen->Message() != NULL) {
			switch (chosen->Message()->what) {
				case kTopBarMsgWeatherRefresh:
					_StartWeather(true);
					break;
				case kTopBarMsgWeatherUnits:
					fWeatherConfig.Load();
					fWeatherConfig.Set("units", fahrenheit ? "c" : "f");
					fWeatherConfig.Save();
					_LoadWeather();
					Invalidate();
					break;
				case kTopBarMsgWeatherSettings:
					{
						// opens Nocturne Settings on its Weather page
						const char* page = "weather";
						be_roster->Launch("application/x-vnd.Nocturne-Settings", 1, &page);
					}
					break;
				case kTopBarMsgWeatherForecast:
					be_roster->Launch(kWeatherAppSignature);
					break;
			}
		}
		delete menu;
	}

	BMenuItem*
	_Go(BPopUpMenu* menu, BRect anchor)
	{
		return GoGlassMenu(menu, ConvertToScreen(BPoint(anchor.left, 35)), false);
	}

	int32 fHover;
	float fWorkspacesLeft;
	BRect fClockRect;
	BRect fNetworkRect;
	BRect fBluetoothRect;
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
	WeatherNow fWeather;
	Settings fWeatherConfig;
	int32 fLastWorkspace;
	int32 fLastWorkspaceCount;
	int32 fPulses;
	BString fClockText;
	NetworkStatus fNetwork;
	BluetoothStatus fBluetooth;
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
	Settings fSettings;
	BBitmap* fBackdrop;
	int32 fTransparency;
	bigtime_t fCaptureAt;
	bigtime_t fCaptureAgainAt;
	time_t fSettingsTime;
};


class TopBarWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "TopBarWindow")
	TopBarWindow()
		:
		BWindow(BRect(0, 0, BScreen().Frame().Width(), 29), "Nocturne Top Bar",
			B_NO_BORDER_WINDOW_LOOK, B_FLOATING_ALL_WINDOW_FEEL,
			B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_AVOID_FOCUS | B_ASYNCHRONOUS_CONTROLS,
			B_ALL_WORKSPACES)
	{
		AddChild(new TopBarView(Bounds()));
	}
};


static const float kTopBarHeight = 30;
static const bigtime_t kGuardInterval = 400000;
static const uint32 kMsgGuardWindows = 'guwd';
static const int32 kLookCheckInterval = 12;
// Tracker draws its own Trash icon when the Trash fills or empties; this puts ours back
static const int32 kTrashCheckInterval = 5;

// Windows that open with their lower edge under the dock are moved clear of it, and windows
// whose tab is under the top bar are moved down at any time. After it has opened, a window may
// be dragged or resized down behind the dock: moving it back there fought the user's drag and
// made the resize handle unusable. Nothing in Haiku lets a window ask for a reserved edge, so
// the dock looks at the window list. A window too tall for the room between the two bars is
// moved up only as far as the top bar allows.
static void
KeepWindowsClearOfBars(team_id ownTeam)
{
	int32 count = 0;
	int32* tokens = get_token_list(-1, &count);
	if (tokens == NULL)
		return;

	// the windows seen by the previous pass; tokens of closed windows drop out
	static std::set<int32> sKnownTokens;
	std::set<int32> currentTokens(tokens, tokens + count);

	// the dock's own frame, as the window server has it, also when the dock is hidden
	BRect dockFrame;
	for (int32 i = 0; i < count; i++) {
		client_window_info* info = get_window_info(tokens[i]);
		if (info == NULL)
			continue;
		if (info->team == ownTeam && strcmp(info->name, "Nocturne Dock") == 0 && !info->is_mini) {
			dockFrame.Set(
				info->window_left, info->window_top, info->window_right, info->window_bottom);
		}
		free(info);
	}

	for (int32 i = 0; i < count; i++) {
		client_window_info* info = get_window_info(tokens[i]);
		if (info == NULL)
			continue;
		bool movable = (info->flags & B_NOT_MOVABLE) == 0;
		bool visible = info->show_hide_level <= 0 && !info->is_mini;
		bool ours = info->team == ownTeam || info->feel == B_FLOATING_ALL_WINDOW_FEEL;
		if (!movable || !visible || ours) {
			free(info);
			continue;
		}

		float tabHeight = info->tab_height > 0 ? info->tab_height : 0;
		BRect frame(info->window_left, info->window_top, info->window_right, info->window_bottom);
		float tabTop = frame.top - info->border_size - tabHeight;
		float bottom = frame.bottom + info->border_size;
		float offset = 0;

		bool opened = sKnownTokens.find(tokens[i]) == sKnownTokens.end();

		if (opened && dockFrame.IsValid() && bottom > dockFrame.top
			&& frame.left - info->border_size < dockFrame.right
			&& frame.right + info->border_size > dockFrame.left) {
			offset = dockFrame.top - bottom;
		}
		// the top bar wins when both cannot be satisfied; windows without a tab are left to
		// their application
		if (tabHeight > 0 && tabTop + offset < kTopBarHeight)
			offset = kTopBarHeight - tabTop;

		if (offset != 0) {
			frame.OffsetBy(0, offset);

			// the same message as "hey <app> set Frame of Window <name> to <rect>"
			BMessage move(B_SET_PROPERTY);
			move.AddRect("data", frame);
			move.AddSpecifier("Frame");
			move.AddSpecifier("Window", info->name);
			BMessenger(NULL, info->team).SendMessage(&move);
		}
		free(info);
	}
	sKnownTokens.swap(currentTokens);
	free(tokens);
}


class DockApp : public BApplication {
public:
	NOCTURNE_GUARDED_DISPATCH(BApplication, "DockApp")
	DockApp()
		:
		BApplication(kSignature),
		fGuard(NULL),
		fDockWindow(NULL),
		fGuardTicks(0),
		fLookMissing(false)
	{
	}

	virtual ~DockApp()
	{
		delete fGuard;
	}

	virtual void
	ReadyToRun()
	{
		Nocturne::Log::Info("ready");
		Nocturne::ApplySystemIcons();
		// the top bar is window 0: that is the frame the Deskbar protocol reports
		(new TopBarWindow())->Show();
		DockWindow* dock = new DockWindow();
		fDockWindow = dock;
		dock->Show();
		fGuard =
			new BMessageRunner(BMessenger(this), new BMessage(kMsgGuardWindows), kGuardInterval);
	}

	virtual void
	RefsReceived(BMessage* message)
	{
		// BApplication handles B_REFS_RECEIVED itself, so the dock view
		// gets the references from here
		if (fDockWindow != NULL)
			fDockWindow->PostMessage(message, fDockWindow->ChildAt(0));
	}

	virtual void
	MessageReceived(BMessage* message)
	{
		BMessage reply(B_REPLY);
		switch (message->what) {
		case kMsgGuardWindows:
			KeepWindowsClearOfBars(Team());
			fGuardTicks++;
			if (fGuardTicks % kLookCheckInterval == 0)
				_KeepLook();
			if (fGuardTicks % kTrashCheckInterval == 0)
				Nocturne::UpdateTrashIcon();
			return;
		case kMsgLocation:
			reply.AddInt32("location", B_DESKBAR_TOP);
			reply.AddBool("expanded", false);
			break;
		case kMsgIsExpanded:
			reply.AddBool("expanded", false);
			break;
		case kMsgIsAlwaysOnTop:
			reply.AddBool("always on top", true);
			break;
		case kMsgIsAutoRaise:
			reply.AddBool("auto raise", false);
			break;
		case kMsgIsAutoHide:
			reply.AddBool("auto hide", false);
			break;
		default:
			BApplication::MessageReceived(message);
			return;
		}
		message->SendReply(&reply);
	}

private:
	// app_server forgets the decorator and the control look when it restarts or the add-on
	// is replaced, and the windows then fall back to Haiku's own. Both are set again, unless
	// Nocturne Settings chose the stock look. A mismatch must be seen twice in a row: the
	// settings app switches the add-ons before it saves the choice.
	void
	_KeepLook()
	{
		Nocturne::Settings appearance("appearance");
		appearance.Load();
		if (appearance.Get("look", "nocturne") == "stock") {
			fLookMissing = false;
			return;
		}

		BPath decorator;
		BPath controlLook;
		FindNocturneFile("add-ons/decorators/Nocturne", decorator);
		FindNocturneFile("add-ons/control_look/NocturneControlLook", controlLook);

		BString currentDecorator;
		BString currentControlLook;
		BPrivate::get_decorator(currentDecorator);
		BPrivate::get_control_look(currentControlLook);
		bool decoratorMissing = currentDecorator != decorator.Path();
		bool controlLookMissing = currentControlLook != controlLook.Path();

		if (!decoratorMissing && !controlLookMissing) {
			fLookMissing = false;
			return;
		}
		if (!fLookMissing) {
			fLookMissing = true;
			return;
		}
		Nocturne::Log::Info("the window look was lost (decorator '%s', control look '%s'), "
			"setting it again", currentDecorator.String(), currentControlLook.String());
		if (decoratorMissing) {
			status_t status = BPrivate::set_decorator(BString(decorator.Path()));
			if (status != B_OK)
				Nocturne::Log::Error("cannot set the decorator: %s", strerror(status));
		}
		if (controlLookMissing) {
			status_t status = BPrivate::set_control_look(BString(controlLook.Path()));
			if (status != B_OK)
				Nocturne::Log::Error("cannot set the control look: %s", strerror(status));
		}
		fLookMissing = false;
	}

private:
	BMessageRunner* fGuard;
	BWindow* fDockWindow;
	int32 fGuardTicks;
	bool fLookMissing;
};


int
main()
{
	// One instance only.
	if (BMessenger(kSignature).IsValid())
		return 0;
	Nocturne::Log::Start("NocturneDock");
	try {
		DockApp app;
		app.Run();
	} catch (...) {
		Nocturne::Log::Exception("main");
		return 1;
	}
	Nocturne::Log::Stop();
	return 0;
}
