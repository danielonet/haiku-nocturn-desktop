/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "FolderView.h"

#include <string.h>
#include <strings.h>

#include <algorithm>

#include <Font.h>
#include <Message.h>
#include <MenuItem.h>
#include <MimeType.h>
#include <NodeInfo.h>
#include <PopUpMenu.h>
#include <ScrollBar.h>
#include <Window.h>

#include "FilesDefs.h"
#include "FilesLogic.h"
#include "NocturneDrawing.h"
#include "NocturneFormat.h"

using Nocturne::MixColor;


static const float kPad = 8;
static const float kNameInset = 8;
static const float kDragDistance = 5;


FolderView::FolderView()
	:
	BView("folder", B_WILL_DRAW | B_FRAME_EVENTS | B_NAVIGABLE),
	fMode(kIconMode),
	fSort(kSortByName),
	fReverse(false),
	fShowHidden(false),
	fAnchor(-1),
	fPressedIndex(-1),
	fDragging(false),
	fTypedAt(0)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


FolderView::~FolderView()
{
	_ClearIcons();
}


void
FolderView::AttachedToWindow()
{
	BView::AttachedToWindow();
	_UpdateScrollBar();
}


status_t
FolderView::SetFolder(const entry_ref& folder)
{
	fFolder = folder;
	fAll.clear();
	fItems.clear();
	fSelected.clear();
	_ClearIcons();
	fAnchor = -1;
	status_t status = ReadFolder(fFolder, fShowHidden, fAll);
	_Rebuild();
	ScrollTo(BPoint(0, 0));
	// the scroll does not redraw when the view is at the top already
	Invalidate();
	_Changed();
	return status;
}


status_t
FolderView::Reload()
{
	// keep what is selected, by name, across the new reading
	std::vector<BString> selectedNames;
	for (size_t i = 0; i < fItems.size(); i++) {
		if (fSelected[i])
			selectedNames.push_back(fItems[i].name);
	}

	status_t status = ReadFolder(fFolder, fShowHidden, fAll);
	_ClearIcons();
	_Rebuild();
	for (size_t i = 0; i < fItems.size(); i++) {
		for (size_t j = 0; j < selectedNames.size(); j++) {
			if (fItems[i].name == selectedNames[j])
				fSelected[i] = true;
		}
	}
	Invalidate();
	_Changed();
	return status;
}


const entry_ref&
FolderView::Folder() const
{
	return fFolder;
}


void
FolderView::SetMode(ViewMode mode)
{
	if (mode == fMode)
		return;
	fMode = mode;
	_ClearIcons();
	ScrollTo(BPoint(0, 0));
	_UpdateScrollBar();
	Invalidate();
}


FolderView::ViewMode
FolderView::Mode() const
{
	return fMode;
}


void
FolderView::SetSort(SortKey key)
{
	if (key == fSort)
		fReverse = !fReverse;
	else {
		fSort = key;
		fReverse = false;
	}
	_ClearIcons();
	_Rebuild();
	Invalidate();
}


SortKey
FolderView::Sort() const
{
	return fSort;
}


void
FolderView::SetShowHidden(bool show)
{
	if (show == fShowHidden)
		return;
	fShowHidden = show;
	Reload();
}


bool
FolderView::ShowHidden() const
{
	return fShowHidden;
}


void
FolderView::SetFilter(const char* text)
{
	if (fFilter == text)
		return;
	fFilter = text;
	_ClearIcons();
	_Rebuild();
	ScrollTo(BPoint(0, 0));
	Invalidate();
	_Changed();
}


int32
FolderView::CountItems() const
{
	return static_cast<int32>(fItems.size());
}


int32
FolderView::CountSelected() const
{
	int32 count = 0;
	for (size_t i = 0; i < fSelected.size(); i++) {
		if (fSelected[i])
			count++;
	}
	return count;
}


