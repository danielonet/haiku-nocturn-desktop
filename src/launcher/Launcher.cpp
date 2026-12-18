/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Launcher: a 720px search box near the top of the screen. Results
// come from live BFS queries (apps, mail, people, files) plus a few built-in
// actions. Arrow keys move, Enter opens, Tab switches group, Esc closes.
// With nothing typed it shows the installed applications as a grid of named folders; typing
// narrows the folders to the ones that hold a matching application. A folder opens as the real
// folder of shortcuts in a Tracker window.
// Run it again (or bind it to a key in Shortcuts) to show or hide it.

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <map>
#include <string>

#include <Application.h>
#include <Bitmap.h>
#include <Directory.h>
#include <Entry.h>
#include <FindDirectory.h>
#include <Font.h>
#include <MessageRunner.h>
#include <Menu.h>
#include <MenuItem.h>
#include <Messenger.h>
#include <Node.h>
#include <NodeInfo.h>
#include <OS.h>
#include <ObjectList.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Query.h>
#include <Roster.h>
#include <Screen.h>
#include <TextControl.h>
#include <TextView.h>
#include <View.h>
#include <Volume.h>
#include <VolumeRoster.h>
#include <Window.h>

#include "GlassPanel.h"
#include "NocturneApps.h"
#include "NocturneLog.h"
#include "NocturneSettings.h"
#include "NocturneSystemIcons.h"

using namespace Nocturne;

static const char* kSignature = "application/x-vnd.Nocturne-Launcher";

enum {
	kMsgQueryChanged = 'qchg',
	kMsgQueryUpdate = 'qupd',
	kMsgStartSearch = 'qsrt',
	kMsgSearchDone = 'qdon',
	kMsgCatalogReady = 'ctlg',
	kWidth = 720,
	kRowHeight = 50,
	kHeaderHeight = 22,
	kInputHeight = 66,
	kChipsHeight = 50,
	kFooterHeight = 34,
	kMaxPerGroup = 5,
	kMaxScannedPerGroup = 200,
	kMinQueryLength = 2,
	// a search for two letters matches a lot of the disk: give people time to type the third
	kShortQueryDelay = 2000000,
	kQueryDelay = 100000,
	kFolderColumns = 4,
	kFolderMargin = 22,
	kFolderGap = 12,
	kFolderHeight = 138,
	kFolderWidth = 112,
	kFolderBodyHeight = 84,
	kFolderTabHeight = 10,
	kFolderTop = 8,
	kGlyphSize = 40,
	// the Nocturne icon of a folder: it fills the left of the folder, the application icons stay
	// in the column on the right
	kFolderIconSize = 56,
	// the catalog is scanned again when the launcher opens and the last scan is older than this
	kCatalogMaxAge = 60000000,
	kShowGraceTime = 400000
};


enum Group {
	kApps,
	kMail,
	kPeople,
	kFiles,
	kActionGroup,
	kGroupCount
};


static const char* kGroupTitles[kGroupCount] = {"APPS", "MAIL", "PEOPLE", "FILES", "ACTIONS"};
static const char* kGroupKeys[kGroupCount] = {"apps", "mail", "people", "files", "actions"};

struct Result {
	Group group;
	BString title;
	BString subtitle;
	entry_ref ref;
	int32 action; // >= 0: built-in action
	BBitmap* icon;
};


static BBitmap*
IconFor(const entry_ref& ref, icon_size size = B_LARGE_ICON)
{
	BBitmap* systemIcon = Nocturne::SystemIconFor(ref, size);
	if (systemIcon != NULL)
		return systemIcon;

	BBitmap* icon = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGBA32);
	if (BNodeInfo::GetTrackerIcon(&ref, icon, size) != B_OK) {
		delete icon;
		return NULL;
	}
	return icon;
}


// Built-in actions.
struct Action {
	const char* title;
	const char* subtitle;
	const char* signature;
	const char* path;
};


static const Action kActions[] = {
	{"Open Nocturne Settings", "Palette, layout, launcher, screen saver",
		"application/x-vnd.Nocturne-Settings", NULL},
	{"Open Appearance", "Haiku preferences: fonts, colors, look and feel",
		"application/x-vnd.Haiku-Appearance", NULL},
	{"Open Shortcuts", "Haiku preferences: key bindings", "application/x-vnd.Haiku-Shortcuts",
		NULL},
	{"Open Terminal", "Command line", "application/x-vnd.Haiku-Terminal", NULL},
	{"Open the Home folder", "Tracker", NULL, "/boot/home"},
	{"Restart", "Restart the computer", NULL, "restart"},
	{"Shut down", "Turn the computer off", NULL, "shutdown"},
};
static const int32 kActionCount = sizeof(kActions) / sizeof(kActions[0]);

static BBitmap*
IconForAction(const Action& action)
{
	entry_ref ref;
	if (action.signature != NULL) {
		if (be_roster->FindApp(action.signature, &ref) != B_OK)
			return NULL;
		return IconFor(ref);
	}
	if (strcmp(action.path, "restart") == 0 || strcmp(action.path, "shutdown") == 0) {
		// these have no file of their own: use the boot volume's icon
		BVolume boot;
		BVolumeRoster().GetBootVolume(&boot);
		BBitmap* icon = new BBitmap(BRect(0, 0, B_LARGE_ICON - 1, B_LARGE_ICON - 1), B_RGBA32);
		if (boot.GetIcon(icon, B_LARGE_ICON) != B_OK) {
			delete icon;
			return NULL;
		}
		return icon;
	}
	if (get_ref_for_path(action.path, &ref) != B_OK)
		return NULL;
	return IconFor(ref);
}


// The first color with the given percent of the second mixed in.
static rgb_color
MixColor(rgb_color first, rgb_color second, int32 percent)
{
	rgb_color result = first;
	result.red = static_cast<uint8>((first.red * (100 - percent) + second.red * percent) / 100);
	result.green
		= static_cast<uint8>((first.green * (100 - percent) + second.green * percent) / 100);
	result.blue = static_cast<uint8>((first.blue * (100 - percent) + second.blue * percent) / 100);
	return result;
}


// The color of the search field: the panel with a little of the text color in it.
static rgb_color
FieldColor()
{
	return MixColor(ui_color(B_MENU_BACKGROUND_COLOR), ui_color(B_MENU_ITEM_TEXT_COLOR), 10);
}


class LauncherWindow;

class ResultView : public BView {
public:
	ResultView(LauncherWindow* owner);
	virtual ~ResultView();
	virtual void Draw(BRect update);
	virtual void MouseDown(BPoint where);
	virtual void MouseMoved(BPoint where, uint32 transit, const BMessage*);
	void SetResults(const BObjectList<Result, true>& results, const char* queryText);
	void Move(int32 delta);
	void SelectNextGroup();
	void OpenSelected();
	void SetSearching(bool searching);

	void
	SetGroupFilter(int32 group)
	{
		fFilter = group;
		Rebuild();
	}

	float PreferredHeight() const;

	bool
	IsEmpty() const
	{
		return fRowCount == 0;
	}

	bool
	IsSearching() const
	{
		return fSearching;
	}

private:
	void Rebuild();
	BRect RowRect(int32 visibleIndex, int32* groupHeaderAbove) const;

	struct Row {
		bool header;
		int32 result;
		Group group;
	};

	LauncherWindow* fOwner;
	BObjectList<Result, true> fAll;
	BObjectList<Result, false> fShown;
	Row* fRows;
	int32 fRowCount;
	int32 fSelected; // index into fRows
	int32 fFilter; // -1 all
	BString fFooter;
	bool fSearching;
};


// The installed applications, as a grid of folders or, once a folder is open, as a list.
class FolderView : public BView {
public:
	FolderView(LauncherWindow* owner);
	virtual ~FolderView();
	virtual void Draw(BRect update);
	virtual void MouseDown(BPoint where);
	virtual void MouseMoved(BPoint where, uint32 transit, const BMessage*);
	virtual void MouseUp(BPoint where);

	void SetCatalog(const Nocturne::AppCatalog* catalog);
	void SetQuery(const char* query);
	void Reset();
	bool HasContent() const;
	void Move(int32 deltaX, int32 deltaY);
	void OpenSelected();
	float PreferredHeight() const;
	void Select(int32 group);
	// The most the view may grow to; what does not fit scrolls with the mouse wheel.
	void SetMaxHeight(float height);
	virtual void MessageReceived(BMessage* message);

	// Renaming a folder in place, from its context menu or with F2.
	void BeginRename();
	void CommitRename();
	void CancelRename();
	bool IsEditing() const;

private:
	struct Folder {
		int32 group;
		int32 total;
		BObjectList<const Nocturne::AppEntry, false> apps;

		Folder()
			:
			apps(10)
		{
		}
	};

	void _Rebuild();
	BRect _TileRect(int32 index) const;
	int32 _IndexAt(BPoint where) const;
	void _DrawTile(const Folder* folder, BRect rect, bool selected);
	void _DrawIcon(const Nocturne::AppEntry* app, BRect rect);
	void _DrawScrollIndicator();
	void _DrawPlusTile(BRect rect, bool selected);
	static bool _IsFileDrag(const BMessage* message);
	void _DrawDrag();
	bool _HasPlusTile() const;
	int32 _TileCount() const;
	const Nocturne::AppEntry* _AppIconAt(int32 index, BPoint where) const;
	void _FolderMenu(int32 index, BPoint where);
	void _NewFolder();
	float _ContentHeight() const;
	void _ClampScroll();
	void _ScrollToSelected();

private:
	LauncherWindow* fOwner;
	const Nocturne::AppCatalog* fCatalog;
	BString fQuery;
	BObjectList<Folder, true> fFolders;
	int32 fSelected;
	BTextControl* fEditor;
	int32 fEditGroup;
	BString fNote;
	// a press on a folder or on one of the application icons on it: it opens the folder on
	// release, or drags the folder (to another place in the order) or the application (to
	// another folder) once the mouse has moved
	int32 fPressIndex;
	const Nocturne::AppEntry* fPressApp;
	BPoint fPressPoint;
	BPoint fDragPoint;
	bool fDragging;
	int32 fDropIndex;
	// the folder that files dragged in from outside are over, -1 for none
	int32 fRefDropIndex;
	float fMaxHeight;
	float fScrollY;
};


