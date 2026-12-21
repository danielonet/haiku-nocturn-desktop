/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "FolderView.h"

#include <algorithm>
#include <map>
#include <string>
#include <string.h>

#include <Bitmap.h>
#include <Font.h>
#include <GraphicsDefs.h>
#include <InterfaceDefs.h>
#include <Menu.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <SupportDefs.h>
#include <TextControl.h>
#include <View.h>
#include <Window.h>

#include "GlassPanel.h"
#include "LauncherDefs.h"
#include "LauncherWindow.h"
#include "NocturneDrawing.h"
#include "NocturneSystemIcons.h"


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


using namespace Nocturne;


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
