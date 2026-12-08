/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Dock and top bar. A 30px top bar (leaf menu, active app, workspaces,
// status, clock) and a floating, centered dock with a start button, pinned
// favorites, running apps, folders and Trash. Replaces the Deskbar; the
// Deskbar comes back when this app quits (Nocturne Settings does both).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <vector>

#include <Application.h>
#include <Bitmap.h>
#include <Deskbar.h>
#include <DeskbarPrivate.h>
#include <Directory.h>
#include <Entry.h>
#include <FindDirectory.h>
#include <Font.h>
#include <List.h>
#include <Menu.h>
#include <MenuItem.h>
#include <Message.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <Node.h>
#include <NodeInfo.h>
#include <OS.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <Screen.h>
#include <Shape.h>
#include <String.h>
#include <View.h>
#include <Window.h>
#include <WindowInfo.h>

#include "NocturneSettings.h"

using namespace Nocturne;

// The dock answers as the Deskbar: Tracker and BWindow::Zoom ask the application with this
// signature for the Deskbar frame and location, so desktop icons and zoomed windows stay
// clear of the top bar. Only one of the two runs at a time.
static const char* kSignature = kDeskbarSignature;
static const char* kLauncherSignature = "application/x-vnd.Nocturne-Launcher";
static const float kTile = 44, kGap = 10, kIcon = 32;

enum {
	kMsgClock = 'clck',
	kMsgRefresh = 'rfrs'
};


struct Tile {
	BString label;
	BString signature; // app signature, empty for folders and start
	BString path; // folder path
	BBitmap* icon;
	bool running;
	bool active;
	bool isStart;
	bool separator;
	int32 unread;
};


static BBitmap*
IconForRef(const entry_ref& ref)
{
	BBitmap* icon = new BBitmap(BRect(0, 0, 31, 31), B_RGBA32);
	if (BNodeInfo::GetTrackerIcon(&ref, icon, B_LARGE_ICON) != B_OK) {
		delete icon;
		return NULL;
	}
	return icon;
}


static void
DrawLeaf(BView* v, BPoint at, float size, rgb_color color)
{
	// the Nocturne leaf: an outline and a vein, as in the mockups
	float s = size / 24.0f;
	v->SetHighColor(color);
	v->SetPenSize(1.8f * s < 1 ? 1 : 1.8f * s);
	v->SetDrawingMode(B_OP_COPY);
	BShape shape;
	shape.MoveTo(BPoint(at.x + 5 * s, at.y + 20 * s));
	shape.BezierTo(BPoint(at.x + 5 * s, at.y + 11 * s), BPoint(at.x + 11 * s, at.y + 5 * s),
		BPoint(at.x + 20 * s, at.y + 4 * s));
	shape.BezierTo(BPoint(at.x + 19 * s, at.y + 13 * s), BPoint(at.x + 13 * s, at.y + 19 * s),
		BPoint(at.x + 5 * s, at.y + 20 * s));
	shape.Close();
	v->SetViewColor(B_TRANSPARENT_COLOR);
	v->MovePenTo(B_ORIGIN);
	v->StrokeShape(&shape);
	v->StrokeLine(BPoint(at.x + 5 * s, at.y + 20 * s), BPoint(at.x + 15 * s, at.y + 9 * s));
}


class PopupMenuBuilder {
public:
	// The Haiku menu: applications, preferences, restart, shut down.
	static BPopUpMenu*
	Build()
	{
		BPopUpMenu* menu = new BPopUpMenu("haiku", false, false);
		menu->AddItem(new BMenuItem("About Haiku", new BMessage('abou')));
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
		system("$HOME/config/non-packaged/bin/nocturne_icons &");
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
	virtual void MouseMoved(BPoint where, uint32 transit, const BMessage*);
	virtual void MessageReceived(BMessage* message);
	void Rebuild();
	float PreferredWidth() const;

private:
	BRect TileRect(int32 index) const;
	int32 TileAt(BPoint where) const;
	void Activate(const Tile& tile);

	std::vector<Tile> fTiles;
	int32 fHover;
	BString fPinned[16];
	int32 fPinnedCount;
	Settings fSettings;
};


DockView::DockView()
	:
	BView(BRect(0, 0, 400, 66), "dock", B_FOLLOW_ALL, B_WILL_DRAW),
	fHover(-1),
	fPinnedCount(0),
	fSettings("dock")
{
	SetViewUIColor(B_MENU_BACKGROUND_COLOR);
}


DockView::~DockView()
{
	for (size_t i = 0; i < fTiles.size(); i++)
		delete fTiles[i].icon;
}


void
DockView::AttachedToWindow()
{
	be_roster->StartWatching(BMessenger(this));
	Rebuild();
}


void
DockView::Rebuild()
{
	for (size_t i = 0; i < fTiles.size(); i++)
		delete fTiles[i].icon;
	fTiles.clear();
	fSettings.Load();

	Tile start;
	start.label = "Start";
	start.icon = NULL;
	start.running = start.active = false;
	start.isStart = true;
	start.separator = false;
	start.unread = 0;
	fTiles.push_back(start);
	Tile sep = start;
	sep.isStart = false;
	sep.separator = true;
	fTiles.push_back(sep);

	// pinned favorites (comma separated app signatures), then running apps
	BString pinned = fSettings.Get("pinned",
		"application/x-vnd.Be-TRAK,application/x-vnd.Haiku-WebPositive,"
		"application/x-vnd.Be-MAIL,application/x-vnd.Haiku-Terminal,"
		"application/x-vnd.Haiku-StyledEdit,application/x-vnd.Haiku-MediaPlayer,"
		"application/x-vnd.Nocturne-Settings");
	std::vector<BString> sigs;
	int32 pos = 0;
	while (pos <= pinned.Length()) {
		int32 comma = pinned.FindFirst(',', pos);
		if (comma < 0)
			comma = pinned.Length();
		BString one;
		pinned.CopyInto(one, pos, comma - pos);
		one.Trim();
		if (one.Length() > 0)
			sigs.push_back(one);
		pos = comma + 1;
	}

	BList teams;
	be_roster->GetAppList(&teams);
	app_info active;
	be_roster->GetActiveAppInfo(&active);
	std::vector<BString> runningSigs;
	for (int32 i = 0; i < teams.CountItems(); i++) {
		app_info info;
		if (be_roster->GetRunningAppInfo(
				static_cast<team_id>(reinterpret_cast<addr_t>(teams.ItemAt(i))), &info)
			!= B_OK)
			continue;
		if ((info.flags & B_BACKGROUND_APP) != 0)
			continue;
		BString sig(info.signature);
		if (sig == kSignature || sig.Length() == 0 || sig == "application/x-vnd.Be-TSKB")
			continue;
		bool known = false;
		for (size_t k = 0; k < runningSigs.size(); k++)
			if (runningSigs[k] == sig)
				known = true;
		if (!known)
			runningSigs.push_back(sig);
	}
	for (size_t i = 0; i < runningSigs.size(); i++) {
		bool pinnedAlready = false;
		for (size_t k = 0; k < sigs.size(); k++)
			if (sigs[k] == runningSigs[i])
				pinnedAlready = true;
		if (!pinnedAlready)
			sigs.push_back(runningSigs[i]);
	}

	for (size_t i = 0; i < sigs.size(); i++) {
		entry_ref ref;
		if (be_roster->FindApp(sigs[i].String(), &ref) != B_OK)
			continue;
		Tile t;
		t.label = ref.name;
		t.signature = sigs[i];
		t.icon = IconForRef(ref);
		t.running = be_roster->IsRunning(sigs[i].String());
		t.active = t.running && sigs[i] == active.signature;
		t.isStart = false;
		t.separator = false;
		t.unread = 0;
		fTiles.push_back(t);
	}

	fTiles.push_back(sep);
	const char* folders[][2] = {{"Downloads", "downloads"}, {"Trash", "trash"}};
	for (int32 i = 0; i < 2; i++) {
		BPath path;
		if (i == 0) {
			find_directory(B_USER_DIRECTORY, &path);
			path.Append("Downloads");
		} else
			find_directory(B_TRASH_DIRECTORY, &path);
		entry_ref ref;
		if (get_ref_for_path(path.Path(), &ref) != B_OK)
			continue;
		Tile t;
		t.label = folders[i][0];
		t.path = path.Path();
		t.icon = IconForRef(ref);
		t.running = t.active = false;
		t.isStart = t.separator = false;
		t.unread = 0;
		fTiles.push_back(t);
	}

	if (Window() != NULL) {
		float w = PreferredWidth();
		BScreen screen;
		Window()->ResizeTo(w, 66);
		Window()->MoveTo(
			floorf((screen.Frame().Width() - w) / 2), screen.Frame().Height() - 66 - 14);
		Invalidate();
	}
}


float
DockView::PreferredWidth() const
{
	float w = 24;
	for (size_t i = 0; i < fTiles.size(); i++)
		w += (fTiles[i].separator ? 1 : kTile) + kGap;
	return w - kGap;
}


BRect
DockView::TileRect(int32 index) const
{
	float x = 12;
	for (int32 i = 0; i < index; i++)
		x += (fTiles[i].separator ? 1 : kTile) + kGap;
	if (fTiles[index].separator)
		return BRect(x, 8, x, 8 + kTile - 1);
	return BRect(x, 8, x + kTile - 1, 8 + kTile - 1);
}


int32
DockView::TileAt(BPoint where) const
{
	for (size_t i = 0; i < fTiles.size(); i++)
		if (!fTiles[i].separator && TileRect(i).Contains(where))
			return static_cast<int32>(i);
	return -1;
}


void
DockView::Draw(BRect)
{
	rgb_color panel = ui_color(B_MENU_BACKGROUND_COLOR);
	rgb_color line = ui_color(B_CONTROL_BORDER_COLOR);
	rgb_color tile = ui_color(B_CONTROL_BACKGROUND_COLOR);
	rgb_color hover = ui_color(B_MENU_SELECTED_BACKGROUND_COLOR);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	rgb_color mark = tint_color(ui_color(B_PANEL_TEXT_COLOR), B_DARKEN_1_TINT);

	SetHighColor(panel);
	FillRect(Bounds());
	SetHighColor(line);
	StrokeRect(Bounds());

	for (size_t i = 0; i < fTiles.size(); i++) {
		const Tile& t = fTiles[i];
		BRect r = TileRect(i);
		if (getenv("NOCTURNE_DEBUG"))
			fprintf(stderr, "draw tile %d %s icon=%p\n", static_cast<int32>(i), t.label.String(),
				t.icon);
		if (t.separator) {
			SetHighColor(line);
			StrokeLine(BPoint(r.left, r.top + 2), BPoint(r.left, r.bottom - 2));
			continue;
		}
		SetHighColor(static_cast<int32>(i) == fHover ? hover : tile);
		FillRect(r);
		if (t.isStart)
			DrawLeaf(this, BPoint(r.left + 8, r.top + 8), 28, accent);
		else if (t.icon != NULL) {
			SetDrawingMode(B_OP_ALPHA);
			SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
			DrawBitmap(t.icon, BPoint(r.left + 6, r.top + 6));
			SetDrawingMode(B_OP_COPY);
		} else {
			// letter tile for apps without an icon
			SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
			BFont f(be_bold_font);
			f.SetSize(20);
			SetFont(&f);
			BString letter;
			letter << t.label.ByteAt(0);
			letter.ToUpper();
			DrawString(letter.String(), BPoint(r.left + 15, r.top + 29));
		}
		if (t.running) {
			SetHighColor(t.active ? accent : mark);
			FillRect(BRect(r.left + 13, r.bottom + 4, r.left + 30, r.bottom + 6));
		}
	}
}


void
DockView::MouseMoved(BPoint where, uint32, const BMessage*)
{
	int32 h = TileAt(where);
	if (h != fHover) {
		fHover = h;
		Invalidate();
		if (h >= 0)
			SetToolTip(fTiles[h].label.String());
		else
			SetToolTip((const char*)NULL);
	}
}


void
DockView::Activate(const Tile& tile)
{
	if (tile.isStart) {
		BMessenger launcher(kLauncherSignature);
		if (launcher.IsValid())
			launcher.SendMessage('togl');
		else
			be_roster->Launch(kLauncherSignature);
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


void
DockView::MouseDown(BPoint where)
{
	int32 i = TileAt(where);
	if (i < 0)
		return;
	BMessage* current = Window()->CurrentMessage();
	int32 buttons = 0;
	current->FindInt32("buttons", &buttons);
	if (fTiles[i].isStart && (buttons & B_SECONDARY_MOUSE_BUTTON) != 0) {
		BPopUpMenu* menu = PopupMenuBuilder::Build();
		BPoint screenPoint = ConvertToScreen(BPoint(TileRect(i).left, 0));
		BMenuItem* chosen =
			menu->Go(screenPoint, false, true, BRect(screenPoint, screenPoint), false);
		if (chosen != NULL)
			HandleMenuResult(chosen->Message());
		delete menu;
		return;
	}
	Activate(fTiles[i]);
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
	default:
		BView::MessageReceived(m);
	}
}


class DockWindow : public BWindow {
public:
	DockWindow()
		:
		BWindow(BRect(0, 0, 400, 66), "Nocturne Dock", B_NO_BORDER_WINDOW_LOOK,
			B_FLOATING_ALL_WINDOW_FEEL,
			B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_AVOID_FOCUS | B_ASYNCHRONOUS_CONTROLS,
			B_ALL_WORKSPACES)
	{
		AddChild(new DockView());
	}
};


// --------------------------------------------------------------- top bar

class TopBarView : public BView {
public:
	TopBarView(BRect frame)
		:
		BView(frame, "topbar", B_FOLLOW_LEFT_RIGHT, B_WILL_DRAW | B_PULSE_NEEDED),
		fHover(-1)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	virtual void
	AttachedToWindow()
	{
		be_roster->StartWatching(BMessenger(this), B_REQUEST_ACTIVATED);
		Window()->SetPulseRate(1000000);
	}

	virtual void
	Pulse()
	{
		Invalidate();
	}

	virtual void
	MessageReceived(BMessage* m)
	{
		if (m->what == B_SOME_APP_ACTIVATED)
			Invalidate();
		else
			BView::MessageReceived(m);
	}

	virtual void
	Draw(BRect)
	{
		rgb_color panel = ui_color(B_MENU_BACKGROUND_COLOR);
		rgb_color line = ui_color(B_CONTROL_BORDER_COLOR);
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		rgb_color dim = tint_color(text, text.IsLight() ? B_DARKEN_2_TINT : B_LIGHTEN_2_TINT);
		rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
		BRect b = Bounds();
		SetHighColor(panel);
		FillRect(b);
		SetHighColor(line);
		StrokeLine(BPoint(0, b.bottom), BPoint(b.right, b.bottom));

		DrawLeaf(this, BPoint(12, 6), 18, accent);

		app_info info;
		BString name = "Tracker";
		if (be_roster->GetActiveAppInfo(&info) == B_OK) {
			BEntry e(&info.ref);
			char n[B_FILE_NAME_LENGTH];
			if (e.GetName(n) == B_OK)
				name = n;
		}
		BFont bold(be_bold_font);
		bold.SetSize(13);
		SetFont(&bold);
		SetHighColor(text);
		DrawString(name.String(), BPoint(42, 20));

		// clock
		BFont plain(be_plain_font);
		plain.SetSize(13);
		SetFont(&plain);
		time_t now = time(NULL);
		struct tm* t = localtime(&now);
		char buffer[32];
		strftime(buffer, sizeof(buffer), "%a %H:%M", t);
		float w = StringWidth(buffer);
		SetHighColor(text);
		DrawString(buffer, BPoint(b.right - w - 16, 20));

		// status glyphs: wifi arcs, speaker, battery
		float x = b.right - w - 16 - 30;
		SetHighColor(dim);
		StrokeRect(BRect(x - 42, 10, x - 24, 20));
		FillRect(BRect(x - 41, 11, x - 33, 19));
		StrokeLine(BPoint(x - 23, 13), BPoint(x - 23, 17));
		StrokeLine(BPoint(x - 66, 10), BPoint(x - 60, 10));
		StrokeLine(BPoint(x - 66, 10), BPoint(x - 66, 20));
		StrokeLine(BPoint(x - 66, 20), BPoint(x - 60, 20));
		StrokeArc(BPoint(x - 90, 19), 8, 8, 40, 100);
		StrokeArc(BPoint(x - 90, 19), 5, 5, 40, 100);

		// workspaces
		int32 count = count_workspaces();
		int32 cur = current_workspace();
		float wx = x - 90 - 24 - count * 18;
		for (int32 i = 0; i < count; i++) {
			BRect r(wx + i * 18, 10, wx + i * 18 + 14, 20);
			if (i == cur) {
				SetHighColor(accent);
				FillRect(r);
			} else {
				SetHighColor(i == fHover ? dim : tint_color(line, B_LIGHTEN_1_TINT));
				StrokeRect(r);
			}
		}
		fWorkspacesLeft = wx;
	}

	virtual void
	MouseMoved(BPoint where, uint32, const BMessage*)
	{
		int32 h = _WorkspaceAt(where);
		if (h != fHover) {
			fHover = h;
			Invalidate();
		}
	}

	virtual void
	MouseDown(BPoint where)
	{
		int32 buttons = 0;
		Window()->CurrentMessage()->FindInt32("buttons", &buttons);
		if (where.x < 36) {
			BPopUpMenu* menu = PopupMenuBuilder::Build();
			BPoint p = ConvertToScreen(BPoint(4, 30));
			BMenuItem* chosen = menu->Go(p, false, true, BRect(p, p), false);
			if (chosen != NULL)
				HandleMenuResult(chosen->Message());
			delete menu;
			return;
		}
		int32 w = _WorkspaceAt(where);
		if (w >= 0)
			activate_workspace(w);
	}

private:
	int32
	_WorkspaceAt(BPoint where) const
	{
		int32 count = count_workspaces();
		for (int32 i = 0; i < count; i++) {
			BRect r(fWorkspacesLeft + i * 18, 6, fWorkspacesLeft + i * 18 + 16, 24);
			if (r.Contains(where))
				return i;
		}
		return -1;
	}

	int32 fHover;
	float fWorkspacesLeft = 0;
};


class TopBarWindow : public BWindow {
public:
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

// Windows that open or are dragged with their tab under the top bar are moved down below it.
// Nothing in Haiku lets a window ask for a reserved edge, so the dock looks at the window list.
static void
KeepWindowsBelowTopBar(team_id ownTeam)
{
	int32 count = 0;
	int32* tokens = get_token_list(-1, &count);
	if (tokens == NULL)
		return;

	for (int32 i = 0; i < count; i++) {
		client_window_info* info = get_window_info(tokens[i]);
		if (info == NULL)
			continue;
		bool movable = (info->flags & B_NOT_MOVABLE) == 0;
		bool visible = info->show_hide_level <= 0 && !info->is_mini;
		bool hasTab = info->tab_height > 0;
		float tabTop = info->window_top - info->border_size - info->tab_height;
		if (info->team != ownTeam && movable && visible && hasTab && tabTop < kTopBarHeight) {
			BRect frame(
				info->window_left, info->window_top, info->window_right, info->window_bottom);
			frame.OffsetBy(0, kTopBarHeight - tabTop);

			// the same message as "hey <app> set Frame of Window <name> to <rect>"
			BMessage move(B_SET_PROPERTY);
			move.AddRect("data", frame);
			move.AddSpecifier("Frame");
			move.AddSpecifier("Window", info->name);
			BMessenger(NULL, info->team).SendMessage(&move);
		}
		free(info);
	}
	free(tokens);
}


class DockApp : public BApplication {
public:
	DockApp()
		:
		BApplication(kSignature),
		fGuard(NULL)
	{
	}

	virtual ~DockApp()
	{
		delete fGuard;
	}

	virtual void
	ReadyToRun()
	{
		// the top bar is window 0: that is the frame the Deskbar protocol reports
		(new TopBarWindow())->Show();
		DockWindow* dock = new DockWindow();
		dock->Show();
		fGuard =
			new BMessageRunner(BMessenger(this), new BMessage(kMsgGuardWindows), kGuardInterval);
	}

	virtual void
	MessageReceived(BMessage* message)
	{
		BMessage reply(B_REPLY);
		switch (message->what) {
		case kMsgGuardWindows:
			KeepWindowsBelowTopBar(Team());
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
	BMessageRunner* fGuard;
};


int
main()
{
	// One instance only.
	if (BMessenger(kSignature).IsValid())
		return 0;
	DockApp app;
	app.Run();
	return 0;
}