class InputView : public BTextView {
public:
	InputView(BRect frame, LauncherWindow* owner);
	virtual void InsertText(
		const char* text, int32 length, int32 offset, const text_run_array* runs);
	virtual void DeleteText(int32 start, int32 finish);

private:
	LauncherWindow* fOwner;
};


class LauncherWindow : public BWindow {
public:
	LauncherWindow();

	virtual bool
	QuitRequested()
	{
		Hide();
		return false;
	}

	NOCTURNE_GUARDED_DISPATCH_TO(_Dispatch, "LauncherWindow")
	void _Dispatch(BMessage* message, BHandler* handler);
	virtual void MessageReceived(BMessage* message);
	virtual void WindowActivated(bool active);
	void Toggle();
	void QueryChanged();
	void FoldersChanged();
	status_t RenameFolder(int32 group, const char* name);
	// Shows the folder of a group in Tracker and closes the launcher.
	void OpenFolder(int32 group);
	// Shaping the folders: each is saved at once. CreateFolder() returns the new group.
	int32 CreateFolder();
	void SetFolderIcon(int32 group, const char* icon);
	void MoveFolder(int32 group, int32 position);
	void DeleteFolder(int32 group);
	void MoveApp(const Nocturne::AppEntry* app, int32 group);
	void AddItems(int32 group, BMessage* refs);
	void FocusInput();

	void
	Close()
	{
		Hide();
	}

	// the blurred copy of the desktop behind the window, see GlassPanel.h
	const BBitmap*
	Backdrop() const
	{
		return fBackdrop;
	}

	Settings fSettings;

private:
	void _TextChanged();
	void _StartSearch();
	void _SearchDone(BMessage* message);
	void _ShowResults();
	void _ClearResults();
	void _StartCatalogScan();
	bool _FoldersWanted() const;
	bool _EmptyQuery() const;
	void _SetVisible(BView* view, bool& shown, bool visible);

	InputView* fInput;
	FolderView* fFolders;
	ResultView* fResults;

	BObjectList<Result, true> fResultList;
	BQuery* fLiveQuery[kGroupCount];
	BMessageRunner* fSearchTimer;
	bool fSearching;
	bool fSearchWanted;
	int32 fLatestGeneration;
	// bumped on every change of the text; the search thread reads it to give up early
	Nocturne::AppCatalog* fCatalog;
	bool fScanning;
	bigtime_t fScanTime;
	bigtime_t fShownTime;
	BBitmap* fBackdrop;
	bool fResultsShown;
	bool fFoldersShown;
};


// ---------------------------------------------------------------- input

InputView::InputView(BRect frame, LauncherWindow* owner)
	:
	BTextView(frame, "query", BRect(0, 0, frame.Width(), frame.Height()), B_FOLLOW_LEFT_RIGHT,
		B_WILL_DRAW),
	fOwner(owner)
{
	BFont font(be_plain_font);
	font.SetSize(22);
	SetFontAndColor(&font);
	// the search field is the one solid part of the glass: a text view cannot be see-through
	SetViewColor(FieldColor());
	SetLowColor(FieldColor());
	SetHighUIColor(B_MENU_ITEM_TEXT_COLOR);
	MakeResizable(false);
	SetWordWrap(false);
}


void
InputView::InsertText(const char* text, int32 length, int32 offset, const text_run_array* runs)
{
	// single line
	if (length > 0 && memchr(text, '\n', length) != NULL)
		return;
	BTextView::InsertText(text, length, offset, runs);
	fOwner->QueryChanged();
}


void
InputView::DeleteText(int32 start, int32 finish)
{
	BTextView::DeleteText(start, finish);
	fOwner->QueryChanged();
}


// -------------------------------------------------------------- results

ResultView::ResultView(LauncherWindow* owner)
	:
	BView(BRect(0, 0, kWidth - 1, 100), "results", B_FOLLOW_ALL, B_WILL_DRAW),
	fOwner(owner),
	fAll(20),
	fShown(20),
	fRows(NULL),
	fRowCount(0),
	fSelected(0),
	fFilter(-1),
	fSearching(false)
{
	// the view paints the glass itself, see Draw()
	SetViewColor(B_TRANSPARENT_COLOR);
}


ResultView::~ResultView()
{
	delete[] fRows;
}


void
ResultView::SetSearching(bool searching)
{
	if (fSearching == searching)
		return;
	fSearching = searching;
	Invalidate();
}


void
ResultView::SetResults(const BObjectList<Result, true>& results, const char* queryText)
{
	fAll.MakeEmpty();
	for (int32 i = 0; i < results.CountItems(); i++) {
		Result* r = results.ItemAt(i);
		Result* copy = new Result(*r);
		copy->icon = r->icon != NULL ? new BBitmap(r->icon) : NULL;
		fAll.AddItem(copy);
	}
	fFooter = "";
	if (queryText[0] != '\0')
		fFooter << "BFS  (name==\"*" << queryText << "*\")";
	Rebuild();
}


void
ResultView::Rebuild()
{
	fShown.MakeEmpty();
	delete[] fRows;
	fRows = new Row[fAll.CountItems() + kGroupCount + 1];
	fRowCount = 0;
	for (int32 g = 0; g < kGroupCount; g++) {
		if (fFilter >= 0 && g != fFilter)
			continue;
		bool any = false;
		int32 count = 0;
		for (int32 i = 0; i < fAll.CountItems(); i++) {
			Result* r = fAll.ItemAt(i);
			if (r->group != g || count >= kMaxPerGroup)
				continue;
			if (!any) {
				fRows[fRowCount].header = true;
				fRows[fRowCount].group = (Group)g;
				fRows[fRowCount++].result = -1;
				any = true;
			}
			fShown.AddItem(r);
			fRows[fRowCount].header = false;
			fRows[fRowCount].group = (Group)g;
			fRows[fRowCount++].result = fShown.CountItems() - 1;
			count++;
		}
	}
	fSelected = 0;
	while (fSelected < fRowCount && fRows[fSelected].header)
		fSelected++;
	if (Window() != NULL && Window()->LockLooper()) {
		Invalidate();
		Window()->UnlockLooper();
	}
}


float
ResultView::PreferredHeight() const
{
	float h = 0;
	for (int32 i = 0; i < fRowCount; i++)
		h += fRows[i].header ? kHeaderHeight : kRowHeight;
	return h + 12;
}


void
ResultView::Draw(BRect update)
{
	rgb_color text = ui_color(B_MENU_ITEM_TEXT_COLOR);
	rgb_color dim = tint_color(text, text.IsLight() ? B_DARKEN_2_TINT : B_LIGHTEN_2_TINT);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	BFont small(be_plain_font);
	small.SetSize(11);
	BFont title(be_plain_font);
	title.SetSize(14);
	BFont sub(be_plain_font);
	sub.SetSize(12);
	font_height fh;

	DrawGlassBase(this, fOwner->Backdrop(), ui_color(B_MENU_BACKGROUND_COLOR));

	float y = 6;
	for (int32 i = 0; i < fRowCount; i++) {
		if (fRows[i].header) {
			SetHighColor(dim);
			SetFont(&small);
			DrawString(kGroupTitles[fRows[i].group], BPoint(22, y + 15));
			y += kHeaderHeight;
			continue;
		}
		Result* r = fShown.ItemAt(fRows[i].result);
		BRect row(0, y, Bounds().right, y + kRowHeight - 1);
		if (i == fSelected) {
			SetHighColor(text.red, text.green, text.blue, 30);
			FillRoundRect(row.InsetByCopy(8, 1), 10, 10);
			SetHighColor(accent);
			FillRoundRect(BRect(row.left + 8, row.top + 9, row.left + 10, row.bottom - 9), 1, 1);
		}
		// the icon in a soft white box, as in the dock
		BRect tileRect(22, y + 5, 22 + 39, y + 44);
		SetHighColor(255, 255, 255, 40);
		FillRoundRect(tileRect, 11, 11);
		SetHighColor(255, 255, 255, 87);
		StrokeRoundRect(tileRect.InsetByCopy(0.5f, 0.5f), 11, 11);
		if (r->icon != NULL) {
			DrawBitmap(r->icon, BPoint(tileRect.left + 4, tileRect.top + 4));
		} else {
			SetHighColor(text);
			SetFont(&title);
			BString letter;
			letter << r->title.ByteAt(0);
			letter.ToUpper();
			DrawString(letter.String(), BPoint(tileRect.left + 14, tileRect.top + 26));
		}
		SetHighColor(text);
		SetFont(&title);
		BString t(r->title);
		TruncateString(&t, B_TRUNCATE_END, row.Width() - 160);
		DrawString(t.String(), BPoint(74, y + 21));
		SetHighColor(dim);
		SetFont(&sub);
		BString s(r->subtitle);
		TruncateString(&s, B_TRUNCATE_END, row.Width() - 160);
		DrawString(s.String(), BPoint(74, y + 39));
		if (i == fSelected) {
			SetFont(&small);
			SetHighColor(dim);
			DrawString("open", BPoint(row.right - 52, y + 28));
		}
		y += kRowHeight;
	}
	if (fRowCount == 0) {
		SetHighColor(dim);
		SetFont(&sub);
		DrawString(
			fSearching ? "Searching\xE2\x80\xA6" : "Type to search apps, mail, people and files.",
			BPoint(22, 30));
	} else if (fSearching) {
		// results of the earlier text are still shown while the new search runs
		SetHighColor(dim);
		SetFont(&small);
		DrawString("Searching\xE2\x80\xA6", BPoint(Bounds().right - 90, 15));
	}
	(void)fh;
}