off_t
FolderView::SelectedBytes() const
{
	off_t bytes = 0;
	for (size_t i = 0; i < fSelected.size(); i++) {
		if (fSelected[i])
			bytes += fItems[i].size;
	}
	return bytes;
}


void
FolderView::SelectAll()
{
	for (size_t i = 0; i < fSelected.size(); i++)
		fSelected[i] = true;
	Invalidate();
	_Changed();
}


void
FolderView::SelectName(const char* name)
{
	for (size_t i = 0; i < fItems.size(); i++) {
		fSelected[i] = fItems[i].name == name;
		if (fSelected[i]) {
			fAnchor = static_cast<int32>(i);
			_ScrollToItem(static_cast<int32>(i));
		}
	}
	Invalidate();
	_Changed();
}


bool
FolderView::SelectedRefs(BMessage* into) const
{
	bool any = false;
	for (size_t i = 0; i < fItems.size(); i++) {
		if (fSelected[i]) {
			into->AddRef("refs", &fItems[i].ref);
			any = true;
		}
	}
	return any;
}


bool
FolderView::FirstSelected(FileItem& item) const
{
	for (size_t i = 0; i < fItems.size(); i++) {
		if (fSelected[i]) {
			item = fItems[i];
			return true;
		}
	}
	return false;
}


void
FolderView::_Rebuild()
{
	fItems.clear();
	for (size_t i = 0; i < fAll.size(); i++) {
		if (fFilter.Length() == 0 || fAll[i].name.IFindFirst(fFilter) >= 0)
			fItems.push_back(fAll[i]);
	}
	SortItems(fItems, fSort, fReverse);
	fSelected.assign(fItems.size(), false);
	fAnchor = -1;
	_UpdateScrollBar();
}


void
FolderView::_ClearIcons()
{
	for (size_t i = 0; i < fIcons.size(); i++)
		delete fIcons[i];
	fIcons.assign(fItems.size(), NULL);
}


BBitmap*
FolderView::_IconFor(int32 index)
{
	if (fIcons.size() != fItems.size())
		fIcons.assign(fItems.size(), NULL);
	if (fIcons[index] != NULL)
		return fIcons[index];

	float size = fMode == kIconMode ? kIconSize : kSmallIconSize;
	// a link wears the icon of what it points to, as in Tracker
	entry_ref ref = fItems[index].ref;
	BEntry entry(&ref, true);
	if (entry.InitCheck() == B_OK)
		entry.GetRef(&ref);

	BBitmap* icon = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGBA32);
	if (fItems[index].guessed) {
		// as Tracker does: the icon of the type, or else of its kind, such as "image"
		BMimeType type(fItems[index].type.String());
		BMimeType kind;
		if (type.GetIcon(icon, static_cast<icon_size>(size)) == B_OK
			|| (type.GetSupertype(&kind) == B_OK
				&& kind.GetIcon(icon, static_cast<icon_size>(size)) == B_OK)) {
			fIcons[index] = icon;
			return icon;
		}
	}
	if (BNodeInfo::GetTrackerIcon(&ref, icon, static_cast<icon_size>(size)) != B_OK) {
		delete icon;
		return NULL;
	}
	fIcons[index] = icon;
	return icon;
}


int32
FolderView::_Columns() const
{
	return std::max(static_cast<int32>(1),
		static_cast<int32>((Bounds().Width() - 2 * kPad) / kCellWidth));
}


BRect
FolderView::_ItemFrame(int32 index) const
{
	if (fMode == kListMode) {
		float top = kHeaderHeight + index * kRowHeight;
		return BRect(0, top, Bounds().right, top + kRowHeight - 1);
	}
	int32 columns = _Columns();
	float left = kPad + (index % columns) * kCellWidth;
	float top = kPad + (index / columns) * kCellHeight;
	return BRect(left, top, left + kCellWidth - 2, top + kCellHeight - 2);
}


