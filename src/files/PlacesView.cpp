/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "PlacesView.h"

#include <string.h>

#include <Directory.h>
#include <Entry.h>
#include <FindDirectory.h>
#include <Font.h>
#include <fs_info.h>
#include <MenuItem.h>
#include <Message.h>
#include <NodeInfo.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Volume.h>
#include <VolumeRoster.h>
#include <Window.h>

#include "FilesDefs.h"
#include "FilesLogic.h"
#include "NocturneDrawing.h"
#include "NocturneSettings.h"

using Nocturne::MixColor;


static const float kRow = 30;
static const float kSectionRow = 34;
static const float kPlaceIcon = 20;


PlacesView::PlacesView()
	:
	BView("places", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE)
{
	SetViewColor(B_TRANSPARENT_COLOR);
	SetExplicitMinSize(BSize(kPlacesWidth, 0));
	SetExplicitMaxSize(BSize(kPlacesWidth, B_SIZE_UNLIMITED));
	SetExplicitPreferredSize(BSize(kPlacesWidth, 200));
}


PlacesView::~PlacesView()
{
	_Clear();
}


void
PlacesView::AttachedToWindow()
{
	BView::AttachedToWindow();
	Rebuild();
}


void
PlacesView::_Clear()
{
	for (size_t i = 0; i < fPlaces.size(); i++)
		delete fPlaces[i].icon;
	fPlaces.clear();
}


void
PlacesView::_Add(const char* title, const char* path, BBitmap* icon, bool isBookmark)
{
	Place place;
	place.title = title;
	place.path = path;
	place.icon = icon;
	place.isSection = false;
	place.isBookmark = isBookmark;
	fPlaces.push_back(place);
}


void
PlacesView::_AddSection(const char* title)
{
	Place place;
	place.title = title;
	place.icon = NULL;
	place.isSection = true;
	place.isBookmark = false;
	fPlaces.push_back(place);
}


BBitmap*
PlacesView::_FolderIcon(const char* path)
{
	entry_ref ref;
	if (get_ref_for_path(path, &ref) != B_OK)
		return NULL;
	BBitmap* icon = new BBitmap(BRect(0, 0, kPlaceIcon - 1, kPlaceIcon - 1), B_RGBA32);
	if (BNodeInfo::GetTrackerIcon(&ref, icon, static_cast<icon_size>(kPlaceIcon)) != B_OK) {
		delete icon;
		return NULL;
	}
	return icon;
}


void
PlacesView::_AddVolumes()
{
	_AddSection("DISKS & VOLUMES");
	BVolumeRoster roster;
	BVolume volume;
	roster.Rewind();
	for (;;) {
		if (roster.GetNextVolume(&volume) != B_OK)
			break;
		if (!volume.IsPersistent())
			continue;
		// the system and config folders are volumes of the package file system: not disks
		fs_info info;
		if (fs_stat_dev(volume.Device(), &info) == B_OK
			&& strcmp(info.fsh_name, "packagefs") == 0)
			continue;
		char name[B_FILE_NAME_LENGTH];
		BDirectory root;
		BEntry entry;
		BPath path;
		if (volume.GetName(name) != B_OK || volume.GetRootDirectory(&root) != B_OK
			|| root.GetEntry(&entry) != B_OK || path.SetTo(&entry) != B_OK)
			continue;
		BBitmap* icon = new BBitmap(BRect(0, 0, kPlaceIcon - 1, kPlaceIcon - 1), B_RGBA32);
		if (volume.GetIcon(icon, static_cast<icon_size>(kPlaceIcon)) != B_OK) {
			delete icon;
			icon = NULL;
		}
		_Add(name, path.Path(), icon, false);
	}
}


void
PlacesView::_AddPlaces()
{
	_AddSection("BOOKMARKS");

	BPath home;
	if (find_directory(B_USER_DIRECTORY, &home) == B_OK)
		_Add("Home", home.Path(), _FolderIcon(home.Path()), false);
	BPath desktop;
	if (find_directory(B_DESKTOP_DIRECTORY, &desktop) == B_OK)
		_Add("Desktop", desktop.Path(), _FolderIcon(desktop.Path()), false);

	// the usual folders of a home folder, when they are there
	static const char* const kUsual[] = {"Documents", "Downloads", "Pictures", "Music", "Videos",
		"Code"};
	for (size_t i = 0; i < sizeof(kUsual) / sizeof(kUsual[0]); i++) {
		BPath path(home.Path(), kUsual[i]);
		if (BEntry(path.Path()).IsDirectory())
			_Add(kUsual[i], path.Path(), _FolderIcon(path.Path()), false);
	}

	// the folders the person added
	Nocturne::Settings settings("files");
	settings.Load();
	BString list = settings.Get("bookmarks");
	int32 start = 0;
	while (start < list.Length()) {
		int32 end = list.FindFirst('\n', start);
		if (end < 0)
			end = list.Length();
		BString path;
		list.CopyInto(path, start, end - start);
		start = end + 1;
		if (path.Length() > 0 && BEntry(path.String()).IsDirectory()) {
			BPath leaf(path.String());
			_Add(leaf.Leaf(), path.String(), _FolderIcon(path.String()), true);
		}
	}

	BPath trash;
	if (find_directory(B_TRASH_DIRECTORY, &trash) == B_OK)
		_Add("Trash", trash.Path(), _FolderIcon(trash.Path()), false);
}