BRect
ResultView::RowRect(int32 index, int32*) const
{
	float y = 6;
	for (int32 i = 0; i < index; i++)
		y += fRows[i].header ? kHeaderHeight : kRowHeight;
	return BRect(0, y, Bounds().right, y + (fRows[index].header ? kHeaderHeight : kRowHeight) - 1);
}


void
ResultView::MouseMoved(BPoint where, uint32, const BMessage*)
{
	for (int32 i = 0; i < fRowCount; i++) {
		if (!fRows[i].header && RowRect(i, NULL).Contains(where)) {
			if (i != fSelected) {
				fSelected = i;
				Invalidate();
			}
			return;
		}
	}
}


void
ResultView::MouseDown(BPoint where)
{
	for (int32 i = 0; i < fRowCount; i++) {
		if (!fRows[i].header && RowRect(i, NULL).Contains(where)) {
			fSelected = i;
			OpenSelected();
			return;
		}
	}
}


void
ResultView::Move(int32 delta)
{
	if (fRowCount == 0)
		return;
	int32 i = fSelected;
	do {
		i += delta;
		if (i < 0 || i >= fRowCount)
			return;
	} while (fRows[i].header);
	fSelected = i;
	Invalidate();
}


void
ResultView::SelectNextGroup()
{
	if (fRowCount == 0)
		return;
	Group current = fRows[fSelected].group;
	for (int32 i = fSelected + 1; i < fRowCount; i++) {
		if (!fRows[i].header && fRows[i].group != current) {
			fSelected = i;
			Invalidate();
			return;
		}
	}
	fSelected = 0;
	while (fSelected < fRowCount && fRows[fSelected].header)
		fSelected++;
	Invalidate();
}


void
ResultView::OpenSelected()
{
	if (fSelected < 0 || fSelected >= fRowCount || fRows[fSelected].header)
		return;
	Result* r = fShown.ItemAt(fRows[fSelected].result);
	if (r == NULL)
		return;
	fOwner->Close();
	if (r->action >= 0) {
		const Action& a = kActions[r->action];
		if (a.signature != NULL)
			be_roster->Launch(a.signature);
		else if (strcmp(a.path, "restart") == 0)
			system("shutdown -r &");
		else if (strcmp(a.path, "shutdown") == 0)
			system("shutdown &");
		else {
			entry_ref ref;
			if (get_ref_for_path(a.path, &ref) == B_OK)
				be_roster->Launch(&ref);
		}
		return;
	}
	be_roster->Launch(&r->ref);
}


// -------------------------------------------------------------- folder glyphs

// The glyphs a person can pick for a folder, as the table names them.
static const char* const kGlyphs[][2] = {
	{"globe", "Globe"},
	{"speaker", "Speaker"},
	{"camera", "Camera"},
	{"keyboard", "Keyboard"},
	{"wrench", "Wrench"},
	{"disk", "Disk"},
	{"box", "Box"},
	{"gear", "Gear"},
	{"gamepad", "Game pad"},
	{"leaf", "Leaf"},
	{"toolbox", "Toolbox"},
	{"folder", "Folder"},
	{"none", "No icon"}
};


// Where the icon of an application sits on a folder tile: a column on the right next to the
// glyph, or a row in the middle when the folder has no glyph. The icons are 32 pixels, so the
// cells are 32 pixels (drawn as they are) or 16 pixels (exactly half): any other size would
// scale them and blur the edges.
static BRect
PreviewCell(BRect tile, int32 index, int32 count, bool glyph)
{
	float top = tile.top + kFolderTabHeight;
	if (glyph) {
		float cellTop = top + 6 + index * 26 + 3;
		return BRect(tile.right - 14 - 20, cellTop, tile.right - 14 - 5, cellTop + 15);
	}
	float total = count * 32 + (count - 1) * 12;
	float left = floorf((tile.left + tile.right - total) / 2) + index * 44;
	float cellTop = top + floorf((kFolderBodyHeight - 32) / 2);
	return BRect(left, cellTop, left + 31, cellTop + 31);
}


// The Nocturne icon of a folder glyph (data/Nocturne/system-icons/folder-NAME.hvif), kept once
// loaded. NULL when there is none: the flat glyph is drawn instead.
static const BBitmap*
FolderIconFor(const char* key)
{
	static std::map<std::string, BBitmap*> sIcons;
	std::map<std::string, BBitmap*>::iterator found = sIcons.find(key);
	if (found != sIcons.end())
		return found->second;

	BString name("folder-");
	name << key;
	BBitmap* icon = Nocturne::SystemIconNamed(name.String(), kFolderIconSize);
	sIcons[key] = icon;
	return icon;
}


// Draws the glyph of a folder in a square of the given size at a point: "accent" for the shapes,
// "cut" for what is cut out of them. The glyphs are drawn on a grid of 40 by 40, so a size of
// 40 puts every edge on a whole pixel.
static void
DrawGroupGlyph(BView* view, const char* key, BPoint at, float size, rgb_color accent,
	rgb_color cut)
{
	float scale = size / 40;
	rgb_color light = tint_color(accent, B_LIGHTEN_1_TINT);
	rgb_color dark = tint_color(accent, B_DARKEN_2_TINT);
	BString name(key);
	if (name == "none")
		return;

	auto point = [&](float x, float y) {
		return BPoint(at.x + x * scale, at.y + y * scale);
	};
	auto rect = [&](float left, float top, float right, float bottom) {
		return BRect(at.x + left * scale, at.y + top * scale, at.x + right * scale,
			at.y + bottom * scale);
	};

	view->SetDrawingMode(B_OP_COPY);
	view->SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
	view->SetPenSize(2 * scale);
	view->SetHighColor(accent);

	if (name == "globe") {
		view->StrokeEllipse(point(18, 21), 15 * scale, 15 * scale);
		view->StrokeEllipse(point(18, 21), 6 * scale, 15 * scale);
		view->StrokeLine(point(3, 21), point(33, 21));
		view->StrokeLine(point(6, 13), point(30, 13));
		view->StrokeLine(point(6, 29), point(30, 29));
	} else if (name == "speaker") {
		view->FillRect(rect(4, 15, 10, 25));
		view->FillTriangle(point(9, 15), point(19, 7), point(19, 33));
		view->FillTriangle(point(9, 25), point(19, 7), point(19, 33));
		view->StrokeArc(point(20, 20), 8 * scale, 8 * scale, -45, 90);
		view->StrokeArc(point(20, 20), 14 * scale, 14 * scale, -45, 90);
	} else if (name == "camera") {
		view->FillRect(rect(13, 6, 25, 12));
		view->FillRoundRect(rect(3, 10, 37, 33), 4 * scale, 4 * scale);
		view->SetHighColor(cut);
		view->FillEllipse(point(20, 22), 8 * scale, 8 * scale);
		view->SetHighColor(light);
		view->StrokeEllipse(point(20, 22), 5 * scale, 5 * scale);
	} else if (name == "keyboard") {
		view->FillRoundRect(rect(2, 10, 38, 31), 4 * scale, 4 * scale);
		view->SetHighColor(cut);
		for (int32 row = 0; row < 2; row++) {
			for (int32 key = 0; key < 6; key++) {
				float x = 6 + key * 5.2f + (row == 1 ? 2.5f : 0);
				view->FillRect(rect(x, 13.5f + row * 5, x + 3, 16 + row * 5));
			}
		}
		view->FillRect(rect(10, 23.5f, 30, 26));
	} else if (name == "wrench") {
		view->SetPenSize(5 * scale);
		view->StrokeLine(point(8, 33), point(24, 17));
		view->SetPenSize(2 * scale);
		view->FillEllipse(point(27, 13), 9 * scale, 9 * scale);
		view->SetHighColor(cut);
		view->FillTriangle(point(27, 13), point(37, 5), point(37, 13));
	} else if (name == "disk") {
		view->FillRoundRect(rect(6, 4, 34, 36), 4 * scale, 4 * scale);
		view->SetHighColor(cut);
		view->FillEllipse(point(20, 17), 9 * scale, 9 * scale);
		view->FillRect(rect(12, 30, 28, 32));
		view->SetHighColor(accent);
		view->FillEllipse(point(20, 17), 3 * scale, 3 * scale);
	} else if (name == "box") {
		view->SetHighColor(light);
		view->FillTriangle(point(20, 4), point(35, 12), point(20, 20));
		view->FillTriangle(point(20, 4), point(5, 12), point(20, 20));
		view->SetHighColor(accent);
		view->FillTriangle(point(5, 13), point(20, 21), point(20, 36));
		view->FillTriangle(point(5, 13), point(5, 28), point(20, 36));
		view->SetHighColor(dark);
		view->FillTriangle(point(35, 13), point(20, 21), point(20, 36));
		view->FillTriangle(point(35, 13), point(35, 28), point(20, 36));
	} else if (name == "gear") {
		view->SetPenSize(5 * scale);
		view->SetLineMode(B_BUTT_CAP, B_ROUND_JOIN);
		for (int32 tooth = 0; tooth < 8; tooth++) {
			float angle = tooth * M_PI / 4;
			view->StrokeLine(point(20 + 11 * cosf(angle), 20 + 11 * sinf(angle)),
				point(20 + 17 * cosf(angle), 20 + 17 * sinf(angle)));
		}
		view->FillEllipse(point(20, 20), 13 * scale, 13 * scale);
		view->SetHighColor(cut);
		view->FillEllipse(point(20, 20), 6 * scale, 6 * scale);
	} else if (name == "gamepad") {
		view->FillRoundRect(rect(2, 10, 38, 31), 9 * scale, 9 * scale);
		view->SetHighColor(cut);
		view->SetPenSize(3 * scale);
		view->StrokeLine(point(11, 15), point(11, 26));
		view->StrokeLine(point(6, 20.5f), point(16, 20.5f));
		view->FillEllipse(point(27, 18), 2.2f * scale, 2.2f * scale);
		view->FillEllipse(point(32, 23), 2.2f * scale, 2.2f * scale);
	} else if (name == "leaf") {
		// two curves from the stem to the tip, sampled into a polygon
		const BPoint curves[2][4] = {
			{point(6, 35), point(2, 14), point(18, 3), point(36, 4)},
			{point(36, 4), point(38, 22), point(26, 36), point(6, 35)}
		};
		BPoint outline[24];
		int32 count = 0;
		for (int32 curve = 0; curve < 2; curve++) {
			for (int32 step = 0; step < 12; step++) {
				float t = step / 12.0f;
				float u = 1 - t;
				outline[count].x = u * u * u * curves[curve][0].x
					+ 3 * u * u * t * curves[curve][1].x + 3 * u * t * t * curves[curve][2].x
					+ t * t * t * curves[curve][3].x;
				outline[count].y = u * u * u * curves[curve][0].y
					+ 3 * u * u * t * curves[curve][1].y + 3 * u * t * t * curves[curve][2].y
					+ t * t * t * curves[curve][3].y;
				count++;
			}
		}
		view->FillPolygon(outline, count);
		view->SetHighColor(cut);
		view->StrokeLine(point(5, 36), point(26, 14));
	} else if (name == "toolbox") {
		view->StrokeRoundRect(rect(13, 6, 27, 14), 3 * scale, 3 * scale);
		view->FillRoundRect(rect(3, 12, 37, 35), 4 * scale, 4 * scale);
		view->SetHighColor(cut);
		view->StrokeLine(point(3, 23), point(37, 23));
		view->FillRect(rect(17, 20, 23, 26));
	} else {
		// a plain folder
		view->FillRoundRect(rect(3, 7, 17, 15), 2 * scale, 2 * scale);
		view->FillRoundRect(rect(3, 11, 37, 33), 3 * scale, 3 * scale);
		view->SetHighColor(light);
		view->StrokeLine(point(5, 16), point(35, 16));
	}
	view->SetPenSize(1);
	view->SetLineMode(B_BUTT_CAP, B_MITER_JOIN);
}