int32
FolderView::_IndexAt(BPoint where) const
{
	int32 index = -1;
	if (fMode == kListMode) {
		if (where.y < kHeaderHeight)
			return -1;
		index = static_cast<int32>((where.y - kHeaderHeight) / kRowHeight);
	} else {
		if (where.x < kPad || where.y < kPad)
			return -1;
		int32 column = static_cast<int32>((where.x - kPad) / kCellWidth);
		if (column >= _Columns())
			return -1;
		index = static_cast<int32>((where.y - kPad) / kCellHeight) * _Columns() + column;
	}
	if (index < 0 || index >= static_cast<int32>(fItems.size()))
		return -1;
	return _ItemFrame(index).Contains(where) ? index : -1;
}


float
FolderView::_ContentHeight() const
{
	int32 count = static_cast<int32>(fItems.size());
	if (fMode == kListMode)
		return kHeaderHeight + count * kRowHeight + kPad;
	int32 rows = (count + _Columns() - 1) / _Columns();
	return 2 * kPad + rows * kCellHeight;
}


void
FolderView::_UpdateScrollBar()
{
	BScrollBar* bar = ScrollBar(B_VERTICAL);
	if (bar == NULL)
		return;
	float height = Bounds().Height();
	float content = _ContentHeight();
	float range = std::max(0.0f, content - height);
	bar->SetRange(0, range);
	bar->SetProportion(content > 0 ? std::min(1.0f, height / content) : 1.0f);
	bar->SetSteps(kRowHeight, std::max(kRowHeight, height - kRowHeight));
}


void
FolderView::_ScrollToItem(int32 index)
{
	BRect frame = _ItemFrame(index);
	BRect bounds = Bounds();
	float top = fMode == kListMode ? bounds.top + kHeaderHeight : bounds.top;
	if (frame.top < top)
		ScrollTo(BPoint(0, std::max(0.0f, frame.top - (fMode == kListMode ? kHeaderHeight : 0))));
	else if (frame.bottom > bounds.bottom)
		ScrollTo(BPoint(0, frame.bottom - bounds.Height()));
}


void
FolderView::FrameResized(float width, float height)
{
	BView::FrameResized(width, height);
	_UpdateScrollBar();
	Invalidate();
}


void
FolderView::ScrollTo(BPoint where)
{
	BView::ScrollTo(where);
	// the header of the list stays at the top: draw everything again
	if (fMode == kListMode)
		Invalidate();
}


void
FolderView::Draw(BRect updateRect)
{
	SetLowColor(ui_color(B_LIST_BACKGROUND_COLOR));
	FillRect(updateRect, B_SOLID_LOW);

	SetFont(be_plain_font);
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	for (int32 i = 0; i < static_cast<int32>(fItems.size()); i++) {
		BRect frame = _ItemFrame(i);
		if (!frame.Intersects(updateRect))
			continue;
		if (fMode == kListMode)
			_DrawListItem(i, frame);
		else
			_DrawIconItem(i, frame);
	}
	SetDrawingMode(B_OP_COPY);

	if (fItems.empty()) {
		SetHighColor(MixColor(ui_color(B_LIST_ITEM_TEXT_COLOR), ui_color(B_LIST_BACKGROUND_COLOR),
			55));
		const char* text = fFilter.Length() > 0 ? "Nothing matches" : "This folder is empty";
		BRect bounds = Bounds();
		float top = bounds.top + (fMode == kListMode ? kHeaderHeight : 0) + 40;
		DrawString(text, BPoint(bounds.left + floorf((bounds.Width() - StringWidth(text)) / 2),
			top));
	}
	if (fMode == kListMode)
		_DrawHeader(Bounds());
}