void
PlacesView::Rebuild()
{
	_Clear();
	_AddVolumes();
	_AddPlaces();
	Invalidate();
}


void
PlacesView::SetCurrent(const char* path)
{
	if (fCurrent == path)
		return;
	fCurrent = path;
	Invalidate();
}


void
PlacesView::AddBookmark(const char* path)
{
	Nocturne::Settings settings("files");
	settings.Load();
	BString list = settings.Get("bookmarks");
	BString line;
	line << path << '\n';
	if (list.FindFirst(line) >= 0)
		return;
	list << line;
	settings.Set("bookmarks", list.String());
	settings.Save();
}


void
PlacesView::RemoveBookmark(const char* path)
{
	Nocturne::Settings settings("files");
	settings.Load();
	BString list = settings.Get("bookmarks");
	BString line;
	line << path << '\n';
	list.ReplaceFirst(line.String(), "");
	settings.Set("bookmarks", list.String());
	settings.Save();
}


BRect
PlacesView::_RowFrame(int32 index) const
{
	float top = 10;
	for (int32 i = 0; i < index; i++)
		top += fPlaces[i].isSection ? kSectionRow : kRow;
	float height = fPlaces[index].isSection ? kSectionRow : kRow;
	return BRect(0, top, Bounds().right, top + height - 1);
}


int32
PlacesView::_IndexAt(BPoint where) const
{
	for (int32 i = 0; i < static_cast<int32>(fPlaces.size()); i++) {
		if (_RowFrame(i).Contains(where))
			return i;
	}
	return -1;
}


int32
PlacesView::_CurrentIndex() const
{
	// the place that holds the folder shown; the deepest one when several do
	int32 best = -1;
	int32 bestDepth = -1;
	for (int32 i = 0; i < static_cast<int32>(fPlaces.size()); i++) {
		if (fPlaces[i].isSection || !IsInside(fCurrent.String(), fPlaces[i].path.String()))
			continue;
		std::vector<BString> parts;
		SplitPath(fPlaces[i].path.String(), parts);
		int32 depth = static_cast<int32>(parts.size());
		if (depth > bestDepth) {
			best = i;
			bestDepth = depth;
		}
	}
	return best;
}


void
PlacesView::Draw(BRect updateRect)
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);

	SetHighColor(panel);
	FillRect(updateRect);
	SetHighColor(MixColor(panel, text, 18));
	StrokeLine(BPoint(Bounds().right, Bounds().top), BPoint(Bounds().right, Bounds().bottom));

	SetFont(be_plain_font);
	font_height height;
	GetFontHeight(&height);
	int32 current = _CurrentIndex();

	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	for (int32 i = 0; i < static_cast<int32>(fPlaces.size()); i++) {
		BRect frame = _RowFrame(i);
		if (!frame.Intersects(updateRect))
			continue;
		const Place& place = fPlaces[i];
		float baseline = frame.top + floorf((frame.Height() + 1 + height.ascent - height.descent)
			/ 2);

		if (place.isSection) {
			SetHighColor(MixColor(text, panel, 55));
			BFont small(be_plain_font);
			small.SetSize(small.Size() * 0.82f);
			SetFont(&small);
			DrawString(place.title.String(), BPoint(frame.left + 18, frame.bottom - 8));
			SetFont(be_plain_font);
			continue;
		}

		if (i == current) {
			BRect pill = frame.InsetByCopy(8, 1);
			SetHighColor(MixColor(panel, accent, 26));
			FillRoundRect(pill, 6, 6);
			SetHighColor(MixColor(panel, accent, 60));
			StrokeRoundRect(pill.InsetByCopy(0.5f, 0.5f), 6, 6);
		}
		if (place.icon != NULL) {
			DrawBitmap(place.icon, BPoint(frame.left + 18,
				frame.top + floorf((frame.Height() + 1 - kPlaceIcon) / 2)));
		}
		SetHighColor(text);
		BString title(place.title);
		TruncateString(&title, B_TRUNCATE_END, frame.Width() - 18 - kPlaceIcon - 10 - 12);
		DrawString(title.String(), BPoint(frame.left + 18 + kPlaceIcon + 10, baseline));
	}
	SetDrawingMode(B_OP_COPY);
}


void
PlacesView::MouseDown(BPoint where)
{
	int32 index = _IndexAt(where);
	if (index < 0 || fPlaces[index].isSection)
		return;

	int32 buttons = 0;
	Window()->CurrentMessage()->FindInt32("buttons", &buttons);
	if ((buttons & B_SECONDARY_MOUSE_BUTTON) != 0) {
		if (!fPlaces[index].isBookmark)
			return;
		BPopUpMenu* menu = new BPopUpMenu("place", false, false);
		BMessage* remove = new BMessage(kMsgRemoveBookmark);
		remove->AddString("path", fPlaces[index].path);
		menu->AddItem(new BMenuItem("Remove from Bookmarks", remove));
		menu->SetTargetForItems(Window());
		menu->Go(ConvertToScreen(where), true, true, true);
		return;
	}

	BMessage go(kMsgGoTo);
	go.AddString("path", fPlaces[index].path);
	Window()->PostMessage(&go);
}