// -------------------------------------------------------------- folders

FolderView::FolderView(LauncherWindow* owner)
	:
	BView(BRect(0, 0, kWidth - 1, 100), "folders", B_FOLLOW_NONE, B_WILL_DRAW),
	fOwner(owner),
	fCatalog(NULL),
	fFolders(12),
	fSelected(0),
	fEditor(NULL),
	fEditGroup(-1),
	fPressIndex(-1),
	fPressApp(NULL),
	fDragging(false),
	fDropIndex(-1),
	fRefDropIndex(-1),
	fMaxHeight(0),
	fScrollY(0)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


FolderView::~FolderView()
{
}


void
FolderView::SetCatalog(const Nocturne::AppCatalog* catalog)
{
	fCatalog = catalog;
	fPressIndex = -1;
	fPressApp = NULL;
	fDragging = false;
	fDropIndex = -1;
	_Rebuild();
}


void
FolderView::SetQuery(const char* query)
{
	fQuery = query;
	_Rebuild();
}


void
FolderView::Reset()
{
	fScrollY = 0;
	fQuery = "";
	_Rebuild();
}


bool
FolderView::HasContent() const
{
	return fFolders.CountItems() > 0;
}


// The tile with a plus after the last folder makes a new one. It is not there while a search
// narrows the folders, or inside a folder.
bool
FolderView::_HasPlusTile() const
{
	return fQuery.Length() == 0 && fCatalog != NULL;
}


int32
FolderView::_TileCount() const
{
	return fFolders.CountItems() + (_HasPlusTile() ? 1 : 0);
}


// Keeps the scrolled view inside what there is to show.
void
FolderView::_ClampScroll()
{
	float most = std::max(0.0f, _ContentHeight() - PreferredHeight());
	fScrollY = std::max(0.0f, std::min(fScrollY, most));
}


// After the selection moved with the keys: scrolls to the folder or row it is on.
void
FolderView::_ScrollToSelected()
{
	BRect rect = _TileRect(fSelected);
	float top = kFolderTop;
	float bottom = PreferredHeight() - 1;
	if (rect.top < top)
		fScrollY -= top - rect.top;
	else if (rect.bottom > bottom)
		fScrollY += rect.bottom - bottom;
	_ClampScroll();
}


// Tracker drags files as a message with refs; other programs use B_SIMPLE_DATA for the same.
bool
FolderView::_IsFileDrag(const BMessage* message)
{
	return (message->what == B_REFS_RECEIVED || message->what == B_SIMPLE_DATA)
		&& message->HasRef("refs");
}


void
FolderView::MessageReceived(BMessage* message)
{
	if (_IsFileDrag(message) && message->WasDropped()) {
		// files, applications or folders dragged in from Tracker land in the folder they are over
		fRefDropIndex = -1;
		Invalidate();
		int32 index = _IndexAt(ConvertFromScreen(message->DropPoint()));
		if (index >= 0 && index < fFolders.CountItems())
			fOwner->AddItems(fFolders.ItemAt(index)->group, message);
		return;
	}
	if (message->what != B_MOUSE_WHEEL_CHANGED) {
		BView::MessageReceived(message);
		return;
	}
	float delta = 0;
	if (message->FindFloat("be:wheel_delta_y", &delta) != B_OK || delta == 0)
		return;
	fScrollY += delta * 40;
	_ClampScroll();
	Invalidate();
}


void
FolderView::Select(int32 group)
{
	for (int32 i = 0; i < fFolders.CountItems(); i++) {
		if (fFolders.ItemAt(i)->group == group)
			fSelected = i;
	}
	Invalidate();
}


// The folders that hold an application whose name contains the text, with those applications.
void
FolderView::_Rebuild()
{
	// the same folder stays selected when the list changes under it
	int32 selectedGroup = -1;
	if (fFolders.ItemAt(fSelected) != NULL)
		selectedGroup = fFolders.ItemAt(fSelected)->group;
	fFolders.MakeEmpty();
	if (fCatalog != NULL) {
		for (int32 group = 0; group < fCatalog->CountGroups(); group++) {
			Folder* folder = new Folder;
			folder->group = group;
			folder->total = 0;
			for (int32 i = 0; i < fCatalog->CountApps(); i++) {
				const Nocturne::AppEntry* app = fCatalog->AppAt(i);
				if (app->group != group)
					continue;
				folder->total++;
				if (fQuery.Length() == 0 || app->name.IFindFirst(fQuery) >= 0)
					folder->apps.AddItem(app);
			}
			// a folder without applications is there, unless a search narrows the folders
			if (folder->apps.CountItems() == 0 && fQuery.Length() > 0) {
				delete folder;
				continue;
			}
			fFolders.AddItem(folder);
		}
	}
	fSelected = 0;
	for (int32 i = 0; i < fFolders.CountItems(); i++) {
		if (fFolders.ItemAt(i)->group == selectedGroup)
			fSelected = i;
	}
	if (Window() != NULL && Window()->LockLooper()) {
		Invalidate();
		fOwner->FoldersChanged();
		Window()->UnlockLooper();
	}
}


float
FolderView::PreferredHeight() const
{
	float height = _ContentHeight();
	return fMaxHeight > 0 ? std::min(height, fMaxHeight) : height;
}


void
FolderView::SetMaxHeight(float height)
{
	fMaxHeight = height;
	_ClampScroll();
}


float
FolderView::_ContentHeight() const
{
	int32 rows = (_TileCount() + kFolderColumns - 1) / kFolderColumns;
	return kFolderTop + rows * (kFolderHeight + kFolderGap);
}


BRect
FolderView::_TileRect(int32 index) const
{
	float width = (kWidth - 2 * kFolderMargin - (kFolderColumns - 1) * kFolderGap) / kFolderColumns;
	float left = kFolderMargin + (index % kFolderColumns) * (width + kFolderGap);
	float top = kFolderTop + (index / kFolderColumns) * (kFolderHeight + kFolderGap) - fScrollY;
	return BRect(floorf(left), top, floorf(left + width) - 1, top + kFolderHeight - 1);
}


int32
FolderView::_IndexAt(BPoint where) const
{
	for (int32 i = 0; i < _TileCount(); i++) {
		if (_TileRect(i).Contains(where))
			return i;
	}
	return -1;
}


void
FolderView::MouseMoved(BPoint where, uint32 transit, const BMessage* dragMessage)
{
	if (dragMessage != NULL && _IsFileDrag(dragMessage)) {
		int32 over = transit == B_EXITED_VIEW ? -1 : _IndexAt(where);
		if (over >= fFolders.CountItems())
			over = -1;
		if (over != fRefDropIndex) {
			fRefDropIndex = over;
			Invalidate();
		}
		return;
	}
	if (fRefDropIndex >= 0) {
		fRefDropIndex = -1;
		Invalidate();
	}
	if (fPressIndex >= 0) {
		const float kDragDistance = 6;
		if (!fDragging
			&& (fabsf(where.x - fPressPoint.x) > kDragDistance
				|| fabsf(where.y - fPressPoint.y) > kDragDistance)) {
			// the order of the folders is only theirs while none is left out by a search
			fDragging = fPressApp != NULL || fQuery.Length() == 0;
		}
		if (fDragging) {
			fDragPoint = where;
			int32 target = _IndexAt(where);
			int32 count = fFolders.CountItems();
			fDropIndex = -1;
			if (fPressApp != NULL) {
				if (target >= 0 && target < count
					&& fFolders.ItemAt(target)->group != fFolders.ItemAt(fPressIndex)->group)
					fDropIndex = target;
			} else if (target >= 0) {
				// over the plus tile: to the end
				target = std::min(target, count - 1);
				if (target != fPressIndex)
					fDropIndex = target;
			}
			Invalidate();
			return;
		}
	}
	int32 index = _IndexAt(where);
	if (index >= 0 && index != fSelected) {
		fSelected = index;
		Invalidate();
	}
}