void
FolderView::_DrawIconItem(int32 index, BRect frame)
{
	rgb_color selection = ui_color(B_LIST_SELECTED_BACKGROUND_COLOR);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	rgb_color text = ui_color(B_LIST_ITEM_TEXT_COLOR);
	bool selected = fSelected[index];

	if (selected) {
		SetHighColor(selection);
		FillRoundRect(frame, 6, 6);
		SetHighColor(accent);
		StrokeRoundRect(frame.InsetByCopy(0.5f, 0.5f), 6, 6);
	}

	BBitmap* icon = _IconFor(index);
	if (icon != NULL) {
		BPoint at(frame.left + floorf((frame.Width() + 1 - kIconSize) / 2), frame.top + 8);
		DrawBitmap(icon, at);
	}

	// the name: one line, or two when it is long, cut in the middle if it still does not fit
	font_height height;
	GetFontHeight(&height);
	float lineHeight = ceilf(height.ascent + height.descent + height.leading);
	float room = frame.Width() - 2 * 6;
	BString first(fItems[index].name);
	BString second;
	if (StringWidth(first.String()) > room) {
		// find where the first line ends
		int32 length = first.CountChars();
		int32 fit = length;
		while (fit > 1) {
			BString head;
			first.CopyCharsInto(head, 0, fit);
			if (StringWidth(head.String()) <= room)
				break;
			fit--;
		}
		first.CopyCharsInto(second, fit, length - fit);
		BString head;
		first.CopyCharsInto(head, 0, fit);
		first = head;
		TruncateString(&second, B_TRUNCATE_MIDDLE, room);
	}
	SetHighColor(text);
	float baseline = frame.top + 8 + kIconSize + 6 + ceilf(height.ascent);
	DrawString(first.String(), BPoint(frame.left + floorf((frame.Width() + 1
		- StringWidth(first.String())) / 2), baseline));
	if (second.Length() > 0) {
		DrawString(second.String(), BPoint(frame.left + floorf((frame.Width() + 1
			- StringWidth(second.String())) / 2), baseline + lineHeight));
	}
}


void
FolderView::_ColumnEdges(float& sizeLeft, float& modifiedLeft, float& typeLeft) const
{
	float right = Bounds().right;
	typeLeft = right - 150;
	modifiedLeft = typeLeft - 120;
	sizeLeft = modifiedLeft - 90;
	if (sizeLeft < 220) {
		// a narrow window: drop the type column's width first
		typeLeft = right - 110;
		modifiedLeft = typeLeft - 100;
		sizeLeft = modifiedLeft - 80;
	}
}


void
FolderView::_DrawListItem(int32 index, BRect frame)
{
	rgb_color selection = ui_color(B_LIST_SELECTED_BACKGROUND_COLOR);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	rgb_color text = ui_color(B_LIST_ITEM_TEXT_COLOR);
	rgb_color background = ui_color(B_LIST_BACKGROUND_COLOR);
	rgb_color dim = MixColor(text, background, 40);
	const FileItem& item = fItems[index];

	if (fSelected[index]) {
		SetHighColor(selection);
		FillRect(frame);
		SetHighColor(accent);
		FillRect(BRect(frame.left, frame.top, frame.left + 2, frame.bottom));
	} else if (index % 2 == 1) {
		SetHighColor(MixColor(background, text, 4));
		FillRect(frame);
	}

	float sizeLeft;
	float modifiedLeft;
	float typeLeft;
	_ColumnEdges(sizeLeft, modifiedLeft, typeLeft);

	font_height height;
	GetFontHeight(&height);
	float baseline = frame.top + floorf((frame.Height() + 1 + height.ascent - height.descent) / 2);

	BBitmap* icon = _IconFor(index);
	if (icon != NULL) {
		DrawBitmap(icon, BPoint(frame.left + kNameInset,
			frame.top + floorf((frame.Height() + 1 - kSmallIconSize) / 2)));
	}

	SetHighColor(text);
	BString name(item.name);
	float nameLeft = frame.left + kNameInset + kSmallIconSize + 8;
	TruncateString(&name, B_TRUNCATE_MIDDLE, sizeLeft - nameLeft - 8);
	DrawString(name.String(), BPoint(nameLeft, baseline));

	SetHighColor(dim);
	BString size = item.isDirectory ? BString("-")
		: Nocturne::FormatBytes(static_cast<double>(item.size));
	DrawString(size.String(), BPoint(modifiedLeft - 12 - StringWidth(size.String()), baseline));
	DrawString(FormatDate(item.modified).String(), BPoint(modifiedLeft + 8, baseline));
	BString type = TypeDescription(item.type.String());
	TruncateString(&type, B_TRUNCATE_END, Bounds().right - typeLeft - 16);
	DrawString(type.String(), BPoint(typeLeft + 8, baseline));
}