void
FolderView::MouseUp(BPoint)
{
	if (fPressIndex < 0)
		return;
	int32 pressed = fPressIndex;
	const Nocturne::AppEntry* app = fPressApp;
	bool dragging = fDragging;
	int32 drop = fDropIndex;
	fPressIndex = -1;
	fPressApp = NULL;
	fDragging = false;
	fDropIndex = -1;
	Invalidate();

	if (!dragging) {
		fSelected = pressed;
		OpenSelected();
		return;
	}
	if (drop < 0)
		return;
	if (app != NULL)
		fOwner->MoveApp(app, fFolders.ItemAt(drop)->group);
	else {
		fOwner->MoveFolder(fFolders.ItemAt(pressed)->group, drop);
		Select(drop);
	}
}


// The application whose icon is under the point on the tile of a folder, or NULL.
const Nocturne::AppEntry*
FolderView::_AppIconAt(int32 index, BPoint where) const
{
	const Folder* folder = fFolders.ItemAt(index);
	if (folder == NULL)
		return NULL;
	bool glyph = strcmp(fCatalog->GroupIcon(folder->group), "none") != 0;
	int32 count = std::min(static_cast<int32>(3), folder->apps.CountItems());
	for (int32 i = 0; i < count; i++) {
		if (PreviewCell(_TileRect(index), i, count, glyph).Contains(where))
			return folder->apps.ItemAt(i);
	}
	return NULL;
}


void
FolderView::_NewFolder()
{
	int32 group = fOwner->CreateFolder();
	if (group < 0)
		return;
	Select(group);
	BeginRename();
}


// Right click on a folder: rename it, pick its icon, delete it.
void
FolderView::_FolderMenu(int32 index, BPoint where)
{
	const Folder* folder = fFolders.ItemAt(index);
	if (folder == NULL)
		return;
	int32 group = folder->group;
	BPopUpMenu menu("folder", false, false);
	menu.AddItem(new BMenuItem("Rename" B_UTF8_ELLIPSIS, new BMessage('rnam'), 'R'));
	BMenu* icons = new BMenu("Icon");
	for (size_t i = 0; i < sizeof(kGlyphs) / sizeof(kGlyphs[0]); i++) {
		BMessage* message = new BMessage('icon');
		message->AddString("icon", kGlyphs[i][0]);
		BMenuItem* item = new BMenuItem(kGlyphs[i][1], message);
		item->SetMarked(strcmp(fCatalog->GroupIcon(group), kGlyphs[i][0]) == 0);
		icons->AddItem(item);
	}
	menu.AddItem(icons);
	if (!fCatalog->IsRoleGroup(group)) {
		menu.AddSeparatorItem();
		menu.AddItem(new BMenuItem("Delete folder", new BMessage('dele')));
	}
	BMenuItem* chosen = menu.Go(ConvertToScreen(where), false, false);
	if (chosen == NULL || chosen->Message() == NULL)
		return;
	switch (chosen->Message()->what) {
		case 'rnam':
			BeginRename();
			break;
		case 'icon':
			fOwner->SetFolderIcon(group, chosen->Message()->FindString("icon"));
			break;
		case 'dele':
			fOwner->DeleteFolder(group);
			break;
	}
}


void
FolderView::MouseDown(BPoint where)
{
	int32 index = _IndexAt(where);
	if (index < 0)
		return;
	fSelected = index;

	int32 buttons = 0;
	BMessage* current = Window()->CurrentMessage();
	if (current != NULL)
		current->FindInt32("buttons", &buttons);
	bool secondary = (buttons & B_SECONDARY_MOUSE_BUTTON) != 0;
	if (secondary) {
		Invalidate();
		if (index < fFolders.CountItems())
			_FolderMenu(index, where);
		return;
	}
	fPressIndex = index;
	fPressApp = index < fFolders.CountItems() ? _AppIconAt(index, where) : NULL;
	fPressPoint = where;
	fDragging = false;
	fDropIndex = -1;
	SetMouseEventMask(B_POINTER_EVENTS, B_NO_POINTER_HISTORY);
	Invalidate();
}


void
FolderView::BeginRename()
{
	const Folder* folder = fFolders.ItemAt(fSelected);
	if (fEditor != NULL || folder == NULL)
		return;

	BRect tile = _TileRect(fSelected);
	float top = tile.top + kFolderTabHeight + kFolderBodyHeight + 3;
	fEditGroup = folder->group;
	fNote = "";
	fEditor = new BTextControl(BRect(tile.left, top, tile.right, top + 20), "rename", NULL,
		fCatalog->GroupName(folder->group), NULL);
	fEditor->SetDivider(0);
	AddChild(fEditor);
	fEditor->MakeFocus(true);
	fEditor->TextView()->SelectAll();
	Invalidate();
}


void
FolderView::CommitRename()
{
	if (fEditor == NULL)
		return;
	status_t status = fOwner->RenameFolder(fEditGroup, fEditor->Text());
	if (status == B_NAME_IN_USE)
		fNote = "That name is taken";
	else if (status != B_OK)
		fNote = "Up to 40 letters, no / [ ]";
	if (status == B_OK)
		CancelRename();
	else
		Invalidate();
}


void
FolderView::CancelRename()
{
	if (fEditor == NULL)
		return;
	RemoveChild(fEditor);
	delete fEditor;
	fEditor = NULL;
	fEditGroup = -1;
	fNote = "";
	Invalidate();
	fOwner->FocusInput();
}


bool
FolderView::IsEditing() const
{
	return fEditor != NULL;
}


void
FolderView::Move(int32 deltaX, int32 deltaY)
{
	int32 count = _TileCount();
	if (count == 0)
		return;
	int32 index = fSelected + deltaX + deltaY * kFolderColumns;
	if (index < 0 || index >= count)
		return;
	fSelected = index;
	_ScrollToSelected();
	Invalidate();
}


void
FolderView::OpenSelected()
{
	if (_HasPlusTile() && fSelected == fFolders.CountItems()) {
		_NewFolder();
		return;
	}
	const Folder* folder = fFolders.ItemAt(fSelected);
	if (folder == NULL)
		return;
	fOwner->OpenFolder(folder->group);
}


void
FolderView::_DrawIcon(const Nocturne::AppEntry* app, BRect rect)
{
	if (app->icon == NULL)
		return;
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	DrawBitmap(app->icon, app->icon->Bounds(), rect, B_FILTER_BITMAP_BILINEAR);
	SetDrawingMode(B_OP_COPY);
}


void
FolderView::_DrawTile(const Folder* folder, BRect rect, bool selected)
{
	rgb_color text = ui_color(B_MENU_ITEM_TEXT_COLOR);
	rgb_color dim = tint_color(text, text.IsLight() ? B_DARKEN_2_TINT : B_LIGHTEN_2_TINT);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	rgb_color panel = ui_color(B_MENU_BACKGROUND_COLOR);
	// the body is the panel with a little of the text color mixed in: a lighten tint would
	// jump to gray on a dark panel
	rgb_color paper = MixColor(panel, text, selected ? 22 : 12);

	// the folder: a dark body with a rim and a tab, the glyph of its group on the left and
	// the real icons of three of its applications on the right
	BRect body(rect.left, rect.top + kFolderTabHeight, rect.right, 0);
	body.bottom = body.top + kFolderBodyHeight - 1;
	rgb_color rim = MixColor(panel, text, selected ? 0 : 30);
	if (selected)
		rim = accent;
	const BPoint tabPoints[] = {
		BPoint(body.left + 1, body.top + 1), BPoint(body.left + 1, rect.top + 3),
		BPoint(body.left + 2, rect.top + 1), BPoint(body.left + 4, rect.top),
		BPoint(body.left + 40, rect.top), BPoint(body.left + 50, body.top + 1)
	};
	SetDrawingMode(B_OP_COPY);
	SetHighColor(paper);
	FillPolygon(tabPoints, 6);
	SetHighColor(rim);
	StrokePolygon(tabPoints, 6, false);
	SetHighColor(paper);
	FillRoundRect(body, 10, 10);
	SetHighColor(rim);
	StrokeRoundRect(body, 10, 10);
	SetHighColor(paper);
	StrokeLine(BPoint(body.left + 2, body.top), BPoint(body.left + 49, body.top));

	bool hasGlyph = strcmp(fCatalog->GroupIcon(folder->group), "none") != 0;
	// the glyph is drawn into a bitmap of the body color first: drawn straight onto the view,
	// its edges get colored fringes
	const BBitmap* folderIcon = hasGlyph ? FolderIconFor(fCatalog->GroupIcon(folder->group)) : NULL;
	if (folderIcon != NULL) {
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		DrawBitmap(folderIcon, BPoint(body.left + 8,
			body.top + floorf((kFolderBodyHeight - kFolderIconSize) / 2)));
		SetDrawingMode(B_OP_COPY);
	} else {
		BBitmap glyph(BRect(0, 0, kGlyphSize - 1, kGlyphSize - 1), B_RGBA32, true);
		BView* glyphView = new BView(glyph.Bounds(), "glyph", B_FOLLOW_NONE, B_WILL_DRAW);
		glyph.AddChild(glyphView);
		if (glyph.Lock()) {
			glyphView->SetHighColor(paper);
			glyphView->FillRect(glyph.Bounds());
			DrawGroupGlyph(glyphView, fCatalog->GroupIcon(folder->group), BPoint(0, 0),
				kGlyphSize, accent, paper);
			glyphView->Sync();
			glyph.Unlock();
		}
		DrawBitmap(&glyph, BPoint(body.left + 14,
			body.top + floorf((kFolderBodyHeight - kGlyphSize) / 2)));
	}

	int32 shown = std::min(static_cast<int32>(3), folder->apps.CountItems());
	for (int32 i = 0; i < shown; i++)
		_DrawIcon(folder->apps.ItemAt(i), PreviewCell(rect, i, shown, hasGlyph));

	// the name below the folder, on a pill when the folder is selected
	BFont title(be_plain_font);
	title.SetSize(13);
	SetFont(&title);
	BString name(fCatalog->GroupName(folder->group));
	TruncateString(&name, B_TRUNCATE_END, rect.Width() - 12);
	float nameWidth = StringWidth(name.String());
	float nameLeft = floorf((rect.left + rect.right - nameWidth) / 2);
	float nameBaseline = body.bottom + 18;
	bool editing = fEditor != NULL && folder->group == fEditGroup;
	if (editing) {
		// the text field is drawn over the name
	} else if (selected) {
		SetHighUIColor(B_MENU_SELECTED_BACKGROUND_COLOR);
		FillRoundRect(BRect(nameLeft - 6, nameBaseline - 13, nameLeft + nameWidth + 6,
			nameBaseline + 4), 4, 4);
	}
	if (!editing) {
		SetHighColor(text);
		DrawString(name.String(), BPoint(nameLeft, nameBaseline));
	}

	BFont small(be_plain_font);
	small.SetSize(11);
	SetFont(&small);
	SetHighColor(dim);
	BString count;
	if (editing && fNote.Length() > 0)
		count = fNote;
	else if (fQuery.Length() > 0 && folder->apps.CountItems() != folder->total)
		count << folder->apps.CountItems() << " of " << folder->total;
	else
		count << folder->total << (folder->total == 1 ? " app" : " apps");
	DrawString(count.String(),
		BPoint(floorf((rect.left + rect.right - StringWidth(count.String())) / 2),
			nameBaseline + 17));
}


void
FolderView::_DrawPlusTile(BRect rect, bool selected)
{
	rgb_color text = ui_color(B_MENU_ITEM_TEXT_COLOR);
	rgb_color panel = ui_color(B_MENU_BACKGROUND_COLOR);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	rgb_color outline = selected ? accent : MixColor(panel, text, 30);

	BRect body(rect.left, rect.top + kFolderTabHeight, rect.right, 0);
	body.bottom = body.top + kFolderBodyHeight - 1;
	SetDrawingMode(B_OP_COPY);
	SetHighColor(outline);
	StrokeRoundRect(body, 10, 10);
	SetPenSize(3);
	SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
	float middleX = floorf((body.left + body.right) / 2);
	float middleY = floorf((body.top + body.bottom) / 2);
	StrokeLine(BPoint(middleX - 10, middleY), BPoint(middleX + 10, middleY));
	StrokeLine(BPoint(middleX, middleY - 10), BPoint(middleX, middleY + 10));
	SetPenSize(1);
	SetLineMode(B_BUTT_CAP, B_MITER_JOIN);

	BFont title(be_plain_font);
	title.SetSize(13);
	SetFont(&title);
	SetHighColor(MixColor(panel, text, 60));
	const char* label = "New folder";
	DrawString(label, BPoint(floorf((rect.left + rect.right - StringWidth(label)) / 2),
		body.bottom + 18));
}


// While something is dragged: where it would land, and the thing itself at the pointer.
void
FolderView::_DrawDrag()
{
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	if (fDropIndex >= 0) {
		BRect target = _TileRect(fDropIndex);
		SetHighColor(accent);
		if (fPressApp != NULL) {
			SetPenSize(2);
			StrokeRoundRect(target.InsetByCopy(-3, -3), 12, 12);
			SetPenSize(1);
		} else if (fDropIndex < fPressIndex) {
			FillRoundRect(BRect(target.left - 8, target.top, target.left - 6, target.bottom), 1, 1);
		} else {
			FillRoundRect(BRect(target.right + 6, target.top, target.right + 8, target.bottom), 1,
				1);
		}
	}
	if (fPressApp != NULL) {
		_DrawIcon(fPressApp, BRect(fDragPoint.x - 14, fDragPoint.y - 14, fDragPoint.x + 13,
			fDragPoint.y + 13));
		return;
	}
	const Folder* folder = fFolders.ItemAt(fPressIndex);
	if (folder == NULL)
		return;
	BFont title(be_plain_font);
	title.SetSize(13);
	SetFont(&title);
	BString name(fCatalog->GroupName(folder->group));
	float width = StringWidth(name.String());
	SetHighColor(accent);
	FillRoundRect(BRect(fDragPoint.x - 8, fDragPoint.y - 12, fDragPoint.x + width + 8,
		fDragPoint.y + 8), 6, 6);
	SetHighColor(0, 0, 0);
	DrawString(name.String(), BPoint(fDragPoint.x, fDragPoint.y + 4));
}


void
FolderView::Draw(BRect)
{
	DrawGlassBase(this, fOwner->Backdrop(), ui_color(B_MENU_BACKGROUND_COLOR));
	SetDrawingMode(B_OP_COPY);
	for (int32 i = 0; i < fFolders.CountItems(); i++)
		_DrawTile(fFolders.ItemAt(i), _TileRect(i), i == fSelected);
	if (_HasPlusTile())
		_DrawPlusTile(_TileRect(fFolders.CountItems()), fSelected == fFolders.CountItems());
	if (fRefDropIndex >= 0) {
		SetHighColor(ui_color(B_CONTROL_HIGHLIGHT_COLOR));
		SetPenSize(2);
		StrokeRoundRect(_TileRect(fRefDropIndex).InsetByCopy(-3, -3), 12, 12);
		SetPenSize(1);
	}
	_DrawScrollIndicator();
	if (fDragging)
		_DrawDrag();
}


// A thin bar at the right edge, only when there are more folders than fit, so it is clear that
// the list goes on: the thumb is as long as the part that is shown.
void
FolderView::_DrawScrollIndicator()
{
	float visible = Bounds().Height() + 1;
	float content = _ContentHeight();
	if (content <= visible + 0.5f)
		return;

	BRect track(Bounds().right - 11, kFolderTop + 4, Bounds().right - 8, visible - 5);
	float thumbHeight = std::max(24.0f, floorf(track.Height() * visible / content));
	float most = content - visible;
	float thumbTop = track.top + floorf((track.Height() - thumbHeight) * fScrollY / most);

	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	SetHighColor(255, 255, 255, 28);
	FillRoundRect(track, 2, 2);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	accent.alpha = 210;
	SetHighColor(accent);
	FillRoundRect(BRect(track.left, thumbTop, track.right, thumbTop + thumbHeight - 1), 2, 2);
	SetDrawingMode(B_OP_COPY);
}


// --------------------------------------------------------------- window

// The bottom layer of the window: the glass, and the field the search text is typed in.
class BackView : public BView {
public:
	BackView(BRect frame, LauncherWindow* owner)
		:
		BView(frame, "back", B_FOLLOW_ALL, B_WILL_DRAW),
		fOwner(owner)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	virtual void
	Draw(BRect)
	{
		DrawGlassBase(this, fOwner->Backdrop(), ui_color(B_MENU_BACKGROUND_COLOR));
		SetDrawingMode(B_OP_COPY);
		SetHighColor(FieldColor());
		FillRoundRect(BRect(16, 12, kWidth - 17, 4 + kInputHeight - 8), 10, 10);
		SetHighColor(255, 255, 255, 46);
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		StrokeRoundRect(BRect(16.5f, 12.5f, kWidth - 16.5f, 4 + kInputHeight - 8.5f), 10, 10);

		// the magnifying glass at the start of the field
		rgb_color text = ui_color(B_MENU_ITEM_TEXT_COLOR);
		SetHighColor(text.red, text.green, text.blue, 150);
		SetPenSize(2);
		StrokeEllipse(BPoint(32, 36), 6.5f, 6.5f);
		SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
		StrokeLine(BPoint(37, 41), BPoint(42, 46));
		SetPenSize(1);
		SetLineMode(B_BUTT_CAP, B_MITER_JOIN);
	}

private:
	LauncherWindow* fOwner;
};


LauncherWindow::LauncherWindow()
	:
	BWindow(BRect(0, 0, kWidth - 1, 200), "Nocturne Launcher", B_NO_BORDER_WINDOW_LOOK,
		B_FLOATING_ALL_WINDOW_FEEL, B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_ASYNCHRONOUS_CONTROLS,
		B_ALL_WORKSPACES),
	fSettings("launcher"),
	fResultList(20),
	fSearchTimer(NULL),
	fSearching(false),
	fSearchWanted(false),
	fLatestGeneration(0),
	fCatalog(NULL),
	fScanning(false),
	fScanTime(0),
	fShownTime(0),
	fBackdrop(NULL),
	fResultsShown(true),
	fFoldersShown(true)
{
	fSettings.Load();
	for (int32 i = 0; i < kGroupCount; i++)
		fLiveQuery[i] = NULL;

	BView* back = new BackView(Bounds(), this);
	AddChild(back);

	fInput = new InputView(BRect(56, 4 + 18, kWidth - 24, 4 + 18 + 30), this);
	back->AddChild(fInput);

	fFolders = new FolderView(this);
	fFolders->MoveTo(0, 4 + kInputHeight);
	back->AddChild(fFolders);

	fResults = new ResultView(this);
	fResults->MoveTo(0, 4 + kInputHeight);
	back->AddChild(fResults);

	CenterOnScreen();
	MoveTo(Frame().left, 120);
	_StartCatalogScan();
}


void
LauncherWindow::Toggle()
{
	if (IsHidden()) {
		fSettings.Load();
		fInput->SetText("");
		_ClearResults();
		fFolders->Reset();
		if (system_time() - fScanTime > kCatalogMaxAge)
			_StartCatalogScan();
		_ShowResults();
		CenterOnScreen();
		MoveTo(Frame().left, 120);
		// the window is hidden, so the screen behind it can be copied; the pause lets the
		// windows behind it paint again after the last time it was hidden
		snooze(80000);
		delete fBackdrop;
		fBackdrop = CaptureGlassBackdrop(Frame(), kWidth, 720);
		fShownTime = system_time();
		Show();
		Activate();
		fInput->MakeFocus(true);
	} else
		Hide();
}