void
FolderView::_DrawHeader(BRect bounds)
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	BRect header(bounds.left, bounds.top, bounds.right, bounds.top + kHeaderHeight - 1);

	SetDrawingMode(B_OP_COPY);
	SetHighColor(panel);
	FillRect(header);
	SetHighColor(MixColor(panel, text, 22));
	StrokeLine(BPoint(header.left, header.bottom), BPoint(header.right, header.bottom));

	float sizeLeft;
	float modifiedLeft;
	float typeLeft;
	_ColumnEdges(sizeLeft, modifiedLeft, typeLeft);

	font_height height;
	GetFontHeight(&height);
	float baseline = header.top
		+ floorf((header.Height() + 1 + height.ascent - height.descent) / 2);
	SetHighColor(MixColor(text, panel, 25));
	DrawString("Name", BPoint(kNameInset + kSmallIconSize + 8, baseline));
	DrawString("Size", BPoint(modifiedLeft - 12 - StringWidth("Size"), baseline));
	DrawString("Modified", BPoint(modifiedLeft + 8, baseline));
	DrawString("Type", BPoint(typeLeft + 8, baseline));

	// the sorted column gets an amber arrow
	float arrowX = 0;
	switch (fSort) {
		case kSortByName:
			arrowX = kNameInset + kSmallIconSize + 8 + StringWidth("Name") + 8;
			break;
		case kSortBySize:
			arrowX = modifiedLeft - 12 + 8;
			break;
		case kSortByModified:
			arrowX = modifiedLeft + 8 + StringWidth("Modified") + 8;
			break;
		case kSortByType:
			arrowX = typeLeft + 8 + StringWidth("Type") + 8;
			break;
	}
	float middle = header.top + floorf(header.Height() / 2);
	SetHighColor(accent);
	if (fReverse) {
		FillTriangle(BPoint(arrowX, middle + 2), BPoint(arrowX + 8, middle + 2),
			BPoint(arrowX + 4, middle - 3));
	} else {
		FillTriangle(BPoint(arrowX, middle - 2), BPoint(arrowX + 8, middle - 2),
			BPoint(arrowX + 4, middle + 3));
	}
}


void
FolderView::_Select(int32 index, bool extend, bool toggle)
{
	if (index < 0 || index >= static_cast<int32>(fItems.size()))
		return;
	if (extend && fAnchor >= 0) {
		int32 first = std::min(fAnchor, index);
		int32 last = std::max(fAnchor, index);
		for (int32 i = 0; i < static_cast<int32>(fSelected.size()); i++)
			fSelected[i] = i >= first && i <= last;
	} else if (toggle) {
		fSelected[index] = !fSelected[index];
		fAnchor = index;
	} else {
		for (size_t i = 0; i < fSelected.size(); i++)
			fSelected[i] = false;
		fSelected[index] = true;
		fAnchor = index;
	}
	Invalidate();
	_Changed();
}


void
FolderView::_SelectOnly(int32 index)
{
	_Select(index, false, false);
}


void
FolderView::_Changed()
{
	if (Window() != NULL)
		Window()->PostMessage(kMsgSelectionChanged);
}