void
LauncherWindow::WindowActivated(bool active)
{
	if (getenv("NOCTURNE_DEBUG"))
		fprintf(stderr, "activated %d hidden %d\n", active, IsHidden());
	if (active || IsHidden())
		return;
	// Some machines send a deactivation while the window is still being shown, which would hide
	// it again at once. Ask for the focus back instead of hiding in that first moment.
	if (system_time() - fShownTime < kShowGraceTime)
		Activate();
	else
		Hide();
}


void
LauncherWindow::_Dispatch(BMessage* message, BHandler* handler)
{
	if (getenv("NOCTURNE_DEBUG"))
		fprintf(stderr, "msg %.4s\n", reinterpret_cast<char*>(&message->what));
	if (message->what == B_KEY_DOWN) {
		const char* bytes;
		if (message->FindString("bytes", &bytes) == B_OK) {
			// with nothing typed the arrow keys move over the folders; typed text goes to the
			// results, and the folders stay for the mouse
			bool folders = _FoldersWanted() && _EmptyQuery();
			if (fFolders->IsEditing()) {
				// the name of a folder is being typed
				if (bytes[0] == B_ESCAPE)
					fFolders->CancelRename();
				else if (bytes[0] == B_ENTER)
					fFolders->CommitRename();
				else
					BWindow::DispatchMessage(message, handler);
				return;
			}
			switch (bytes[0]) {
			case B_FUNCTION_KEY:
			{
				int32 key = 0;
				if (folders && message->FindInt32("key", &key) == B_OK && key == B_F2_KEY)
					fFolders->BeginRename();
				return;
			}
			case B_ESCAPE:
				Hide();
				return;
			case B_DOWN_ARROW:
				if (folders)
					fFolders->Move(0, 1);
				else
					fResults->Move(1);
				return;
			case B_UP_ARROW:
				if (folders)
					fFolders->Move(0, -1);
				else
					fResults->Move(-1);
				return;
			case B_LEFT_ARROW:
				if (folders) {
					fFolders->Move(-1, 0);
					return;
				}
				break;
			case B_RIGHT_ARROW:
				if (folders) {
					fFolders->Move(1, 0);
					return;
				}
				break;
			case B_TAB:
				fResults->SelectNextGroup();
				return;
			case B_ENTER:
				if (folders)
					fFolders->OpenSelected();
				else
					fResults->OpenSelected();
				return;
			}
		}
	}
	BWindow::DispatchMessage(message, handler);
}


void
LauncherWindow::QueryChanged()
{
	PostMessage(kMsgQueryChanged);
}


void
LauncherWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
	case kMsgQueryChanged:
		_TextChanged();
		break;
	case kMsgStartSearch:
	case kMsgQueryUpdate:
		_StartSearch();
		break;
	case kMsgSearchDone:
		_SearchDone(message);
		break;
	case kMsgCatalogReady:
	{
		Nocturne::AppCatalog* catalog = NULL;
		if (message->FindPointer("catalog", reinterpret_cast<void**>(&catalog)) != B_OK)
			break;
		fScanning = false;
		fFolders->SetCatalog(catalog);
		delete fCatalog;
		fCatalog = catalog;
		_ShowResults();
		break;
	}
	case B_QUERY_UPDATE:
		// a file matching a live query was created or removed
		PostMessage(kMsgQueryUpdate);
		break;
	default:
		BWindow::MessageReceived(message);
	}
}


void
LauncherWindow::_ClearResults()
{
	fResultList.MakeEmpty();
	for (int32 i = 0; i < kGroupCount; i++) {
		delete fLiveQuery[i];
		fLiveQuery[i] = NULL;
	}
}


void
LauncherWindow::_TextChanged()
{
	BString text = fInput->Text();
	atomic_add(&fLatestGeneration, 1);
	delete fSearchTimer;
	fSearchTimer = NULL;
	fFolders->SetQuery(text.String());

	// a single letter matches most of the disk: never search for it
	if (text.CountChars() < kMinQueryLength) {
		fResults->SetSearching(false);
		_ClearResults();
		_ShowResults();
		return;
	}

	fResults->SetSearching(true);

	bigtime_t delay = text.CountChars() == kMinQueryLength ? kShortQueryDelay : kQueryDelay;
	fSearchTimer = new BMessageRunner(BMessenger(this), new BMessage(kMsgStartSearch), delay, 1);
}


void
LauncherWindow::_ShowResults()
{
	BString text = fInput->Text();
	fResults->SetResults(fResultList, text.String());

	float top = 4 + kInputHeight;
	float foldersHeight = 0;
	if (_FoldersWanted() && fFolders->HasContent())
		fFolders->SetMaxHeight(BScreen().Frame().Height() - 120 - top
			- (fSettings.GetBool("footer", true) ? kFooterHeight : 0) - 80);
		foldersHeight = fFolders->PreferredHeight();
	if (foldersHeight > 0) {
		_SetVisible(fFolders, fFoldersShown, true);
		fFolders->MoveTo(0, top);
		fFolders->ResizeTo(kWidth - 1, foldersHeight - 1);
		fFolders->Invalidate();
	} else
		_SetVisible(fFolders, fFoldersShown, false);

	// under the folders, the results show only once there is something to show
	float resultsHeight = fResults->PreferredHeight();
	bool showResults = true;
	if (fResults->IsEmpty()) {
		if (foldersHeight > 0 && !fResults->IsSearching())
			showResults = false;
		else
			resultsHeight = 60;
	}
	if (showResults) {
		_SetVisible(fResults, fResultsShown, true);
		fResults->MoveTo(0, top + foldersHeight);
		fResults->ResizeTo(kWidth - 1, resultsHeight);
	} else {
		resultsHeight = 0;
		_SetVisible(fResults, fResultsShown, false);
		fFolders->Invalidate();
	}
	ResizeTo(kWidth - 1,
		top + foldersHeight + resultsHeight
			+ (fSettings.GetBool("footer", true) ? kFooterHeight : 0));
}


void
LauncherWindow::FoldersChanged()
{
	_ShowResults();
}


status_t
LauncherWindow::RenameFolder(int32 group, const char* name)
{
	if (fCatalog == NULL)
		return B_ERROR;
	BString oldName(fCatalog->GroupName(group));
	status_t status = fCatalog->RenameGroup(group, name);
	if (status != B_OK)
		return status;
	// the folder of shortcuts on disk takes the new name too
	Nocturne::AppFolders::RenameFolder(oldName.String(), fCatalog->GroupName(group));
	fFolders->SetCatalog(fCatalog);
	return B_OK;
}


void
LauncherWindow::OpenFolder(int32 group)
{
	BString path;
	if (fCatalog == NULL || Nocturne::AppFolders::Prepare(*fCatalog, group, &path) != B_OK)
		return;
	entry_ref ref;
	if (get_ref_for_path(path.String(), &ref) != B_OK)
		return;
	Close();
	be_roster->Launch(&ref);
}


int32
LauncherWindow::CreateFolder()
{
	if (fCatalog == NULL)
		return -1;
	int32 group = fCatalog->AddGroup("New folder", "folder");
	fFolders->SetCatalog(fCatalog);
	return group;
}


void
LauncherWindow::SetFolderIcon(int32 group, const char* icon)
{
	if (fCatalog != NULL && fCatalog->SetGroupIcon(group, icon) == B_OK)
		fFolders->SetCatalog(fCatalog);
}


void
LauncherWindow::MoveFolder(int32 group, int32 position)
{
	if (fCatalog != NULL && fCatalog->MoveGroup(group, position) == B_OK)
		fFolders->SetCatalog(fCatalog);
}


void
LauncherWindow::DeleteFolder(int32 group)
{
	if (fCatalog != NULL && fCatalog->RemoveGroup(group) == B_OK)
		fFolders->SetCatalog(fCatalog);
}


void
LauncherWindow::MoveApp(const Nocturne::AppEntry* app, int32 group)
{
	if (fCatalog != NULL && fCatalog->MoveApp(app, group) == B_OK)
		fFolders->SetCatalog(fCatalog);
}


// What was dragged in from Tracker goes to the folder it was dropped on.
void
LauncherWindow::AddItems(int32 group, BMessage* refs)
{
	if (fCatalog == NULL)
		return;
	bool added = false;
	entry_ref ref;
	for (int32 i = 0; refs->FindRef("refs", i, &ref) == B_OK; i++)
		added = fCatalog->AddItem(ref, group) == B_OK || added;
	if (added) {
		fFolders->SetCatalog(fCatalog);
		fFolders->Select(group);
	}
}


void
LauncherWindow::FocusInput()
{
	fInput->MakeFocus(true);
}


// Not BView::IsHidden(): that is also true while the window itself is hidden, which would
// make the counts of Show() and Hide() drift apart.
void
LauncherWindow::_SetVisible(BView* view, bool& shown, bool visible)
{
	if (shown == visible)
		return;
	if (visible)
		view->Show();
	else
		view->Hide();
	shown = visible;
}


bool
LauncherWindow::_FoldersWanted() const
{
	return fSettings.GetBool("folders", true) && fCatalog != NULL;
}


bool
LauncherWindow::_EmptyQuery() const
{
	return fInput->TextLength() == 0;
}


struct ScanJob {
	BMessenger target;
	bool makeFolders;
};


static int32
ScanThread(void* data)
{
	ScanJob* job = static_cast<ScanJob*>(data);
	Nocturne::AppCatalog* catalog = new Nocturne::AppCatalog();
	catalog->Scan();
	// the same applications as shortcuts in folders, for Tracker and the file panels
	if (job->makeFolders)
		Nocturne::AppFolders::Sync(*catalog);
	BMessage ready(kMsgCatalogReady);
	ready.AddPointer("catalog", catalog);
	if (job->target.SendMessage(&ready) != B_OK)
		delete catalog;
	delete job;
	return 0;
}


void
LauncherWindow::_StartCatalogScan()
{
	if (fScanning)
		return;
	fScanTime = system_time();
	ScanJob* job = new ScanJob;
	job->target = BMessenger(this);
	job->makeFolders = fSettings.GetBool("folders", true);
	thread_id thread = spawn_thread(ScanThread, "nocturne apps", B_LOW_PRIORITY, job);
	if (thread < 0 || resume_thread(thread) != B_OK) {
		delete job;
		return;
	}
	fScanning = true;
}


// --------------------------------------------------------------- search thread

struct SearchJob {
	BString text;
	int32 generation;
	int32* latestGeneration;
	BMessenger target;
	bool enabled[kGroupCount];
	bool actionsEnabled;
	BObjectList<Result, false> results;
	BQuery* queries[kGroupCount];

	SearchJob()
		:
		results(20)
	{
		for (int32 i = 0; i < kGroupCount; i++)
			queries[i] = NULL;
	}

	~SearchJob()
	{
		for (int32 i = 0; i < results.CountItems(); i++) {
			delete results.ItemAt(i)->icon;
			delete results.ItemAt(i);
		}
		for (int32 i = 0; i < kGroupCount; i++)
			delete queries[i];
	}

	bool
	IsCancelled() const
	{
		return atomic_get(latestGeneration) != generation;
	}
};


static BString
EscapeQuery(const char* text)
{
	BString escaped;
	for (const char* p = text; *p != '\0'; p++) {
		if (*p == '"' || *p == '\\')
			escaped << '\\';
		escaped << *p;
	}
	return escaped;
}


static void
AddQueryResults(SearchJob* job, Group group, const char* predicate, int32 maxResults)
{
	if (!job->enabled[group])
		return;
	BVolume boot;
	BVolumeRoster().GetBootVolume(&boot);
	BQuery* query = new BQuery();
	query->SetVolume(&boot);
	query->SetPredicate(predicate);
	query->SetTarget(job->target); // live: B_QUERY_UPDATE reaches the window
	if (query->Fetch() != B_OK) {
		delete query;
		return;
	}
	job->queries[group] = query;
	entry_ref ref;
	int32 count = 0;
	int32 scanned = 0;
	while (count < maxResults && scanned++ < kMaxScannedPerGroup && !job->IsCancelled()
		&& query->GetNextRef(&ref) == B_OK) {
		BPath path(&ref);
		// skip the trash and the raw contents of packages: packagefs shows each packaged
		// file twice, at its place in /boot/system and again under /boot/system/packages
		if (strstr(path.Path(), "/Trash/") != NULL
			|| strncmp(path.Path(), "/boot/system/packages/", 22) == 0)
			continue;
		BNode node(&ref);
		Result* result = new Result;
		result->group = group;
		result->action = -1;
		result->ref = ref;
		result->title = ref.name;
		result->icon = IconFor(ref);
		BString subtitle;
		if (group == kMail) {
			BString from;
			BString subject;
			node.ReadAttrString("MAIL:from", &from);
			node.ReadAttrString("MAIL:subject", &subject);
			if (subject.Length() > 0)
				result->title = subject;
			subtitle = from;
		} else if (group == kPeople) {
			BString email;
			node.ReadAttrString("META:email", &email);
			BString name;
			if (node.ReadAttrString("META:name", &name) == B_OK && name.Length() > 0)
				result->title = name;
			subtitle = "People file";
			if (email.Length() > 0)
				subtitle << " \xC2\xB7 " << email;
		} else {
			BPath parent;
			path.GetParent(&parent);
			subtitle = parent.Path();
		}
		result->subtitle = subtitle;
		job->results.AddItem(result);
		count++;
	}
}


static int32
SearchThread(void* data)
{
	SearchJob* job = static_cast<SearchJob*>(data);
	BString escaped = EscapeQuery(job->text.String());
	BString predicate;

	// apps
	predicate << "(name==\"*" << escaped
			  << "*\")&&(BEOS:TYPE==\"application/x-vnd.Be-elfexecutable\")";
	AddQueryResults(job, kApps, predicate.String(), kMaxPerGroup);
	// mail
	predicate = "";
	predicate << "((MAIL:subject==\"*" << escaped << "*\")||(MAIL:from==\"*" << escaped << "*\"))";
	if (!job->IsCancelled())
		AddQueryResults(job, kMail, predicate.String(), kMaxPerGroup);
	// people
	predicate = "";
	predicate << "((META:name==\"*" << escaped << "*\")||(META:email==\"*" << escaped << "*\"))";
	if (!job->IsCancelled())
		AddQueryResults(job, kPeople, predicate.String(), kMaxPerGroup);
	// files by name (apps and mail are already in their groups)
	predicate = "";
	predicate << "(name==\"*" << escaped
			  << "*\")&&(BEOS:TYPE!=\"application/x-vnd.Be-elfexecutable\")"
				 "&&(BEOS:TYPE!=\"text/x-email\")";
	if (!job->IsCancelled())
		AddQueryResults(job, kFiles, predicate.String(), kMaxPerGroup);

	// actions
	if (job->actionsEnabled && !job->IsCancelled()) {
		for (int32 i = 0; i < kActionCount; i++) {
			BString title(kActions[i].title);
			if (title.IFindFirst(job->text) < 0
				&& BString(kActions[i].subtitle).IFindFirst(job->text) < 0)
				continue;
			Result* result = new Result;
			result->group = kActionGroup;
			result->action = i;
			result->title = kActions[i].title;
			result->subtitle = kActions[i].subtitle;
			result->icon = IconForAction(kActions[i]);
			job->results.AddItem(result);
		}
	}

	BMessage done(kMsgSearchDone);
	done.AddPointer("job", job);
	if (job->target.SendMessage(&done) != B_OK)
		delete job;
	return 0;
}


void
LauncherWindow::_StartSearch()
{
	delete fSearchTimer;
	fSearchTimer = NULL;
	BString text = fInput->Text();
	if (text.CountChars() < kMinQueryLength)
		return;

	// one search at a time: a newer one starts when the running one is done
	if (fSearching) {
		fSearchWanted = true;
		return;
	}

	SearchJob* job = new SearchJob();
	job->text = text;
	job->generation = atomic_get(&fLatestGeneration);
	job->latestGeneration = &fLatestGeneration;
	job->target = BMessenger(this);
	for (int32 i = 0; i < kGroupCount; i++)
		job->enabled[i] = fSettings.GetBool(kGroupKeys[i], true);
	job->actionsEnabled = fSettings.GetBool("actions", true);

	thread_id thread = spawn_thread(SearchThread, "nocturne search", B_NORMAL_PRIORITY, job);
	if (thread < 0 || resume_thread(thread) != B_OK) {
		delete job;
		return;
	}
	fSearching = true;
}


void
LauncherWindow::_SearchDone(BMessage* message)
{
	SearchJob* job = NULL;
	if (message->FindPointer("job", reinterpret_cast<void**>(&job)) != B_OK || job == NULL)
		return;
	fSearching = false;

	bool current = job->generation == atomic_get(&fLatestGeneration) && !fSearchWanted;
	if (current) {
		_ClearResults();
		for (int32 i = 0; i < job->results.CountItems(); i++)
			fResultList.AddItem(job->results.ItemAt(i));
		job->results.MakeEmpty();
		for (int32 i = 0; i < kGroupCount; i++) {
			fLiveQuery[i] = job->queries[i];
			job->queries[i] = NULL;
		}
		fResults->SetSearching(false);
		_ShowResults();
	}
	delete job;

	if (fSearchWanted || !current) {
		fSearchWanted = false;
		// the text changed while searching; search the latest text unless a timer is waiting
		if (fSearchTimer == NULL)
			_StartSearch();
	}
}


class LauncherApp : public BApplication {
public:
	NOCTURNE_GUARDED_DISPATCH(BApplication, "LauncherApp")
	LauncherApp()
		:
		BApplication(kSignature),
		fWindow(NULL),
		fHidden(false)
	{
	}

	// The window only hides when it is closed. A quit request for the application itself, from
	// Nocturne Settings or the uninstaller, really quits it.
	virtual bool
	QuitRequested()
	{
		return true;
	}

	virtual void
	ArgvReceived(int argc, char** argv)
	{
		// --hidden: start in the background (used at login)
		for (int32 i = 1; i < argc; i++)
			if (strcmp(argv[i], "--hidden") == 0) {
				fHidden = true;
				return;
			}
		_Toggle();
	}

	virtual void
	ReadyToRun()
	{
		Nocturne::Log::Info("ready");
		fWindow = new LauncherWindow();
		fWindow->Show(); // starts the window thread, visible
		if (fWindow->Lock()) {
			fWindow->Toggle(); // hides it...
			if (!fHidden)
				fWindow->Toggle(); // ...and shows it again, fresh
			fWindow->Unlock();
		}
	}

	virtual void
	RefsReceived(BMessage*)
	{
		_Toggle();
	}

	virtual void
	MessageReceived(BMessage* m)
	{
		if (m->what == 'togl')
			_Toggle();
		else
			BApplication::MessageReceived(m);
	}

private:
	void
	_Toggle()
	{
		if (fWindow != NULL && fWindow->Lock()) {
			fWindow->Toggle();
			fWindow->Unlock();
		}
	}

	LauncherWindow* fWindow;
	bool fHidden;
};


int
main()
{
	Nocturne::Log::Start("NocturneLauncher");
	try {
		LauncherApp app;
		// One instance: a second run only shows or hides the first. The roster refuses the
		// second application (B_SINGLE_LAUNCH), so ask the running one instead of looking for it
		// before this application exists: when the roster itself starts the launcher, it has
		// already registered the signature, and the look-up would find the launcher being started.
		if (app.InitCheck() != B_OK) {
			BMessenger running(kSignature);
			if (running.IsValid())
				running.SendMessage('togl');
			Nocturne::Log::Stop();
			return 0;
		}
		app.Run();
	} catch (...) {
		Nocturne::Log::Exception("main");
		return 1;
	}
	Nocturne::Log::Stop();
	return 0;
}