void
FolderView::MouseDown(BPoint where)
{
	MakeFocus(true);

	BMessage* current = Window()->CurrentMessage();
	int32 buttons = 0;
	int32 clicks = 1;
	int32 modifiers = 0;
	current->FindInt32("buttons", &buttons);
	current->FindInt32("clicks", &clicks);
	current->FindInt32("modifiers", &modifiers);

	// a click in the header of the list sorts
	if (fMode == kListMode && where.y < Bounds().top + kHeaderHeight
		&& (buttons & B_PRIMARY_MOUSE_BUTTON) != 0) {
		float sizeLeft;
		float modifiedLeft;
		float typeLeft;
		_ColumnEdges(sizeLeft, modifiedLeft, typeLeft);
		if (where.x < sizeLeft)
			SetSort(kSortByName);
		else if (where.x < modifiedLeft)
			SetSort(kSortBySize);
		else if (where.x < typeLeft)
			SetSort(kSortByModified);
		else
			SetSort(kSortByType);
		Window()->PostMessage(kMsgSelectionChanged);
		return;
	}

	int32 index = _IndexAt(where);
	fPressedIndex = index;
	fPressedAt = where;
	fDragging = false;

	if ((buttons & B_SECONDARY_MOUSE_BUTTON) != 0) {
		if (index >= 0 && !fSelected[index])
			_SelectOnly(index);
		else if (index < 0) {
			for (size_t i = 0; i < fSelected.size(); i++)
				fSelected[i] = false;
			Invalidate();
			_Changed();
		}
		_ShowMenu(where);
		return;
	}

	if (index < 0) {
		for (size_t i = 0; i < fSelected.size(); i++)
			fSelected[i] = false;
		Invalidate();
		_Changed();
		return;
	}

	bool extend = (modifiers & B_SHIFT_KEY) != 0;
	bool toggle = (modifiers & (B_COMMAND_KEY | B_CONTROL_KEY)) != 0;
	if (!fSelected[index] || extend || toggle)
		_Select(index, extend, toggle);
	if (clicks >= 2 && !extend && !toggle) {
		// the first click of a double click already selected only this item
		_SelectOnly(index);
		_Open();
		fPressedIndex = -1;
	}
}


void
FolderView::MouseMoved(BPoint where, uint32 transit, const BMessage* dragMessage)
{
	BView::MouseMoved(where, transit, dragMessage);
	if (fPressedIndex < 0 || fDragging)
		return;
	uint32 buttons = 0;
	GetMouse(&where, &buttons, false);
	if ((buttons & B_PRIMARY_MOUSE_BUTTON) == 0)
		return;
	if (fabsf(where.x - fPressedAt.x) + fabsf(where.y - fPressedAt.y) > kDragDistance)
		_StartDrag(where);
}


void
FolderView::MouseUp(BPoint where)
{
	BView::MouseUp(where);
	fPressedIndex = -1;
	fDragging = false;
}


void
FolderView::_StartDrag(BPoint where)
{
	fDragging = true;
	BMessage drag(B_SIMPLE_DATA);
	if (!SelectedRefs(&drag))
		return;
	drag.AddInt32("source", static_cast<int32>(fFolder.directory));

	BBitmap* icon = _IconFor(fPressedIndex);
	if (icon != NULL && fMode == kIconMode) {
		BBitmap* copy = new BBitmap(icon);
		DragMessage(&drag, copy, B_OP_ALPHA, BPoint(kIconSize / 2, kIconSize / 2), this);
	} else {
		DragMessage(&drag, _ItemFrame(fPressedIndex).OffsetToCopy(where.x, where.y), this);
	}
}


void
FolderView::_ShowMenu(BPoint where)
{
	BPopUpMenu* menu = new BPopUpMenu("context", false, false);
	bool any = CountSelected() > 0;
	if (any) {
		menu->AddItem(new BMenuItem("Open", new BMessage(kMsgOpenSelection)));
		menu->AddSeparatorItem();
		if (CountSelected() == 1)
			menu->AddItem(new BMenuItem("Rename...", new BMessage(kMsgRename)));
		menu->AddItem(new BMenuItem("Move to Trash", new BMessage(kMsgTrash)));
		menu->AddSeparatorItem();
	}
	menu->AddItem(new BMenuItem("New Folder...", new BMessage(kMsgNewFolder)));
	menu->AddItem(new BMenuItem("Select All", new BMessage(kMsgSelectAll)));
	menu->SetTargetForItems(Window());
	menu->Go(ConvertToScreen(where), true, true, true);
}


void
FolderView::_Open()
{
	BMessage open(kMsgOpenItem);
	if (SelectedRefs(&open))
		Window()->PostMessage(&open);
}


void
FolderView::_TypeAhead(const char* bytes, int32 count)
{
	bigtime_t now = system_time();
	if (now - fTypedAt > 1000000)
		fTyped = "";
	fTypedAt = now;
	fTyped.Append(bytes, count);
	for (size_t i = 0; i < fItems.size(); i++) {
		if (strncasecmp(fItems[i].name.String(), fTyped.String(), fTyped.Length()) == 0) {
			_SelectOnly(static_cast<int32>(i));
			_ScrollToItem(static_cast<int32>(i));
			return;
		}
	}
}


void
FolderView::KeyDown(const char* bytes, int32 count)
{
	if (count != 1) {
		BView::KeyDown(bytes, count);
		return;
	}
	int32 modifiers = 0;
	Window()->CurrentMessage()->FindInt32("modifiers", &modifiers);
	bool extend = (modifiers & B_SHIFT_KEY) != 0;
	int32 total = static_cast<int32>(fItems.size());
	int32 current = fAnchor;
	int32 target = current;
	int32 columns = fMode == kIconMode ? _Columns() : 1;

	switch (bytes[0]) {
		case B_ENTER:
			_Open();
			return;
		case B_DELETE:
			if (CountSelected() > 0)
				Window()->PostMessage(kMsgTrash);
			return;
		case B_LEFT_ARROW:
			if (fMode != kIconMode)
				return;
			target = current < 0 ? 0 : current - 1;
			break;
		case B_RIGHT_ARROW:
			if (fMode != kIconMode)
				return;
			target = current < 0 ? 0 : current + 1;
			break;
		case B_UP_ARROW:
			target = current < 0 ? 0 : current - columns;
			break;
		case B_DOWN_ARROW:
			target = current < 0 ? 0 : current + columns;
			break;
		case B_HOME:
			target = 0;
			break;
		case B_END:
			target = total - 1;
			break;
		default:
			if (bytes[0] > ' ' && (modifiers & (B_COMMAND_KEY | B_CONTROL_KEY)) == 0)
				_TypeAhead(bytes, count);
			else
				BView::KeyDown(bytes, count);
			return;
	}
	if (total == 0)
		return;
	target = std::max(static_cast<int32>(0), std::min(total - 1, target));
	if (extend && fAnchor >= 0) {
		// the anchor stays where the range began
		int32 anchor = fAnchor;
		_Select(target, true, false);
		fAnchor = anchor;
	} else
		_SelectOnly(target);
	_ScrollToItem(target);
}


void
FolderView::MessageReceived(BMessage* message)
{
	if (message->WasDropped() && message->what == B_SIMPLE_DATA) {
		entry_ref ref;
		if (message->FindRef("refs", &ref) != B_OK)
			return;
		BPoint drop = message->DropPoint();
		drop = ConvertFromScreen(drop);
		int32 index = _IndexAt(drop);
		entry_ref target = fFolder;
		if (index >= 0 && fItems[index].isDirectory && !fSelected[index])
			target = fItems[index].ref;

		BMessage dropped(kMsgDropped);
		for (int32 i = 0; message->FindRef("refs", i, &ref) == B_OK; i++)
			dropped.AddRef("refs", &ref);
		dropped.AddRef("target", &target);
		Window()->PostMessage(&dropped);
		return;
	}
	BView::MessageReceived(message);
}
